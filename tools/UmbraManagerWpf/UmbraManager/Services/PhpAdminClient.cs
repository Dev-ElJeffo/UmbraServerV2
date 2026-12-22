using System.Net.Http;
using System.Net.Http.Json;
using System.Text.Json;
using System.Text.Json.Nodes;

namespace UmbraManager.Services;

public sealed class PhpAdminClient : IDisposable
{
    private HttpClient _http;
    private string _baseUrl = "";
    private string _adminUsername = "";
    private string _adminToken = "";
    private bool _disposed;

    public PhpAdminClient()
    {
        _http = CreateHttpClient();
    }

    private static HttpClient CreateHttpClient() => new() { Timeout = TimeSpan.FromSeconds(15) };

    public void ClearSession()
    {
        _adminUsername = "";
        _adminToken = "";
    }

    public void Configure(string baseUrl, string adminUsername, string? adminToken = null)
    {
        _baseUrl = baseUrl.TrimEnd('/');
        _adminUsername = adminUsername;
        _adminToken = adminToken ?? "";
    }

    public void SetToken(string token) => _adminToken = token ?? "";

    private HttpClient Http
    {
        get
        {
            if (_disposed)
                throw new ObjectDisposedException(nameof(PhpAdminClient));
            return _http;
        }
    }

    public async Task<(bool Ok, string Error, JsonDocument? Data)> VerifyAdminAsync(string? password = null, CancellationToken ct = default)
    {
        if (string.IsNullOrEmpty(password))
            return (false, "Senha obrigatória", null);
        return await PostAsync("/admin/verify_admin_login.php",
            new { admin_username = _adminUsername, password }, ct);
    }

    /// <summary>Busca por usuário, e-mail ou ID; limit 0 = todas (compatível com o PHP antigo).</summary>
    public async Task<(bool Ok, string Error, JsonDocument? Data)> ListAccountsAsync(
        string? search = null, int limit = 0, int offset = 0, CancellationToken ct = default) =>
        await PostAsync("/admin/list_accounts.php",
            new { admin_username = _adminUsername, search = search ?? "", limit, offset }, ct);

    public async Task<(bool Ok, string Error, JsonDocument? Data)> BanAccountAsync(int accountId, string reason, CancellationToken ct = default) =>
        await PostAsync("/admin/ban_account.php", new { admin_username = _adminUsername, target_user_id = accountId, reason }, ct);

    public async Task<(bool Ok, string Error, JsonDocument? Data)> UnbanAccountAsync(int accountId, CancellationToken ct = default) =>
        await PostAsync("/admin/unban_account.php", new { admin_username = _adminUsername, target_user_id = accountId }, ct);

    public async Task<(bool Ok, string Error, JsonDocument? Data)> ListItemsAsync(
        string? type = null,
        string? rarity = null,
        string? search = null,
        string? equipmentSlot = null,
        CancellationToken ct = default)
    {
        var body = new Dictionary<string, object?> { ["admin_username"] = _adminUsername };
        if (!string.IsNullOrWhiteSpace(type)) body["type"] = type;
        if (!string.IsNullOrWhiteSpace(rarity)) body["rarity"] = rarity;
        if (!string.IsNullOrWhiteSpace(search)) body["search"] = search;
        if (!string.IsNullOrWhiteSpace(equipmentSlot)) body["equipment_slot"] = equipmentSlot;
        return await PostAsync("/admin/list_items.php", body, ct);
    }

    public async Task<(bool Ok, string Error, JsonDocument? Data)> DeleteItemAsync(int itemId, CancellationToken ct = default) =>
        await PostAsync("/admin/delete_item.php", new { admin_username = _adminUsername, item_id = itemId }, ct);

    public async Task<(bool Ok, string Error, JsonDocument? Data)> CreateItemAsync(object item, CancellationToken ct = default)
    {
        var dict = JsonSerializer.SerializeToElement(item).Deserialize<Dictionary<string, object>>() ?? new();
        dict["admin_username"] = _adminUsername;
        return await PostAsync("/admin/create_item.php", dict, ct);
    }

    public async Task<(bool Ok, string Error, JsonDocument? Data)> UpdateItemAsync(object item, CancellationToken ct = default)
    {
        var dict = JsonSerializer.SerializeToElement(item).Deserialize<Dictionary<string, object>>() ?? new();
        dict["admin_username"] = _adminUsername;
        return await PostAsync("/admin/update_item.php", dict, ct);
    }

    public async Task<(bool Ok, string Error, JsonDocument? Data)> ListNpcTemplatesAsync(CancellationToken ct = default) =>
        await PostAsync("/admin/list_npc_templates.php", new { admin_username = _adminUsername }, ct);

    public async Task<(bool Ok, string Error, JsonDocument? Data)> CreateNpcTemplateAsync(object template, CancellationToken ct = default)
    {
        var dict = JsonSerializer.SerializeToElement(template).Deserialize<Dictionary<string, object>>() ?? new();
        dict["admin_username"] = _adminUsername;
        return await PostAsync("/admin/create_npc_template.php", dict, ct);
    }

    public async Task<(bool Ok, string Error, JsonDocument? Data)> UpdateNpcTemplateAsync(object template, CancellationToken ct = default)
    {
        var dict = JsonSerializer.SerializeToElement(template).Deserialize<Dictionary<string, object>>() ?? new();
        dict["admin_username"] = _adminUsername;
        return await PostAsync("/admin/update_npc_template.php", dict, ct);
    }

    public async Task<(bool Ok, string Error, JsonDocument? Data)> SpawnNpcAsync(object spawn, CancellationToken ct = default)
    {
        var dict = JsonSerializer.SerializeToElement(spawn).Deserialize<Dictionary<string, object>>() ?? new();
        dict["admin_username"] = _adminUsername;
        return await PostAsync("/admin/spawn_npc.php", dict, ct);
    }

    public async Task<(bool Ok, string Error, JsonDocument? Data)> ListNpcInstancesAsync(int? zoneId = null, CancellationToken ct = default)
    {
        var body = new Dictionary<string, object?> { ["admin_username"] = _adminUsername };
        if (zoneId.HasValue && zoneId.Value > 0)
            body["zone_id"] = zoneId.Value;
        return await PostAsync("/admin/list_npc_instances.php", body, ct);
    }

    public async Task<(bool Ok, string Error, JsonDocument? Data)> DeleteNpcInstanceAsync(long instanceId, CancellationToken ct = default) =>
        await PostAsync("/admin/delete_npc_instance.php", new { admin_username = _adminUsername, npc_instance_id = instanceId }, ct);

