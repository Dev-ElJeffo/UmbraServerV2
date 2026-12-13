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

/// <summary>Player Inspector: resumo do player e ações (kick, teleport, give, abas da bolsa).</summary>
public partial class MainViewModel
{
    [ObservableProperty] private PlayerInspectorSummary _playerInspector = new();

    [RelayCommand]
    private async Task InspectPlayerAsync()
    {
        _ = EnsureItemsLoadedAsync(); // seletor do Give
        if (InspectPlayerId <= 0)
        {
            MessageBox.Show("Informe um Player ID válido.", "Player Inspector");
            return;
        }

        var (ok, err, data) = await Php.GetPlayerInspectorAsync(InspectPlayerId);
        if (!ok)
        {
            MessageBox.Show(err, "Erro ao inspecionar player");
            return;
        }

        var summary = new PlayerInspectorSummary();
        var root = data!.RootElement;
        if (root.TryGetProperty("player", out var player))
        {
            summary.PlayerId = TryGetIntProp(player, "player_id");
            summary.CharacterName = TryGetStringProp(player, "character_name");
            summary.AccountName = TryGetStringProp(player, "account_username");
            summary.AccountId = TryGetIntProp(player, "account_id");
            summary.Level = TryGetIntProp(player, "level");
            summary.ClassName = TryGetStringProp(player, "class_name");
            summary.ZoneId = TryGetIntProp(player, "zone_id");
            summary.X = TryGetFloatProp(player, "pos_x");
            summary.Y = TryGetFloatProp(player, "pos_y");
            summary.Z = TryGetFloatProp(player, "pos_z");
            summary.Health = TryGetIntProp(player, "health");
            summary.MaxHealth = TryGetIntProp(player, "max_health");
            summary.Mana = TryGetIntProp(player, "mana");
            summary.MaxMana = TryGetIntProp(player, "max_mana");
            summary.Gold = TryGetIntProp(player, "gold");
            summary.Online = TryGetBoolProp(player, "online");
            summary.GuildName = TryGetStringProp(player, "guild_name");
            summary.PartyLabel = TryGetStringProp(player, "party_label");
            summary.InventoryExtraTabs = TryGetIntProp(player, "inventory_extra_tabs");
            var capacity = TryGetIntProp(player, "inventory_capacity");
            summary.InventoryCapacity = capacity <= 0 ? 50 : capacity;
        }

        if (root.TryGetProperty("summary", out var details))
        {
            summary.ActiveQuestCount = TryGetIntProp(details, "active_quest_count");
            summary.CompletedQuestCount = TryGetIntProp(details, "completed_quest_count");
            summary.InventoryCount = TryGetIntProp(details, "inventory_count");
            summary.StorageCount = TryGetIntProp(details, "storage_count");
            summary.ActiveAuctionCount = TryGetIntProp(details, "active_auction_count");
            summary.OpenShopCount = TryGetIntProp(details, "open_shop_count");
        }

        FillInspectorInventory(summary, root);
        FillInspectorQuests(summary, root);
        FillInspectorSocialRows(summary, root);
        FillInspectorEconomy(summary, root);

        PlayerInspector = summary;
        data.Dispose();
        StatusText = $"Player #{summary.PlayerId} carregado em Player Inspector.";
    }

    private PlayerInfo? FindOnlinePlayer(int playerId) =>
        Players.FirstOrDefault(p => p.PlayerId == playerId);

    [RelayCommand]
    private async Task KickInspectedPlayerAsync()
    {
        var online = FindOnlinePlayer(PlayerInspector.PlayerId > 0 ? PlayerInspector.PlayerId : InspectPlayerId);
        if (online == null)
        {
            MessageBox.Show("Player não está online nas zones autenticadas.", "Kick");
            return;
        }
        await KickPlayerAsync(online);
    }

    [RelayCommand]
    private async Task TeleportInspectedPlayerAsync()
    {
        var online = FindOnlinePlayer(PlayerInspector.PlayerId > 0 ? PlayerInspector.PlayerId : InspectPlayerId);
        if (online == null)
        {
            MessageBox.Show("Player não está online nas zones autenticadas.", "Teleport");
            return;
        }
        await TeleportPlayerAsync(online);
    }

