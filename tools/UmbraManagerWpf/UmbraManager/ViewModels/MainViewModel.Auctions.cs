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

/// <summary>Leilão: lista, cancelamento forçado e expiração de anúncios vencidos.</summary>
public partial class MainViewModel
{
    public ObservableCollection<AuctionAdminRow> AuctionAdminRows { get; } = new();
    [ObservableProperty] private string _auctionStatusFilter = "active";
    [ObservableProperty] private AuctionAdminRow? _selectedAuction;

    [RelayCommand]
    private async Task RefreshAuctionsAdminAsync()
    {
        AuctionAdminRows.Clear();
        var (ok, err, doc) = await Php.ListAuctionsAdminAsync(AuctionStatusFilter);
        if (!ok || doc == null)
        {
            StatusText = $"Auction: {err}";
            return;
        }
        try
        {
            if (doc.RootElement.TryGetProperty("listings", out var arr))
            {
                foreach (var a in arr.EnumerateArray())
                {
                    AuctionAdminRows.Add(new AuctionAdminRow
                    {
                        ListingId = TryGetIntProp(a, "listing_id"),
                        SellerPlayerId = TryGetIntProp(a, "seller_player_id"),
                        SellerName = a.TryGetProperty("seller_name", out var sn) ? sn.GetString() ?? "" : "",
                        ItemName = a.TryGetProperty("item_name", out var inn) ? inn.GetString() ?? "" : "",
                        ItemTemplateId = TryGetIntProp(a, "item_template_id"),
                        Quantity = TryGetIntProp(a, "quantity"),
                        PriceGold = TryGetIntProp(a, "price_gold"),
                        Status = a.TryGetProperty("status", out var st) ? st.GetString() ?? "" : "",
                        ExpiresAt = a.TryGetProperty("expires_at", out var e) ? e.GetString() ?? "" : "",
                    });
                }
            }
            StatusText = $"Auction: {AuctionAdminRows.Count}";
        }
        finally { doc.Dispose(); }
    }

    [RelayCommand]
    private async Task ForceCancelSelectedAuctionAsync()
    {
        if (SelectedAuction == null) return;
        var (ok, err, _) = await Php.ForceCancelAuctionAsync(SelectedAuction.ListingId);
        if (!ok) { MessageBox.Show(err, "Cancel auction"); return; }
        Audit.Log(AppConfig.Instance.AdminUsername, "force_cancel_auction", $"listing={SelectedAuction.ListingId}");
        await RefreshAuctionsAdminAsync();
    }

    [RelayCommand]
    private async Task ExpireStaleAuctionsAsync()
    {
        var (ok, err, doc) = await Php.ExpireStaleAuctionsAsync();
        if (!ok) { MessageBox.Show(err, "Expire stale"); return; }
        doc?.Dispose();
        Audit.Log(AppConfig.Instance.AdminUsername, "expire_stale_auctions", "ok");
        await RefreshAuctionsAdminAsync();
    }
}