    public async Task<(bool Ok, string Error, JsonDocument? Data)> UpdateNpcInstanceAsync(
        long instanceId,
        int zoneId,
        float posX,
        float posY,
        float posZ,
        float yaw,
        CancellationToken ct = default) =>
        await PostAsync("/admin/update_npc_instance.php", new
        {
            admin_username = _adminUsername,
            npc_instance_id = instanceId,
            zone_id = zoneId,
            pos_x = posX,
            pos_y = posY,
            pos_z = posZ,
            yaw,
        }, ct);

    public async Task<(bool Ok, string Error, JsonDocument? Data)> ListNpcLootEntriesAsync(int npcTemplateId, CancellationToken ct = default) =>
        await PostAsync("/admin/list_npc_loot_entries.php", new { admin_username = _adminUsername, npc_template_id = npcTemplateId }, ct);

    public async Task<(bool Ok, string Error, JsonDocument? Data)> CreateNpcLootEntryAsync(object payload, CancellationToken ct = default)
    {
        var dict = JsonSerializer.SerializeToElement(payload).Deserialize<Dictionary<string, object>>() ?? new();
        dict["admin_username"] = _adminUsername;
        return await PostAsync("/admin/create_npc_loot_entry.php", dict, ct);
    }

    public async Task<(bool Ok, string Error, JsonDocument? Data)> UpdateNpcLootEntryAsync(object payload, CancellationToken ct = default)
    {
        var dict = JsonSerializer.SerializeToElement(payload).Deserialize<Dictionary<string, object>>() ?? new();
        dict["admin_username"] = _adminUsername;
        return await PostAsync("/admin/update_npc_loot_entry.php", dict, ct);
    }

    public async Task<(bool Ok, string Error, JsonDocument? Data)> DeleteNpcLootEntryAsync(int lootEntryId, CancellationToken ct = default) =>
        await PostAsync("/admin/delete_npc_loot_entry.php", new { admin_username = _adminUsername, loot_entry_id = lootEntryId }, ct);

    public async Task<(bool Ok, string Error, JsonDocument? Data)> EnsureNpcVendorAsync(object payload, CancellationToken ct = default)
    {
        var dict = JsonSerializer.SerializeToElement(payload).Deserialize<Dictionary<string, object>>() ?? new();
        dict["admin_username"] = _adminUsername;
        return await PostAsync("/admin/ensure_npc_vendor.php", dict, ct);
    }

    public async Task<(bool Ok, string Error, JsonDocument? Data)> ListNpcVendorStockAsync(int npcTemplateId, CancellationToken ct = default) =>
        await PostAsync("/admin/list_npc_vendor_stock.php", new { admin_username = _adminUsername, npc_template_id = npcTemplateId }, ct);

    public async Task<(bool Ok, string Error, JsonDocument? Data)> CreateNpcVendorStockAsync(object payload, CancellationToken ct = default)
    {
        var dict = JsonSerializer.SerializeToElement(payload).Deserialize<Dictionary<string, object>>() ?? new();
        dict["admin_username"] = _adminUsername;
        return await PostAsync("/admin/create_npc_vendor_stock.php", dict, ct);
    }

    public async Task<(bool Ok, string Error, JsonDocument? Data)> UpdateNpcVendorStockAsync(object payload, CancellationToken ct = default)
    {
        var dict = JsonSerializer.SerializeToElement(payload).Deserialize<Dictionary<string, object>>() ?? new();
        dict["admin_username"] = _adminUsername;
        return await PostAsync("/admin/update_npc_vendor_stock.php", dict, ct);
    }

    public async Task<(bool Ok, string Error, JsonDocument? Data)> DeleteNpcVendorStockAsync(int stockId, CancellationToken ct = default) =>
        await PostAsync("/admin/delete_npc_vendor_stock.php", new { admin_username = _adminUsername, stock_id = stockId }, ct);

    public async Task<(bool Ok, string Error, JsonDocument? Data)> ListNpcQuestOffersAsync(int npcTemplateId, CancellationToken ct = default) =>
        await PostAsync("/admin/list_npc_quest_offers.php", new { admin_username = _adminUsername, npc_template_id = npcTemplateId }, ct);

    public async Task<(bool Ok, string Error, JsonDocument? Data)> GetQuestAdminAsync(int questId, CancellationToken ct = default) =>
        await PostAsync("/admin/get_quest_admin.php", new { admin_username = _adminUsername, quest_id = questId }, ct);

    public async Task<(bool Ok, string Error, JsonDocument? Data)> CreateQuestAsync(object payload, CancellationToken ct = default)
    {
        var dict = JsonSerializer.SerializeToElement(payload).Deserialize<Dictionary<string, object>>() ?? new();
        dict["admin_username"] = _adminUsername;
        return await PostAsync("/admin/create_quest.php", dict, ct);
    }

    public async Task<(bool Ok, string Error, JsonDocument? Data)> UpdateQuestAsync(object payload, CancellationToken ct = default)
    {
        var dict = JsonSerializer.SerializeToElement(payload).Deserialize<Dictionary<string, object>>() ?? new();
        dict["admin_username"] = _adminUsername;
        return await PostAsync("/admin/update_quest.php", dict, ct);
    }

    public async Task<(bool Ok, string Error, JsonDocument? Data)> DeleteQuestAsync(object payload, CancellationToken ct = default)
    {
        var dict = JsonSerializer.SerializeToElement(payload).Deserialize<Dictionary<string, object>>() ?? new();
        dict["admin_username"] = _adminUsername;
        return await PostAsync("/admin/delete_quest.php", dict, ct);
    }

    public async Task<(bool Ok, string Error, JsonDocument? Data)> LinkNpcQuestOfferAsync(object payload, CancellationToken ct = default)
    {
        var dict = JsonSerializer.SerializeToElement(payload).Deserialize<Dictionary<string, object>>() ?? new();
        dict["admin_username"] = _adminUsername;
        return await PostAsync("/admin/link_npc_quest_offer.php", dict, ct);
    }

    public async Task<(bool Ok, string Error, JsonDocument? Data)> ListExpZonesAsync(CancellationToken ct = default) =>
        await PostAsync("/admin/list_exp_zones.php", new { admin_username = _adminUsername }, ct);