    [RelayCommand]
    private async Task GiveItemToInspectedPlayerAsync()
    {
        var playerId = PlayerInspector.PlayerId > 0 ? PlayerInspector.PlayerId : InspectPlayerId;
        if (playerId <= 0)
        {
            MessageBox.Show("Inspecione um player primeiro.", "Give item");
            return;
        }
        var online = FindOnlinePlayer(playerId);
        if (online == null)
        {
            MessageBox.Show("Player precisa estar online para receber item via zone.", "Give item");
            return;
        }
        // Item e quantidade vêm do seletor da própria tela (antes eram dois prompts de ID).
        var itemId = GiveItemTemplateId;
        var qty = GiveItemQuantity;
        if (itemId <= 0 || qty < 1)
        {
            MessageBox.Show("Escolha o item e a quantidade (>= 1) ao lado do botão Give.", "Give item");
            return;
        }
        var itemLabel = Items.FirstOrDefault(i => i.Id == itemId)?.Name ?? $"#{itemId}";
        if (MessageBox.Show($"Dar {qty}x {itemLabel} ao player #{playerId}?", "Give item",
                MessageBoxButton.YesNo, MessageBoxImage.Question) != MessageBoxResult.Yes)
            return;

        var args = new JsonObject
        {
            ["player_id"] = playerId,
            ["item_template_id"] = itemId,
            ["quantity"] = qty
        };
        var (ok, resp) = await AdminHub.SendCommandAndWaitAsync(online.ZoneService, "give_item", args, 5000);
        if (!ok)
        {
            MessageBox.Show("Falha ao enviar give_item (comando pode não existir nesta zone).", "Give item");
            return;
        }
        Audit.Log(AppConfig.Instance.AdminUsername, "give_item", $"player={playerId};item={itemId};qty={qty}");
        StatusText = $"Give item {itemId} x{qty} → player #{playerId}";
        await InspectPlayerAsync();
    }

    [RelayCommand]
    private async Task SetInspectedPlayerInventoryTabsAsync()
    {
        var playerId = PlayerInspector.PlayerId > 0 ? PlayerInspector.PlayerId : InspectPlayerId;
        if (playerId <= 0)
        {
            MessageBox.Show("Inspecione um player primeiro.", "Abas da bolsa");
            return;
        }
        var current = PlayerInspector.PlayerId == playerId ? PlayerInspector.InventoryExtraTabs : 0;
        var input = InputPrompt.Show(
            $"Abas extras liberadas (0 = abas 1-2, 1 = até a aba 3, 2 = todas). Atual: {current}",
            "Abas da bolsa", current.ToString());
        if (input == null) return;
        if (!int.TryParse(input, out var tabs) || tabs < 0 || tabs > 2)
        {
            MessageBox.Show("Use 0, 1 ou 2.", "Abas da bolsa");
            return;
        }
        var (ok, err, data) = await Php.SetPlayerInventoryTabsAsync(playerId, tabs);
        data?.Dispose();
        if (!ok)
        {
            MessageBox.Show(err, "Erro ao alterar abas da bolsa");
            return;
        }
        Audit.Log(AppConfig.Instance.AdminUsername, "set_inventory_tabs", $"player={playerId};extra_tabs={tabs}");
        StatusText = $"Player #{playerId}: {50 + tabs * 25} slots na bolsa (o jogo aplica ao recarregar o inventário).";
        await InspectPlayerAsync();
    }

    private static void FillInspectorInventory(PlayerInspectorSummary summary, JsonElement root)
    {
        summary.InventoryItems.Clear();
        summary.InventorySummary.Clear();
        if (!root.TryGetProperty("inventory_items", out var list) || list.ValueKind != JsonValueKind.Array)
            return;
        foreach (var row in list.EnumerateArray())
        {
            if (row.ValueKind != JsonValueKind.Object) continue;
            var item = new InspectorItemRow
            {
                SlotLabel = TryGetStringProp(row, "slot_label"),
                ItemName = TryGetStringProp(row, "item_name"),
                ItemTemplateId = TryGetIntProp(row, "item_template_id"),
                Quantity = TryGetIntProp(row, "quantity"),
            };
            if (string.IsNullOrEmpty(item.ItemName))
                item.ItemName = TryGetStringProp(row, "label");
            if (string.IsNullOrEmpty(item.ItemName))
                item.ItemName = item.SlotLabel;
            if (string.IsNullOrEmpty(item.SlotLabel) && !string.IsNullOrEmpty(item.ItemName))
                item.SlotLabel = item.ItemName;
            summary.InventoryItems.Add(item);
            summary.InventorySummary.Add($"{item.SlotLabel}: {item.ItemName} x{item.Quantity}");
        }
    }

    private static void FillInspectorQuests(PlayerInspectorSummary summary, JsonElement root)
    {
        summary.QuestRows.Clear();
        summary.QuestSummary.Clear();
        if (!root.TryGetProperty("quests", out var list) || list.ValueKind != JsonValueKind.Array)
            return;
        foreach (var row in list.EnumerateArray())
        {
            if (row.ValueKind != JsonValueKind.Object) continue;
            var q = new InspectorQuestRow
            {
                QuestId = TryGetIntProp(row, "quest_id"),
                Title = TryGetStringProp(row, "quest_title"),
                Status = TryGetStringProp(row, "status"),
            };
            if (string.IsNullOrEmpty(q.Title))
                q.Title = TryGetStringProp(row, "label");
            if (string.IsNullOrEmpty(q.Status) && !string.IsNullOrEmpty(q.Title) && q.Title.StartsWith('['))
            {
                var end = q.Title.IndexOf(']');
                if (end > 1)
                {
                    q.Status = q.Title.Substring(1, end - 1);
                    q.Title = q.Title.Substring(end + 1).Trim();
                }
            }
            summary.QuestRows.Add(q);
            summary.QuestSummary.Add($"{q.Title} [{q.Status}]");
        }
    }

