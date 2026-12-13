using System.Collections.ObjectModel;
using System.Linq;
using System.Text.Json;
using System.Text.Json.Nodes;
using System.Windows;
using CommunityToolkit.Mvvm.ComponentModel;
using CommunityToolkit.Mvvm.Input;
using UmbraManager.Models;
using UmbraManager.Services;
using UmbraManager.Views;

namespace UmbraManager.ViewModels;

/// <summary>Guildas: lista, detalhe, expulsar membro, dissolver e transferir liderança.</summary>
public partial class MainViewModel
{
    public ObservableCollection<GuildListRow> GuildRows { get; } = new();
    public ObservableCollection<GuildMemberRow> GuildMembers { get; } = new();
    [ObservableProperty] private string _guildSearch = "";
    [ObservableProperty] private GuildListRow? _selectedGuild;
    [ObservableProperty] private GuildMemberRow? _selectedGuildMember;

    [RelayCommand]
    private async Task RefreshGuildsAsync()
    {
        GuildRows.Clear();
        GuildMembers.Clear();
        SelectedGuild = null;
        var (ok, err, doc) = await Php.ListGuildsAsync(GuildSearch);
        if (!ok || doc == null)
        {
            StatusText = $"Guilds: {err}";
            return;
        }
        try
        {
            if (doc.RootElement.TryGetProperty("guilds", out var arr))
            {
                foreach (var g in arr.EnumerateArray())
                {
                    GuildRows.Add(new GuildListRow
                    {
                        GuildId = TryGetIntProp(g, "guild_id"),
                        GuildName = g.TryGetProperty("guild_name", out var n) ? n.GetString() ?? "" : "",
                        LeaderId = TryGetIntProp(g, "guild_leader_id"),
                        LeaderName = g.TryGetProperty("leader_name", out var ln) ? ln.GetString() ?? "" : "",
                        MemberCount = TryGetIntProp(g, "member_count"),
                        MemberLimit = TryGetIntProp(g, "member_limit"),
                        GuildLevel = (TryGetIntProp(g, "guild_level") is var gl && gl > 0 ? gl : 1),
                    });
                }
            }
            StatusText = $"Guilds: {GuildRows.Count}";
        }
        finally { doc.Dispose(); }
    }

    partial void OnSelectedGuildChanged(GuildListRow? value)
    {
        if (value != null)
            _ = LoadGuildDetailAsync(value.GuildId);
    }

    private async Task LoadGuildDetailAsync(int guildId)
    {
        GuildMembers.Clear();
        var (ok, err, doc) = await Php.GetGuildAsync(guildId);
        if (!ok || doc == null)
        {
            StatusText = $"Guild detalhe: {err}";
            return;
        }
        try
        {
            if (doc.RootElement.TryGetProperty("members", out var arr))
            {
                foreach (var m in arr.EnumerateArray())
                {
                    GuildMembers.Add(new GuildMemberRow
                    {
                        PlayerId = TryGetIntProp(m, "player_id"),
                        CharacterName = m.TryGetProperty("character_name", out var n) ? n.GetString() ?? "" : "",
                        MemberRank = m.TryGetProperty("member_rank", out var r) ? r.GetString() ?? "" : "",
                        JoinedAt = m.TryGetProperty("joined_at", out var j) ? j.GetString() ?? "" : "",
                    });
                }
            }
        }
        finally { doc.Dispose(); }
    }

    [RelayCommand]
    private async Task KickSelectedGuildMemberAsync()
    {
        if (SelectedGuild == null || SelectedGuildMember == null) return;
        if (MessageBox.Show($"Expulsar o player {SelectedGuildMember.PlayerId} da guild '{SelectedGuild.GuildName}'?",
                "Confirmar", MessageBoxButton.YesNo, MessageBoxImage.Warning) != MessageBoxResult.Yes) return;
        var (ok, err, _) = await Php.KickGuildMemberAsync(SelectedGuild.GuildId, SelectedGuildMember.PlayerId);
        if (!ok) { MessageBox.Show(err, "Kick guild"); return; }
        Audit.Log(AppConfig.Instance.AdminUsername, "kick_guild_member",
            $"guild={SelectedGuild.GuildId};player={SelectedGuildMember.PlayerId}");
        await LoadGuildDetailAsync(SelectedGuild.GuildId);
        await RefreshGuildsAsync();
    }

    [RelayCommand]
    private async Task DisbandSelectedGuildAsync()
    {
        if (SelectedGuild == null) return;
        if (MessageBox.Show($"Dissolver guild '{SelectedGuild.GuildName}'?", "Confirmar",
                MessageBoxButton.YesNo) != MessageBoxResult.Yes) return;
        var (ok, err, _) = await Php.DisbandGuildAdminAsync(SelectedGuild.GuildId);
        if (!ok) { MessageBox.Show(err, "Disband"); return; }
        Audit.Log(AppConfig.Instance.AdminUsername, "disband_guild_admin", $"guild={SelectedGuild.GuildId}");
        await RefreshGuildsAsync();
    }

    [RelayCommand]
    private async Task TransferGuildOwnerAsync()
    {
        if (SelectedGuild == null || SelectedGuildMember == null) return;
        var (ok, err, _) = await Php.TransferGuildOwnerAsync(SelectedGuild.GuildId, SelectedGuildMember.PlayerId);
        if (!ok) { MessageBox.Show(err, "Transfer owner"); return; }
        Audit.Log(AppConfig.Instance.AdminUsername, "transfer_owner_admin",
            $"guild={SelectedGuild.GuildId};leader={SelectedGuildMember.PlayerId}");
        await LoadGuildDetailAsync(SelectedGuild.GuildId);
        await RefreshGuildsAsync();
    }
}