    public async Task<(bool Ok, string Error, JsonDocument? Data)> UpsertExpZoneAsync(object payload, CancellationToken ct = default)
    {
        var dict = JsonSerializer.SerializeToElement(payload).Deserialize<Dictionary<string, object>>() ?? new();
        dict["admin_username"] = _adminUsername;
        return await PostAsync("/admin/upsert_exp_zone.php", dict, ct);
    }

    public async Task<(bool Ok, string Error, JsonDocument? Data)> GetEnchantConfigAsync(CancellationToken ct = default) =>
        await PostAsync("/admin/get_enchant_config.php", new { admin_username = _adminUsername }, ct);

    public async Task<(bool Ok, string Error, JsonDocument? Data)> UpsertEnchantConfigAsync(object payload, CancellationToken ct = default)
    {
        var dict = JsonSerializer.SerializeToElement(payload).Deserialize<Dictionary<string, object>>() ?? new();
        dict["admin_username"] = _adminUsername;
        return await PostAsync("/admin/upsert_enchant_config.php", dict, ct);
    }

    public async Task<(bool Ok, string Error, JsonDocument? Data)> GetRefinementConfigAsync(CancellationToken ct = default) =>
        await PostAsync("/admin/get_refinement_config.php", new { admin_username = _adminUsername }, ct);

    public async Task<(bool Ok, string Error, JsonDocument? Data)> UpsertRefinementConfigAsync(object payload, CancellationToken ct = default)
    {
        var dict = JsonSerializer.SerializeToElement(payload).Deserialize<Dictionary<string, object>>() ?? new();
        dict["admin_username"] = _adminUsername;
        return await PostAsync("/admin/upsert_refinement_config.php", dict, ct);
    }

    public async Task<(bool Ok, string Error, JsonDocument? Data)> ListSkillsAsync(
        int? classId = null,
        int? typeId = null,
        string? search = null,
        CancellationToken ct = default)
    {
        var body = new Dictionary<string, object?> { ["admin_username"] = _adminUsername };
        if (classId is > 0) body["class_id"] = classId.Value;
        if (typeId is > 0) body["type_id"] = typeId.Value;
        if (!string.IsNullOrWhiteSpace(search)) body["search"] = search;
        return await PostAsync("/admin/list_skills.php", body, ct);
    }

    public async Task<(bool Ok, string Error, JsonDocument? Data)> GetSkillAsync(int skillId, CancellationToken ct = default) =>
        await PostAsync("/admin/get_skill.php", new { admin_username = _adminUsername, skill_id = skillId }, ct);

    public async Task<(bool Ok, string Error, JsonDocument? Data)> ListSkillLookupsAsync(CancellationToken ct = default) =>
        await PostAsync("/admin/list_skill_lookups.php", new { admin_username = _adminUsername }, ct);

    public async Task<(bool Ok, string Error, JsonDocument? Data)> CreateSkillAsync(object payload, CancellationToken ct = default)
    {
        var dict = JsonSerializer.SerializeToElement(payload).Deserialize<Dictionary<string, object>>() ?? new();
        dict["admin_username"] = _adminUsername;
        return await PostAsync("/admin/create_skill.php", dict, ct);
    }

    public async Task<(bool Ok, string Error, JsonDocument? Data)> UpdateSkillAsync(object payload, CancellationToken ct = default)
    {
        var dict = JsonSerializer.SerializeToElement(payload).Deserialize<Dictionary<string, object>>() ?? new();
        dict["admin_username"] = _adminUsername;
        return await PostAsync("/admin/update_skill.php", dict, ct);
    }

    public async Task<(bool Ok, string Error, JsonDocument? Data)> DeleteSkillAsync(int skillId, CancellationToken ct = default) =>
        await PostAsync("/admin/delete_skill.php", new { admin_username = _adminUsername, skill_id = skillId }, ct);

    public async Task<(bool Ok, string Error, JsonDocument? Data)> ListNpcSkillsAsync(string? search = null, CancellationToken ct = default)
    {
        var body = new Dictionary<string, object?> { ["admin_username"] = _adminUsername };
        if (!string.IsNullOrWhiteSpace(search)) body["search"] = search;
        return await PostAsync("/admin/list_npc_skills.php", body, ct);
    }

    public async Task<(bool Ok, string Error, JsonDocument? Data)> GetNpcSkillAsync(int npcSkillId, CancellationToken ct = default) =>
        await PostAsync("/admin/get_npc_skill.php", new { admin_username = _adminUsername, npc_skill_id = npcSkillId }, ct);

    public async Task<(bool Ok, string Error, JsonDocument? Data)> CreateNpcSkillAsync(object payload, CancellationToken ct = default)
    {
        var dict = JsonSerializer.SerializeToElement(payload).Deserialize<Dictionary<string, object>>() ?? new();
        dict["admin_username"] = _adminUsername;
        return await PostAsync("/admin/create_npc_skill.php", dict, ct);
    }

    public async Task<(bool Ok, string Error, JsonDocument? Data)> UpdateNpcSkillAsync(object payload, CancellationToken ct = default)
    {
        var dict = JsonSerializer.SerializeToElement(payload).Deserialize<Dictionary<string, object>>() ?? new();
        dict["admin_username"] = _adminUsername;
        return await PostAsync("/admin/update_npc_skill.php", dict, ct);
    }

    public async Task<(bool Ok, string Error, JsonDocument? Data)> DeleteNpcSkillAsync(int npcSkillId, CancellationToken ct = default) =>
        await PostAsync("/admin/delete_npc_skill.php", new { admin_username = _adminUsername, npc_skill_id = npcSkillId }, ct);

    public async Task<(bool Ok, string Error, JsonDocument? Data)> ListNpcTemplateSkillsAsync(int npcTemplateId, CancellationToken ct = default) =>
        await PostAsync("/admin/list_npc_template_skills.php", new { admin_username = _adminUsername, npc_template_id = npcTemplateId }, ct);

    public async Task<(bool Ok, string Error, JsonDocument? Data)> SetNpcTemplateSkillsAsync(int npcTemplateId, object skills, CancellationToken ct = default) =>
        await PostAsync("/admin/set_npc_template_skills.php", new
        {
            admin_username = _adminUsername,
            npc_template_id = npcTemplateId,
            skills
        }, ct);

