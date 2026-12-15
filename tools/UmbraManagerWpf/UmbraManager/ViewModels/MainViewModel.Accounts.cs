using System.Collections.ObjectModel;
using System.Linq;
using System.Text.Json;
using System.Text.Json.Nodes;
using System.Windows;
using System.Windows.Threading;
using CommunityToolkit.Mvvm.ComponentModel;
using CommunityToolkit.Mvvm.Input;
using LiveChartsCore;
using LiveChartsCore.SkiaSharpView;
using LiveChartsCore.SkiaSharpView.Painting;
using SkiaSharp;
using UmbraManager.Models;
using UmbraManager.Models.Editors;
using UmbraManager.Services;
using UmbraManager.Views;

namespace UmbraManager.ViewModels;

/// <summary>Contas: lista (busca/paginação em MainViewModel.Paging.cs), ban e unban.</summary>
public partial class MainViewModel
{
    public ObservableCollection<AccountRow> Accounts { get; } = new();
    [ObservableProperty] private string _accountsJson = "";
    [ObservableProperty] private string _banReason = "Violação de regras";

    [RelayCommand] private async Task RefreshAccountsAsync()
    {
        var (ok, err, data) = await Php.ListAccountsAsync(
            AccountSearch, AccountPageSize, (Math.Max(1, AccountPage) - 1) * AccountPageSize);
        if (!ok) { AccountsJson = err; StatusText = $"Contas: {err}"; return; }
        AccountsJson = data!.RootElement.GetRawText();
        Accounts.Clear();
        if (data.RootElement.TryGetProperty("accounts", out var arr))
        {
            foreach (var a in arr.EnumerateArray())
            {
                Accounts.Add(new AccountRow
                {
                    Id = TryGetIntProp(a, "id"),
                    Username = TryGetStringProp(a, "username"),
                    Email = TryGetStringProp(a, "email"),
                    Banned = TryGetBoolProp(a, "banned"),
                    BanReason = TryGetStringProp(a, "ban_reason"),
                    IsAdmin = TryGetBoolProp(a, "isadmin"),
                    PlayerCount = TryGetIntProp(a, "player_count")
                });
            }
        }
        // total_filtered vem do PHP novo; PHP antigo (sem paginação) devolve tudo: usa a contagem local.
        AccountTotal = data.RootElement.TryGetProperty("total_filtered", out var tf) && tf.ValueKind == JsonValueKind.Number
            ? TryGetIntProp(data.RootElement, "total_filtered")
            : Accounts.Count;
        data.Dispose();
        UpdateAccountPager();
    }

    [RelayCommand] private async Task BanAccountAsync(AccountRow? account)
    {
        if (account == null) return;
        if (MessageBox.Show($"Banir conta {account.Username} (ID {account.Id})?", "Confirmar", MessageBoxButton.YesNo) != MessageBoxResult.Yes) return;
        var (ok, err, _) = await Php.BanAccountAsync(account.Id, BanReason);
        if (!ok) { MessageBox.Show(err, "Erro"); return; }
        Audit.Log(AppConfig.Instance.AdminUsername, "ban_account", $"{account.Id} {BanReason}");
        // Rodada 11 (B1): derruba a conta das zones na hora (o ban já invalida o token).
        var kickArgs = new JsonObject { ["account_id"] = account.Id, ["message"] = "Conta banida." };
        var zones = GetAuthenticatedZoneServices().ToList();
        var kickOk = 0;
        var kickFail = new List<string>();
        foreach (var z in zones)
        {
            var (kok, kmsg) = await AdminHub.SendConfirmedAsync(z, "kick_account", kickArgs);
            if (kok) kickOk++; else kickFail.Add($"{z} ({kmsg})");
        }
        StatusText = $"Conta {account.Username} banida; kick confirmado em {kickOk}/{zones.Count} zone(s)." +
                     (kickFail.Count > 0 ? $" Sem confirmação: {string.Join(", ", kickFail)}" : "");
        await RefreshAccountsAsync();
    }

    [RelayCommand] private async Task UnbanAccountAsync(AccountRow? account)
    {
        if (account == null) return;
        if (MessageBox.Show($"Desbanir conta {account.Username}?", "Confirmar", MessageBoxButton.YesNo) != MessageBoxResult.Yes) return;
        var (ok, err, _) = await Php.UnbanAccountAsync(account.Id);
        if (!ok) { MessageBox.Show(err, "Erro"); return; }
        Audit.Log(AppConfig.Instance.AdminUsername, "unban_account", account.Id.ToString());
        await RefreshAccountsAsync();
    }
}