    private static void FillInspectorSocialRows(PlayerInspectorSummary summary, JsonElement root)
    {
        summary.SocialRows.Clear();
        summary.SocialSummary.Clear();
        var partyCount = 0;
        if (root.TryGetProperty("party_members", out var party) && party.ValueKind == JsonValueKind.Array)
        {
            foreach (var row in party.EnumerateArray())
            {
                partyCount++;
                var label = row.ValueKind == JsonValueKind.Object
                    ? (row.TryGetProperty("label", out var l) ? l.GetString() ?? "" : row.GetRawText())
                    : (row.GetString() ?? "");
                summary.SocialRows.Add(new InspectorSocialRow { Kind = "Party", Label = label });
                summary.SocialSummary.Add($"Party: {label}");
            }
        }
        if (partyCount == 0)
        {
            summary.SocialRows.Add(new InspectorSocialRow { Kind = "Party", Label = "(Sem party)" });
            summary.SocialSummary.Add("--- Party ---");
            summary.SocialSummary.Add("(Sem party)");
        }

        var friendCount = 0;
        if (root.TryGetProperty("friends", out var friends) && friends.ValueKind == JsonValueKind.Array)
        {
            foreach (var row in friends.EnumerateArray())
            {
                friendCount++;
                var label = row.ValueKind == JsonValueKind.Object
                    ? (row.TryGetProperty("label", out var l) ? l.GetString() ?? "" : row.GetRawText())
                    : (row.GetString() ?? "");
                summary.SocialRows.Add(new InspectorSocialRow { Kind = "Friend", Label = label });
                summary.SocialSummary.Add($"Friend: {label}");
            }
        }
        if (friendCount == 0)
        {
            summary.SocialRows.Add(new InspectorSocialRow { Kind = "Friend", Label = "(Sem amigos)" });
            summary.SocialSummary.Add("--- Friends ---");
            summary.SocialSummary.Add("(Sem amigos)");
        }
    }

    private static void FillInspectorEconomy(PlayerInspectorSummary summary, JsonElement root)
    {
        summary.EconomyRows.Clear();
        summary.EconomySummary.Clear();
        if (!root.TryGetProperty("economy", out var list) || list.ValueKind != JsonValueKind.Array)
            return;
        foreach (var row in list.EnumerateArray())
        {
            if (row.ValueKind != JsonValueKind.Object) continue;
            var e = new InspectorEconomyRow
            {
                Kind = TryGetStringProp(row, "kind"),
                Label = TryGetStringProp(row, "label"),
            };
            if (string.IsNullOrEmpty(e.Kind))
                e.Kind = "Info";
            summary.EconomyRows.Add(e);
            summary.EconomySummary.Add(e.Label);
        }
    }

    private static void FillInspectorSocial(ObservableCollection<string> target, JsonElement root)
    {
        target.Clear();
        target.Add("--- Party ---");
        var partyCount = 0;
        if (root.TryGetProperty("party_members", out var party) && party.ValueKind == JsonValueKind.Array)
        {
            foreach (var row in party.EnumerateArray())
            {
                partyCount++;
                if (row.ValueKind == JsonValueKind.Object && row.TryGetProperty("label", out var label))
                    target.Add(label.GetString() ?? "");
                else if (row.ValueKind == JsonValueKind.String)
                    target.Add(row.GetString() ?? "");
            }
        }
        if (partyCount == 0)
            target.Add("(Sem party)");

        target.Add("--- Friends ---");
        var friendCount = 0;
        if (root.TryGetProperty("friends", out var friends) && friends.ValueKind == JsonValueKind.Array)
        {
            foreach (var row in friends.EnumerateArray())
            {
                friendCount++;
                if (row.ValueKind == JsonValueKind.Object && row.TryGetProperty("label", out var label))
                    target.Add(label.GetString() ?? "");
                else if (row.ValueKind == JsonValueKind.String)
                    target.Add(row.GetString() ?? "");
            }
        }
        if (friendCount == 0)
            target.Add("(Sem amigos)");
    }

    private static int TryReadSummaryCount(JsonElement root, string key)
    {
        if (!root.TryGetProperty(key, out var node))
            return 0;
        if (node.ValueKind == JsonValueKind.Number)
            return node.TryGetInt32(out var n) ? n : 0;
        if (node.ValueKind == JsonValueKind.Object)
            return TryGetIntProp(node, "count");
        return 0;
    }

    private static void FillInspectorSection(ObservableCollection<string> target, JsonElement root, string propertyName, string labelProperty)
    {
        target.Clear();
        if (!root.TryGetProperty(propertyName, out var list) || list.ValueKind != JsonValueKind.Array)
            return;

        foreach (var row in list.EnumerateArray())
        {
            if (row.ValueKind == JsonValueKind.String)
            {
                target.Add(row.GetString() ?? "");
                continue;
            }

            if (row.ValueKind == JsonValueKind.Object)
            {
                if (row.TryGetProperty(labelProperty, out var label))
                    target.Add(label.GetString() ?? "");
                else
                    target.Add(row.GetRawText());
            }
        }
    }
}