    /// <summary>R5: calcula os ranks 1..max do formulário (sem salvar) e devolve alertas de validação.</summary>
    public async Task<(bool Ok, string Error, JsonDocument? Data)> PreviewSkillRanksAsync(object payload, CancellationToken ct = default)
    {
        var dict = JsonSerializer.SerializeToElement(payload).Deserialize<Dictionary<string, object>>() ?? new();
        dict["admin_username"] = _adminUsername;
        return await PostAsync("/admin/preview_skill_ranks.php", dict, ct);
    }

    public async Task<(bool Ok, string Error, JsonDocument? Data)> UpsertSkillRankScalingAsync(object payload, CancellationToken ct = default)
    {
        var dict = JsonSerializer.SerializeToElement(payload).Deserialize<Dictionary<string, object>>() ?? new();
        dict["admin_username"] = _adminUsername;
        return await PostAsync("/admin/upsert_skill_rank_scaling.php", dict, ct);
    }

    public async Task<(bool Ok, string Error, JsonDocument? Data)> DeleteSkillRankScalingAsync(
        int skillId, int rank, int scalingId = 0, CancellationToken ct = default) =>
        await PostAsync("/admin/delete_skill_rank_scaling.php", new
        {
            admin_username = _adminUsername,
            skill_id = skillId,
            rank,
            scaling_id = scalingId
        }, ct);

    public async Task<(bool Ok, string Error, JsonDocument? Data)> ReloadSkillsPhpAsync(CancellationToken ct = default) =>
        await PostAsync("/admin/reload_skills.php", new { admin_username = _adminUsername }, ct);

    public async Task<(bool Ok, string Error, JsonDocument? Data)> ListClassesAsync(CancellationToken ct = default) =>
        await PostAsync("/admin/list_classes.php", new { admin_username = _adminUsername }, ct);

    public async Task<(bool Ok, string Error, JsonDocument? Data)> CreateClassAsync(object payload, CancellationToken ct = default)
    {
        var dict = JsonSerializer.SerializeToElement(payload).Deserialize<Dictionary<string, object>>() ?? new();
        dict["admin_username"] = _adminUsername;
        return await PostAsync("/admin/create_class.php", dict, ct);
    }

    public async Task<(bool Ok, string Error, JsonDocument? Data)> UpdateClassAsync(object payload, CancellationToken ct = default)
    {
        var dict = JsonSerializer.SerializeToElement(payload).Deserialize<Dictionary<string, object>>() ?? new();
        dict["admin_username"] = _adminUsername;
        return await PostAsync("/admin/update_class.php", dict, ct);
    }

    public async Task<(bool Ok, string Error, JsonDocument? Data)> DeleteClassAsync(int classId, CancellationToken ct = default) =>
        await PostAsync("/admin/delete_class.php", new { admin_username = _adminUsername, class_id = classId }, ct);

    public async Task<(bool Ok, string Error, JsonDocument? Data)> ListAppearancePartsAsync(string? search = null, CancellationToken ct = default) =>
        await PostAsync("/admin/list_appearance_parts.php", new { admin_username = _adminUsername, search }, ct);

    public async Task<(bool Ok, string Error, JsonDocument? Data)> CreateAppearancePartAsync(object payload, CancellationToken ct = default)
    {
        var dict = JsonSerializer.SerializeToElement(payload).Deserialize<Dictionary<string, object>>() ?? new();
        dict["admin_username"] = _adminUsername;
        return await PostAsync("/admin/create_appearance_part.php", dict, ct);
    }

    public async Task<(bool Ok, string Error, JsonDocument? Data)> UpdateAppearancePartAsync(object payload, CancellationToken ct = default)
    {
        var dict = JsonSerializer.SerializeToElement(payload).Deserialize<Dictionary<string, object>>() ?? new();
        dict["admin_username"] = _adminUsername;
        return await PostAsync("/admin/update_appearance_part.php", dict, ct);
    }

    public async Task<(bool Ok, string Error, JsonDocument? Data)> DeleteAppearancePartAsync(int appearancePartId, CancellationToken ct = default) =>
        await PostAsync("/admin/delete_appearance_part.php", new { admin_username = _adminUsername, appearance_part_id = appearancePartId }, ct);

    // --- Missões de guilda (guild_mission_templates) ---
    public async Task<(bool Ok, string Error, JsonDocument? Data)> ListGuildMissionTemplatesAsync(CancellationToken ct = default) =>
        await PostAsync("/admin/list_guild_mission_templates.php", new { admin_username = _adminUsername }, ct);

    public async Task<(bool Ok, string Error, JsonDocument? Data)> CreateGuildMissionTemplateAsync(object payload, CancellationToken ct = default)
    {
        var dict = JsonSerializer.SerializeToElement(payload).Deserialize<Dictionary<string, object>>() ?? new();
        dict["admin_username"] = _adminUsername;
        return await PostAsync("/admin/create_guild_mission_template.php", dict, ct);
    }

    public async Task<(bool Ok, string Error, JsonDocument? Data)> UpdateGuildMissionTemplateAsync(object payload, CancellationToken ct = default)
    {
        var dict = JsonSerializer.SerializeToElement(payload).Deserialize<Dictionary<string, object>>() ?? new();
        dict["admin_username"] = _adminUsername;
        return await PostAsync("/admin/update_guild_mission_template.php", dict, ct);
    }

    // --- Instâncias (instance_templates, etapa 4) ---
    public async Task<(bool Ok, string Error, JsonDocument? Data)> ListInstanceTemplatesAsync(CancellationToken ct = default) =>
        await PostAsync("/admin/list_instance_templates.php", new { admin_username = _adminUsername }, ct);

    public async Task<(bool Ok, string Error, JsonDocument? Data)> CreateInstanceTemplateAsync(object payload, CancellationToken ct = default)
    {
        var dict = JsonSerializer.SerializeToElement(payload).Deserialize<Dictionary<string, object>>() ?? new();
        dict["admin_username"] = _adminUsername;
        return await PostAsync("/admin/create_instance_template.php", dict, ct);
    }

    public async Task<(bool Ok, string Error, JsonDocument? Data)> UpdateInstanceTemplateAsync(object payload, CancellationToken ct = default)
    {
        var dict = JsonSerializer.SerializeToElement(payload).Deserialize<Dictionary<string, object>>() ?? new();
        dict["admin_username"] = _adminUsername;
        return await PostAsync("/admin/update_instance_template.php", dict, ct);
    }

    /// <summary>Etapa 4/5: NPC do molde de instância, NPC portal (0 = NULL) e papel na dungeon ("" = comum).
    /// Arena (etapa C): isArenaMaster = conversar com o NPC abre a fila. E5: packGroup ("" = sem pack).</summary>
    public async Task<(bool Ok, string Error, JsonDocument? Data)> UpdateNpcInstanceInstanceFieldsAsync(
        int npcInstanceId, int instanceTemplateId, int portalInstanceTemplateId, string dungeonRole = "",
        bool isArenaMaster = false, string packGroup = "", CancellationToken ct = default) =>
        await PostAsync("/admin/update_npc_instance.php", new
        {
            admin_username = _adminUsername,
            npc_instance_id = npcInstanceId,
            instance_template_id = instanceTemplateId,
            portal_instance_template_id = portalInstanceTemplateId,
            dungeon_role = dungeonRole ?? "",
            is_arena_master = isArenaMaster ? 1 : 0,
            pack_group = packGroup ?? "",
        }, ct);

    // --- Chefes com fases (etapa 5b) ---
    public async Task<(bool Ok, string Error, JsonDocument? Data)> GetBossConfigAsync(int npcTemplateId, CancellationToken ct = default) =>
        await PostAsync("/admin/get_boss_config.php",
            new { admin_username = _adminUsername, npc_template_id = npcTemplateId }, ct);

    public async Task<(bool Ok, string Error, JsonDocument? Data)> SaveBossConfigAsync(object payload, CancellationToken ct = default)
    {
        var dict = JsonSerializer.SerializeToElement(payload).Deserialize<Dictionary<string, object>>() ?? new();
        dict["admin_username"] = _adminUsername;
        return await PostAsync("/admin/save_boss_config.php", dict, ct);
    }

    // --- PvP e duelo (etapa 6) ---
    public async Task<(bool Ok, string Error, JsonDocument? Data)> GetPvpSettingsAsync(CancellationToken ct = default) =>
        await PostAsync("/admin/get_pvp_settings.php", new { admin_username = _adminUsername }, ct);

    public async Task<(bool Ok, string Error, JsonDocument? Data)> SavePvpSettingsAsync(
        IDictionary<string, object?> settings, CancellationToken ct = default) =>
        await PostAsync("/admin/save_pvp_settings.php", new { admin_username = _adminUsername, settings }, ct);

    // --- Arena (etapa B de PLANO_ARENA_BOTS_UE561.md) ---
    public async Task<(bool Ok, string Error, JsonDocument? Data)> GetArenaSettingsAsync(CancellationToken ct = default) =>
        await PostAsync("/admin/get_arena_settings.php", new { admin_username = _adminUsername }, ct);

    /// <summary>modes: uma entrada por modo (mode = 1, 3 ou 5) com os campos de arena_settings.</summary>
    public async Task<(bool Ok, string Error, JsonDocument? Data)> SaveArenaSettingsAsync(
        IEnumerable<IDictionary<string, object?>> modes, CancellationToken ct = default) =>
        await PostAsync("/admin/save_arena_settings.php", new { admin_username = _adminUsername, modes }, ct);

    /// <summary>Histórico (arena_matches). mode 0 e playerId 0 = sem filtro.</summary>
    public async Task<(bool Ok, string Error, JsonDocument? Data)> ListArenaMatchesAsync(
        int limit, int mode, int playerId, CancellationToken ct = default) =>
        await PostAsync("/admin/list_arena_matches.php",
            new { admin_username = _adminUsername, limit, mode, player_id = playerId }, ct);

    // --- Arena: fila, ranking e temporadas (etapa C) ---
    /// <summary>Ranking (arena_ratings). seasonId 0 = temporada ativa; search = nome parcial.</summary>
    public async Task<(bool Ok, string Error, JsonDocument? Data)> ListArenaRatingsAsync(
        int mode, int seasonId, int limit, string search, CancellationToken ct = default) =>
        await PostAsync("/admin/list_arena_ratings.php",
            new { admin_username = _adminUsername, mode, season_id = seasonId, limit, search = search ?? "" }, ct);

    public async Task<(bool Ok, string Error, JsonDocument? Data)> ListArenaSeasonsAsync(CancellationToken ct = default) =>
        await PostAsync("/admin/list_arena_seasons.php", new { admin_username = _adminUsername }, ct);

    /// <summary>Encerra a temporada ativa e abre uma nova (soft reset em %).</summary>
    public async Task<(bool Ok, string Error, JsonDocument? Data)> StartArenaSeasonAsync(
        string name, int softResetPercent, CancellationToken ct = default) =>
        await PostAsync("/admin/save_arena_season.php",
            new { admin_username = _adminUsername, action = "start", name, soft_reset_percent = softResetPercent }, ct);

    public async Task<(bool Ok, string Error, JsonDocument? Data)> ListArenaQueueAsync(CancellationToken ct = default) =>
        await PostAsync("/admin/list_arena_queue.php", new { admin_username = _adminUsername }, ct);

    // --- Arena: aposta e bilheteria (etapa E) ---
    /// <summary>kind: "" (os dois), "wager" ou "ticket". matchId/playerId 0 = sem filtro.</summary>
    public async Task<(bool Ok, string Error, JsonDocument? Data)> ListArenaWagersAsync(
        int limit, int matchId, int playerId, string kind, CancellationToken ct = default) =>
        await PostAsync("/admin/list_arena_wagers.php",
            new { admin_username = _adminUsername, limit, match_id = matchId, player_id = playerId, kind }, ct);

    // --- Perfis de IA dos mobs (npc_ai_profiles) ---
    public async Task<(bool Ok, string Error, JsonDocument? Data)> ListNpcAiProfilesAsync(CancellationToken ct = default) =>
        await PostAsync("/admin/list_npc_ai_profiles.php", new { admin_username = _adminUsername }, ct);

    /// <summary>Cria (profile_id 0) ou grava o perfil. Campos fora da faixa são cortados no PHP.</summary>
    public async Task<(bool Ok, string Error, JsonDocument? Data)> SaveNpcAiProfileAsync(
        IDictionary<string, object?> profile, CancellationToken ct = default) =>
        await PostAsync("/admin/save_npc_ai_profile.php",
            new { admin_username = _adminUsername, action = "save", profile }, ct);

    /// <summary>Exclui o perfil; os templates que o usavam voltam para 0 (padrão pelo papel).</summary>
    public async Task<(bool Ok, string Error, JsonDocument? Data)> DeleteNpcAiProfileAsync(
        int profileId, CancellationToken ct = default) =>
        await PostAsync("/admin/save_npc_ai_profile.php",
            new { admin_username = _adminUsername, action = "delete", profile_id = profileId }, ct);

    // --- Arena: perfis de bot (etapa D3) ---
    public async Task<(bool Ok, string Error, JsonDocument? Data)> ListArenaBotProfilesAsync(CancellationToken ct = default) =>
        await PostAsync("/admin/list_arena_bot_profiles.php", new { admin_username = _adminUsername }, ct);

    /// <summary>Cria (profile_id 0) ou grava o perfil; kits e regras substituem os atuais.</summary>
    public async Task<(bool Ok, string Error, JsonDocument? Data)> SaveArenaBotProfileAsync(
        IDictionary<string, object?> profile, IEnumerable<IDictionary<string, object?>> kits,
        IEnumerable<IDictionary<string, object?>> rules, CancellationToken ct = default) =>
        await PostAsync("/admin/save_arena_bot_profile.php",
            new { admin_username = _adminUsername, action = "save", profile, kits, rules }, ct);

    public async Task<(bool Ok, string Error, JsonDocument? Data)> DeleteArenaBotProfileAsync(
        int profileId, CancellationToken ct = default) =>
        await PostAsync("/admin/save_arena_bot_profile.php",
            new { admin_username = _adminUsername, action = "delete", profile_id = profileId }, ct);

    /// <summary>Cria count (1-50) personagens bot do perfil na conta umbra_bots.</summary>
    public async Task<(bool Ok, string Error, JsonDocument? Data)> GenerateArenaBotsAsync(
        int profileId, int count, CancellationToken ct = default) =>
        await PostAsync("/admin/generate_arena_bots.php",
            new { admin_username = _adminUsername, profile_id = profileId, count }, ct);

    // --- Canais e segurança (Fase 1 de PLANO_CANAIS_WORLD.md) ---
    public async Task<(bool Ok, string Error, JsonDocument? Data)> ListGameServersAsync(CancellationToken ct = default) =>
        await PostAsync("/admin/list_game_servers.php", new { admin_username = _adminUsername }, ct);

    public async Task<(bool Ok, string Error, JsonDocument? Data)> UpdateGameServerAsync(
        int serverId, IDictionary<string, object?> server, CancellationToken ct = default) =>
        await PostAsync("/admin/update_game_server.php",
            new { admin_username = _adminUsername, server_id = serverId, server }, ct);

    public async Task<(bool Ok, string Error, JsonDocument? Data)> ListSecurityEventsAsync(
        string kind, int accountId, int hours, int limit, CancellationToken ct = default) =>
        await PostAsync("/admin/list_security_events.php",
            new { admin_username = _adminUsername, kind, account_id = accountId, hours, limit }, ct);

    // --- Fórmulas de combate ---
    public async Task<(bool Ok, string Error, JsonDocument? Data)> GetCombatFormulasAsync(CancellationToken ct = default) =>
        await PostAsync("/admin/get_combat_formulas.php", new { admin_username = _adminUsername }, ct);

    public async Task<(bool Ok, string Error, JsonDocument? Data)> SaveCombatFormulasAsync(
        IDictionary<string, object?> settings, CancellationToken ct = default) =>
        await PostAsync("/admin/save_combat_formulas.php", new { admin_username = _adminUsername, settings }, ct);

    // --- Conjuntos de equipamento ---
    public async Task<(bool Ok, string Error, JsonDocument? Data)> ListItemSetsAsync(CancellationToken ct = default) =>
        await PostAsync("/admin/list_item_sets.php", new { admin_username = _adminUsername }, ct);

    public async Task<(bool Ok, string Error, JsonDocument? Data)> UpdateItemSetBonusAsync(
        int bonusId, IDictionary<string, object?> fields, CancellationToken ct = default) =>
        await PostAsync("/admin/update_item_set_bonus.php",
            new { admin_username = _adminUsername, bonus_id = bonusId, fields }, ct);

    // --- Dungeons (etapa 5) ---
    public async Task<(bool Ok, string Error, JsonDocument? Data)> ListDungeonDifficultiesAsync(int instanceTemplateId, CancellationToken ct = default) =>
        await PostAsync("/admin/list_dungeon_difficulties.php",
            new { admin_username = _adminUsername, instance_template_id = instanceTemplateId }, ct);

    public async Task<(bool Ok, string Error, JsonDocument? Data)> SaveDungeonDifficultiesAsync(int instanceTemplateId,
        IEnumerable<object> difficulties, CancellationToken ct = default) =>
        await PostAsync("/admin/save_dungeon_difficulties.php",
            new { admin_username = _adminUsername, instance_template_id = instanceTemplateId, difficulties }, ct);

    public async Task<(bool Ok, string Error, JsonDocument? Data)> ListDungeonRewardsAsync(int instanceTemplateId, CancellationToken ct = default) =>
        await PostAsync("/admin/list_dungeon_rewards.php",
            new { admin_username = _adminUsername, instance_template_id = instanceTemplateId }, ct);

    public async Task<(bool Ok, string Error, JsonDocument? Data)> SaveDungeonRewardsAsync(int instanceTemplateId,
        IEnumerable<object> rewards, CancellationToken ct = default) =>
        await PostAsync("/admin/save_dungeon_rewards.php",
            new { admin_username = _adminUsername, instance_template_id = instanceTemplateId, rewards }, ct);

    // --- Companheiros (companion_templates) ---
    public async Task<(bool Ok, string Error, JsonDocument? Data)> ListCompanionTemplatesAsync(CancellationToken ct = default) =>
        await PostAsync("/admin/list_companion_templates.php", new { admin_username = _adminUsername }, ct);

    public async Task<(bool Ok, string Error, JsonDocument? Data)> CreateCompanionTemplateAsync(object payload, CancellationToken ct = default)
    {
        var dict = JsonSerializer.SerializeToElement(payload).Deserialize<Dictionary<string, object>>() ?? new();
        dict["admin_username"] = _adminUsername;
        return await PostAsync("/admin/create_companion_template.php", dict, ct);
    }

    public async Task<(bool Ok, string Error, JsonDocument? Data)> UpdateCompanionTemplateAsync(object payload, CancellationToken ct = default)
    {
        var dict = JsonSerializer.SerializeToElement(payload).Deserialize<Dictionary<string, object>>() ?? new();
        dict["admin_username"] = _adminUsername;
        return await PostAsync("/admin/update_companion_template.php", dict, ct);
    }

    public async Task<(bool Ok, string Error, JsonDocument? Data)> ListCraftRecipesAsync(string? search = null, string? craftCategory = null, CancellationToken ct = default) =>
        await PostAsync("/admin/list_craft_recipes.php", new { admin_username = _adminUsername, search, craft_category = craftCategory }, ct);

    public async Task<(bool Ok, string Error, JsonDocument? Data)> CreateCraftRecipeAsync(object payload, CancellationToken ct = default)
    {
        var node = JsonSerializer.SerializeToNode(payload) as JsonObject ?? new JsonObject();
        node["admin_username"] = _adminUsername;
        return await PostAsync("/admin/create_craft_recipe.php", node, ct);
    }

    public async Task<(bool Ok, string Error, JsonDocument? Data)> UpdateCraftRecipeAsync(object payload, CancellationToken ct = default)
    {
        var node = JsonSerializer.SerializeToNode(payload) as JsonObject ?? new JsonObject();
        node["admin_username"] = _adminUsername;
        return await PostAsync("/admin/update_craft_recipe.php", node, ct);
    }

    public async Task<(bool Ok, string Error, JsonDocument? Data)> DeleteCraftRecipeAsync(int recipeId, CancellationToken ct = default) =>
        await PostAsync("/admin/delete_craft_recipe.php", new { admin_username = _adminUsername, recipe_id = recipeId }, ct);

    public async Task<(bool Ok, string Error, JsonDocument? Data)> ListClassSkillsAsync(int classId, CancellationToken ct = default) =>
        await PostAsync("/admin/list_class_skills.php", new { admin_username = _adminUsername, class_id = classId }, ct);

    public async Task<(bool Ok, string Error, JsonDocument? Data)> UpsertClassSkillAnimsAsync(object payload, CancellationToken ct = default)
    {
        var dict = JsonSerializer.SerializeToElement(payload).Deserialize<Dictionary<string, object>>() ?? new();
        dict["admin_username"] = _adminUsername;
        return await PostAsync("/admin/upsert_class_skill_anims.php", dict, ct);
    }

    public async Task<(bool Ok, string Error, JsonDocument? Data)> ListProgressionAsync(CancellationToken ct = default) =>
        await PostAsync("/admin/list_progression.php", new { admin_username = _adminUsername }, ct);

    public async Task<(bool Ok, string Error, JsonDocument? Data)> UpsertProgressionAsync(object payload, CancellationToken ct = default)
    {
        var node = JsonSerializer.SerializeToNode(payload) as JsonObject ?? new JsonObject();
        node["admin_username"] = _adminUsername;
        return await PostAsync("/admin/upsert_progression.php", node, ct);
    }

    public async Task<(bool Ok, string Error, JsonDocument? Data)> GetGameRatesAsync(CancellationToken ct = default) =>
        await PostAsync("/admin/get_game_rates.php", new { admin_username = _adminUsername }, ct);

    public async Task<(bool Ok, string Error, JsonDocument? Data)> SetGameRatesAsync(double expMultiplier, double dropMultiplier, CancellationToken ct = default) =>
        await PostAsync("/admin/set_game_rates.php", new
        {
            admin_username = _adminUsername,
            exp_multiplier = expMultiplier,
            drop_multiplier = dropMultiplier,
        }, ct);

    public async Task<(bool Ok, string Error, JsonDocument? Data)> GetPlayerInspectorAsync(int playerId, CancellationToken ct = default) =>
        await PostAsync("/admin/player_inspector.php", new { admin_username = _adminUsername, player_id = playerId }, ct);

    /// <summary>Define as abas extras da bolsa do personagem (0-2; +25 slots cada).</summary>
    public async Task<(bool Ok, string Error, JsonDocument? Data)> SetPlayerInventoryTabsAsync(int playerId, int extraTabs, CancellationToken ct = default) =>
        await PostAsync("/admin/set_player_inventory_tabs.php", new { admin_username = _adminUsername, player_id = playerId, inventory_extra_tabs = extraTabs }, ct);

    public async Task<(bool Ok, string Error, JsonDocument? Data)> GetProjectStateSummaryAsync(CancellationToken ct = default) =>
        await PostAsync("/admin/project_state_summary.php", new { admin_username = _adminUsername }, ct);

    public async Task<(bool Ok, string Error, JsonDocument? Data)> LogAdminAuditAsync(
        string operatorName, string action, string details, CancellationToken ct = default) =>
        await PostAsync("/admin/log_admin_audit.php", new
        {
            admin_username = _adminUsername,
            operator_name = operatorName,
            action,
            details,
        }, ct);

    public async Task<(bool Ok, string Error, JsonDocument? Data)> ListAdminAuditAsync(
        string? actionFilter = null, int limit = 300, CancellationToken ct = default) =>
        await PostAsync("/admin/list_admin_audit.php", new
        {
            admin_username = _adminUsername,
            action = actionFilter ?? "",
            limit,
        }, ct);

    public async Task<(bool Ok, string Error, JsonDocument? Data)> ListGuildsAsync(string? search = null, CancellationToken ct = default) =>
        await PostAsync("/admin/list_guilds.php", new { admin_username = _adminUsername, search = search ?? "", limit = 200 }, ct);

    public async Task<(bool Ok, string Error, JsonDocument? Data)> GetGuildAsync(int guildId, CancellationToken ct = default) =>
        await PostAsync("/admin/get_guild.php", new { admin_username = _adminUsername, guild_id = guildId }, ct);

    public async Task<(bool Ok, string Error, JsonDocument? Data)> KickGuildMemberAsync(int guildId, int playerId, CancellationToken ct = default) =>
        await PostAsync("/admin/kick_guild_member.php", new { admin_username = _adminUsername, guild_id = guildId, player_id = playerId }, ct);

    public async Task<(bool Ok, string Error, JsonDocument? Data)> DisbandGuildAdminAsync(int guildId, CancellationToken ct = default) =>
        await PostAsync("/admin/disband_guild_admin.php", new { admin_username = _adminUsername, guild_id = guildId }, ct);

    public async Task<(bool Ok, string Error, JsonDocument? Data)> TransferGuildOwnerAsync(int guildId, int newLeaderPlayerId, CancellationToken ct = default) =>
        await PostAsync("/admin/transfer_owner_admin.php", new
        {
            admin_username = _adminUsername,
            guild_id = guildId,
            new_leader_player_id = newLeaderPlayerId,
        }, ct);

    public async Task<(bool Ok, string Error, JsonDocument? Data)> ListAuctionsAdminAsync(string status = "active", CancellationToken ct = default) =>
        await PostAsync("/admin/list_auctions_admin.php", new { admin_username = _adminUsername, status, limit = 200 }, ct);

    public async Task<(bool Ok, string Error, JsonDocument? Data)> ForceCancelAuctionAsync(int listingId, CancellationToken ct = default) =>
        await PostAsync("/admin/force_cancel_auction.php", new { admin_username = _adminUsername, listing_id = listingId }, ct);

    public async Task<(bool Ok, string Error, JsonDocument? Data)> ExpireStaleAuctionsAsync(CancellationToken ct = default) =>
        await PostAsync("/admin/expire_stale.php", new { admin_username = _adminUsername }, ct);

    public async Task<(bool Ok, string Error, JsonDocument? Data)> ListMailAdminAsync(int playerId = 0, string? subject = null, CancellationToken ct = default) =>
        await PostAsync("/admin/list_mail_admin.php", new
        {
            admin_username = _adminUsername,
            player_id = playerId,
            subject = subject ?? "",
            limit = 200,
        }, ct);

    public async Task<(bool Ok, string Error, JsonDocument? Data)> AdminSendMailAsync(
        int toPlayerId, string subject, string body, object[]? attachments, CancellationToken ct = default) =>
        await PostAsync("/admin/admin_send_mail.php", new
        {
            admin_username = _adminUsername,
            to_player_id = toPlayerId,
            subject,
            body,
            attachments = attachments ?? Array.Empty<object>(),
        }, ct);

    public async Task<(bool Ok, string Error, JsonDocument? Data)> AdminSendMailAllAsync(
        string subject, string body, object[]? attachments, CancellationToken ct = default) =>
        await PostAsync("/admin/admin_send_mail_all.php", new
        {
            admin_username = _adminUsername,
            subject,
            body,
            confirm_all = true,
            attachments = attachments ?? Array.Empty<object>(),
        }, ct);

    /// <summary>
    /// Chamado quando a API responde 401 (o token do Manager vence em 12 h). Deve pedir a senha de novo
    /// e devolver o token novo, ou null se o operador cancelou. Sem isso, depois de 12 h toda ação
    /// falhava com "Token inválido ou expirado" até fechar o painel.
    /// </summary>
    public Func<Task<string?>>? TokenRefresher { get; set; }

    private readonly SemaphoreSlim _refreshLock = new(1, 1);

    private async Task<(bool Ok, string Error, JsonDocument? Data)> PostAsync(string path, object body, CancellationToken ct)
    {
        var tokenUsed = _adminToken;
        var first = await PostOnceAsync(path, body, ct);
        if (first.Status != 401 || TokenRefresher == null || string.IsNullOrEmpty(tokenUsed)
            || path.Contains("verify_admin_login", StringComparison.OrdinalIgnoreCase))
            return (first.Ok, first.Error, first.Data);

        // Várias chamadas podem receber 401 juntas: só a primeira abre o login; as outras esperam e
        // reaproveitam o token novo.
        await _refreshLock.WaitAsync(ct);
        try
        {
            if (_adminToken == tokenUsed)
            {
                var fresh = await TokenRefresher();
                if (string.IsNullOrWhiteSpace(fresh))
                    return (false, first.Error + " (sessão expirada: entre de novo para continuar)", null);
                _adminToken = fresh;
            }
        }
        finally
        {
            _refreshLock.Release();
        }
        var retry = await PostOnceAsync(path, body, ct);
        return (retry.Ok, retry.Error, retry.Data);
    }

    private async Task<(bool Ok, string Error, JsonDocument? Data, int Status)> PostOnceAsync(string path, object body, CancellationToken ct)
    {
        var url = _baseUrl + path;
        var status = 0;
        try
        {
            using var req = new HttpRequestMessage(HttpMethod.Post, url);
            req.Content = JsonContent.Create(body);
            if (!string.IsNullOrWhiteSpace(_adminToken))
                req.Headers.TryAddWithoutValidation("Authorization", "Bearer " + _adminToken);

            var resp = await Http.SendAsync(req, ct);
            status = (int)resp.StatusCode;
            var text = (await resp.Content.ReadAsStringAsync(ct)).TrimStart();

            if (text.Length == 0)
                return (false, $"Resposta vazia de {url}. Apache/PHP está rodando?", null, status);

            if (text[0] == '<')
            {
                // Preferir o primeiro objeto JSON real ({"...), evitando {main} do Xdebug.
                var jsonStart = text.IndexOf("{\"", StringComparison.Ordinal);
                if (jsonStart < 0)
                    jsonStart = text.IndexOf("{\n", StringComparison.Ordinal);
                if (jsonStart >= 0)
                    text = text[jsonStart..];
                else
                {
                    var snippet = text.Length > 180 ? text[..180] : text;
                    snippet = snippet.Replace('\n', ' ').Replace('\r', ' ');
                    return (false,
                        $"API PHP retornou HTML/erro em vez de JSON ({url}). Trecho: {snippet}",
                        null, status);
                }
            }

            JsonDocument doc;
            try
            {
                doc = JsonDocument.Parse(text);
            }
            catch (JsonException ex)
            {
                return (false, $"JSON inválido de {url}: {ex.Message}", null, status);
            }

            if (!resp.IsSuccessStatusCode)
            {
                var msg = doc.RootElement.TryGetProperty("message", out var m) ? m.GetString() ?? $"HTTP {(int)resp.StatusCode}" : $"HTTP {(int)resp.StatusCode}";
                doc.Dispose();
                return (false, msg, null, status);
            }

            if (!doc.RootElement.TryGetProperty("success", out var s) || s.ValueKind != JsonValueKind.True)
            {
                var msg = doc.RootElement.TryGetProperty("message", out var m) ? m.GetString() ?? "Erro" : "Erro";
                doc.Dispose();
                return (false, msg, null, status);
            }
            return (true, "", doc, status);
        }
        catch (ObjectDisposedException)
        {
            return (false, "Cliente HTTP encerrado (painel fechando).", null, status);
        }
        catch (HttpRequestException ex)
        {
            return (false, $"Não foi possível conectar em {url}. Apache/WAMP está rodando? ({ex.Message})", null, status);
        }
        catch (Exception ex)
        {
            return (false, ex.Message, null, status);
        }
    }

    public void Dispose()
    {
        if (_disposed) return;
        _disposed = true;
        try { _http.Dispose(); } catch { /* ignore */ }
    }
}
