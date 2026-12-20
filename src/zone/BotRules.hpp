#pragma once
// BotRules.hpp — regras puras dos bots da arena (etapa D), sem banco e sem rede.
// Plano: docs_main/PLANO_ARENA_BOTS_UE561.md §5. Guia: docs_main/GUIA_ARENA_BOTS_UE561.md.
// Testado em tests/test_arena_bots.cpp.
//
//  - visual do 117 montado no servidor (porta de aggregate_player_equipped_visual do PHP);
//  - divisão dos pontos de atributo pelo peso do perfil;
//  - rank automático das skills pelo nível;
//  - nível do bot (fixo ou espelho da partida);
//  - rodízio: quem vai para a próxima partida;
//  - bônus de atributo do refino do kit.

#include <algorithm>
#include <array>
#include <cctype>
#include <cmath>
#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>

#include <nlohmann/json.hpp>

#include "zone/MovementProtocol.hpp"

namespace Umbra {
namespace Zone {
namespace BotRules {

/** Máximo de peças de um item num mesmo slot visual (item_visual_max_parts_per_slot do PHP). */
constexpr size_t kMaxVisualPartsPerSlot = 6;
/** Nível máximo aceito para bot (players.level é SMALLINT na prática; a tabela de níveis vai a 50). */
constexpr int32_t kMaxBotLevel = 200;

/** Ordem de slot do PHP (item_visual_equipment_slot_order): desempate entre itens. */
inline int slotOrderIndex(const std::string& slot) {
  static const char* kOrder[] = {"head",     "chest",    "legs",    "feet",     "hands", "main_hand", "off_hand",
                                 "ring",     "amulet",   "necklace", "earring", "bracelet", "mount", "belt"};
  for (int i = 0; i < static_cast<int>(sizeof(kOrder) / sizeof(kOrder[0])); ++i) {
    if (slot == kOrder[i]) return i;
  }
  return 999;
}

/** Slot visual (string do item_templates) → EUmbraEquipmentSlot do UE (byte do 117). 0 = inválido. */
inline uint8_t visualSlotToWire(const std::string& slot) {
  if (slot == "head") return 1;
  if (slot == "chest") return 2;
  if (slot == "legs") return 3;
  if (slot == "feet") return 4;
  if (slot == "hands") return 5;
  if (slot == "main_hand") return 6;
  if (slot == "off_hand") return 7;
  return 0;
}

/** hide_body_slots: só [A-Za-z0-9_], separados por vírgula, sem repetidos, até 256 bytes. */
inline std::string sanitizeHideBodySlots(const nlohmann::json& raw) {
  std::string text;
  if (raw.is_array()) {
    for (const auto& v : raw) {
      if (!v.is_string()) continue;
      if (!text.empty()) text.push_back(',');
      text += v.get<std::string>();
    }
  } else if (raw.is_string()) {
    text = raw.get<std::string>();
  }
  std::vector<std::string> names;
  std::string cur;
  auto flush = [&]() {
    if (!cur.empty() && std::find(names.begin(), names.end(), cur) == names.end()) names.push_back(cur);
    cur.clear();
  };
  for (char c : text) {
    if (c == ',' || c == ';') {
      flush();
    } else if (std::isalnum(static_cast<unsigned char>(c)) || c == '_') {
      cur.push_back(c);
    }
  }
  flush();
  std::string out;
  for (const auto& n : names) {
    if (!out.empty()) out.push_back(',');
    out += n;
  }
  if (out.size() > kEquipHideBodySlotsMaxBytes) out.resize(kEquipHideBodySlotsMaxBytes);
  return out;
}

/** Uma peça visual de um item (já normalizada). */
struct VisualPart {
  std::string slot;
  std::string path;
  bool hideHair = false;
  std::string hideBodySlots;
  std::string materialPath;  // vazio = material da malha
};

/** Lista [{slot|equipment_slot, path|skeletal_mesh_path, hide_hair?, hide_body_slots?, material?}] normalizada. */
inline std::vector<VisualPart> normalizeVisualEntries(const nlohmann::json& list) {
  std::vector<VisualPart> out;
  if (!list.is_array()) return out;
  for (const auto& e : list) {
    if (!e.is_object()) continue;
    auto str = [&e](const char* a, const char* b) {
      std::string v;
      if (e.contains(a) && e[a].is_string()) v = e[a].get<std::string>();
      if (v.empty() && e.contains(b) && e[b].is_string()) v = e[b].get<std::string>();
      // trim
      const auto first = v.find_first_not_of(" \t\r\n");
      if (first == std::string::npos) return std::string();
      const auto last = v.find_last_not_of(" \t\r\n");
      return v.substr(first, last - first + 1);
    };
    VisualPart p;
    p.slot = str("slot", "equipment_slot");
    p.path = str("path", "skeletal_mesh_path");
    if (p.slot.empty() || p.path.empty() || visualSlotToWire(p.slot) == 0) continue;
    if (e.contains("hide_hair")) {
      const auto& h = e["hide_hair"];
      p.hideHair = (h.is_boolean() && h.get<bool>()) || (h.is_number_integer() && h.get<int64_t>() == 1) ||
                   (h.is_string() && (h.get<std::string>() == "1" || h.get<std::string>() == "true"));
    }
    if (e.contains("hide_body_slots")) p.hideBodySlots = sanitizeHideBodySlots(e["hide_body_slots"]);
    p.materialPath = str("material", "material_path");
    if (p.materialPath.rfind("/Game/", 0) != 0 || p.materialPath.size() > kEquipMaterialPathMaxBytes) {
      p.materialPath.clear();
    }
    out.push_back(std::move(p));
  }
  return out;
}

/** Peças de um item para a classe (by_class > default > skeletal_mesh_path legado). */
inline std::vector<VisualPart> resolveItemVisual(const std::string& itemSlot, const std::string& visualJson,
                                                 const std::string& legacyPath, uint32_t classId) {
  if (!visualJson.empty() && visualJson != "null") {
    const auto j = nlohmann::json::parse(visualJson, nullptr, false);
    if (j.is_object()) {
      const std::string key = std::to_string(classId);
      if (classId > 0 && j.contains("by_class") && j["by_class"].is_object() && j["by_class"].contains(key)) {
        auto parts = normalizeVisualEntries(j["by_class"][key]);
        if (!parts.empty()) return parts;
      }
      if (j.contains("default")) {
        auto parts = normalizeVisualEntries(j["default"]);
        if (!parts.empty()) return parts;
      }
    }
  }
  if (!legacyPath.empty() && !itemSlot.empty() && itemSlot != "none") {
    return normalizeVisualEntries(nlohmann::json::array({{{"slot", itemSlot}, {"path", legacyPath}}}));
  }
  return {};
}

/** Item equipado, como sai do SELECT do BotService. */
struct EquippedItemRow {
  uint32_t inventoryId = 0;
  std::string itemSlot;    // item_templates.equipment_slot
  std::string visualJson;  // item_templates.visual_meshes_json
  std::string legacyPath;  // item_templates.skeletal_mesh_path
  uint8_t refine = 0;      // player_inventory.refinement_level
};

/**
 * Visual agregado do 117 (mesma regra do PHP): por slot visual vence o item cujo slot é o
 * próprio slot visual; depois o de maior ordem de slot; depois o menor inventory_id. O item
 * vencedor leva todas as peças dele naquele slot (até 6), na ordem cadastrada. Saída ordenada
 * por slot, mantendo a ordem das peças.
 */
inline std::vector<EquippedVisualWireEntry> buildEquippedVisual(const std::vector<EquippedItemRow>& rows,
                                                                uint32_t classId) {
  struct Candidate {
    int priority = 2;
    int order = 999;
    uint32_t inv = 0;
    uint8_t refine = 0;
    std::vector<VisualPart> parts;
  };
  std::unordered_map<std::string, std::vector<Candidate>> bySlot;
  for (const auto& r : rows) {
    const auto parts = resolveItemVisual(r.itemSlot, r.visualJson, r.legacyPath, classId);
    for (const auto& part : parts) {
      auto& list = bySlot[part.slot];
      auto it = std::find_if(list.begin(), list.end(), [&](const Candidate& c) { return c.inv == r.inventoryId; });
      if (it == list.end()) {
        Candidate c;
        c.priority = part.slot == r.itemSlot ? 1 : 2;
        c.order = slotOrderIndex(r.itemSlot);
        c.inv = r.inventoryId;
        c.refine = r.refine;
        list.push_back(std::move(c));
        it = list.end() - 1;
      }
      it->parts.push_back(part);
    }
  }
  struct Out {
    int slotOrder;
    size_t seq;
    EquippedVisualWireEntry e;
  };
  std::vector<Out> out;
  size_t seq = 0;
  for (auto& [slot, list] : bySlot) {
    std::sort(list.begin(), list.end(), [](const Candidate& a, const Candidate& b) {
      if (a.priority != b.priority) return a.priority < b.priority;
      if (a.order != b.order) return a.order > b.order;
      return a.inv < b.inv;
    });
    const Candidate& win = list.front();
    const size_t n = std::min(win.parts.size(), kMaxVisualPartsPerSlot);
    for (size_t i = 0; i < n; ++i) {
      const VisualPart& p = win.parts[i];
      EquippedVisualWireEntry e;
      e.equipSlot = visualSlotToWire(p.slot);
      e.meshPath = p.path;
      e.flags = p.hideHair ? 1 : 0;
      e.refinementLevel = std::min<uint8_t>(win.refine, 12);
      e.hideBodySlots = p.hideBodySlots;
      e.materialPath = p.materialPath;
      out.push_back({slotOrderIndex(slot), seq++, std::move(e)});
    }
  }
  std::sort(out.begin(), out.end(), [](const Out& a, const Out& b) {
    return a.slotOrder != b.slotOrder ? a.slotOrder < b.slotOrder : a.seq < b.seq;
  });
  std::vector<EquippedVisualWireEntry> result;
  result.reserve(out.size());
  for (auto& o : out) result.push_back(std::move(o.e));
  return result;
}

/** Pontos de atributo divididos pelo peso (STR, DEX, INT, VIT, LUCK). Soma exata = total. */
struct StatSplit {
  uint32_t str = 0, dex = 0, intel = 0, vit = 0, luck = 0;
  uint32_t sum() const { return str + dex + intel + vit + luck; }
};

inline StatSplit splitStatPoints(uint32_t total, uint32_t wStr, uint32_t wDex, uint32_t wInt, uint32_t wVit,
                                 uint32_t wLuck) {
  uint32_t w[5] = {wStr, wDex, wInt, wVit, wLuck};
  uint64_t wsum = 0;
  for (uint32_t v : w) wsum += v;
  if (wsum == 0) {
    for (auto& v : w) v = 1;
    wsum = 5;
  }
  uint32_t got[5] = {0, 0, 0, 0, 0};
  uint32_t used = 0;
  uint64_t rem[5] = {0, 0, 0, 0, 0};
  for (int i = 0; i < 5; ++i) {
    const uint64_t num = static_cast<uint64_t>(total) * w[i];
    got[i] = static_cast<uint32_t>(num / wsum);
    rem[i] = num % wsum;
    used += got[i];
  }
  // Sobras vão para o maior resto (empate: ordem STR, DEX, INT, VIT, LUCK). A soma dos restos é
  // (total - usados) * soma dos pesos, então sempre há resto > 0 enquanto faltar ponto.
  while (used < total) {
    int best = 0;
    for (int i = 1; i < 5; ++i) {
      if (rem[i] > rem[best]) best = i;
    }
    ++got[best];
    rem[best] = 0;
    ++used;
  }
  StatSplit s;
  s.str = got[0];
  s.dex = got[1];
  s.intel = got[2];
  s.vit = got[3];
  s.luck = got[4];
  return s;
}

/** Rank automático: 1 no required_level e +1 a cada rank_level_step níveis, até max_rank. 0 = não aprendeu. */
inline uint8_t autoSkillRank(int32_t botLevel, int32_t requiredLevel, int32_t rankLevelStep, int32_t maxRank) {
  if (botLevel < std::max(1, requiredLevel)) return 0;
  const int32_t step = std::max(1, rankLevelStep);
  const int32_t rank = 1 + (botLevel - std::max(1, requiredLevel)) / step;
  return static_cast<uint8_t>(std::clamp(rank, 1, std::clamp(maxRank, 1, 255)));
}

/** Nível do bot: fixo, ou média dos jogadores humanos + offset (sem humanos = fixo). */
inline int32_t resolveBotLevel(bool mirror, int32_t fixedLevel, int32_t levelOffset,
                               const std::vector<int32_t>& humanLevels, int32_t maxLevel) {
  const int32_t cap = std::clamp(maxLevel, 1, kMaxBotLevel);
  int32_t level = fixedLevel;
  if (mirror && !humanLevels.empty()) {
    int64_t sum = 0;
    for (int32_t l : humanLevels) sum += l;
    const double avg = static_cast<double>(sum) / static_cast<double>(humanLevels.size());
    level = static_cast<int32_t>(std::lround(avg)) + levelOffset;
  }
  return std::clamp(level, 1, cap);
}

/** Bot livre para a escolha. Carimbo maior = jogou há menos tempo. */
struct RotationCandidate {
  uint32_t playerId = 0;
  uint32_t classId = 0;
  uint32_t profileId = 0;
  uint64_t lastUsed = 0;
};
/** Última vez que alguém da classe e do perfil (conjunto) entrou em partida, livre ou não. */
struct RotationHistory {
  std::unordered_map<uint32_t, uint64_t> byClass;
  std::unordered_map<uint32_t, uint64_t> byProfile;
};

/**
 * Escolhe até `count` bots para uma partida. Ordem dos critérios:
 *   1) classe menos repetida neste pedido; 2) classe parada há mais tempo;
 *   3) perfil (conjunto) menos repetido; 4) perfil parado há mais tempo; 5) bot parado há mais tempo.
 * Devolve índices de `free`, na ordem de escolha. Menos que `count` = faltou bot.
 */
inline std::vector<size_t> pickByRotation(const std::vector<RotationCandidate>& free, const RotationHistory& history,
                                          size_t count) {
  auto get = [](const auto& map, uint32_t key) {
    auto it = map.find(key);
    return it == map.end() ? uint64_t{0} : static_cast<uint64_t>(it->second);
  };
  std::unordered_map<uint32_t, uint64_t> classPicks;
  std::unordered_map<uint32_t, uint64_t> profilePicks;
  std::vector<bool> taken(free.size(), false);
  std::vector<size_t> out;
  while (out.size() < count && out.size() < free.size()) {
    size_t best = free.size();
    std::array<uint64_t, 5> bestKey{};
    for (size_t i = 0; i < free.size(); ++i) {
      if (taken[i]) continue;
      const auto& c = free[i];
      const std::array<uint64_t, 5> key{get(classPicks, c.classId), get(history.byClass, c.classId),
                                        get(profilePicks, c.profileId), get(history.byProfile, c.profileId),
                                        c.lastUsed};
      if (best == free.size() || key < bestKey) {
        best = i;
        bestKey = key;
      }
    }
    taken[best] = true;
    ++classPicks[free[best].classId];
    ++profilePicks[free[best].profileId];
    out.push_back(best);
  }
  return out;
}

/**
 * refinement_bonus_stats do item do kit, pela conta do refine_item.php: round(valor x mult - valor),
 * só os positivos. `mult` é o da linha N-1 de refinement_config (o nível em que o item estava ao refinar).
 */
inline std::string refineBonusJson(const std::string& statsJson, double mult) {
  nlohmann::json out = nlohmann::json::object();
  const auto stats = nlohmann::json::parse(statsJson, nullptr, false);
  if (stats.is_object() && mult > 1.0) {
    for (auto it = stats.begin(); it != stats.end(); ++it) {
      if (!it.value().is_number()) continue;
      const double value = it.value().get<double>();
      const long long bonus = std::llround(value * mult - value);
      if (bonus > 0) out[it.key()] = bonus;
    }
  }
  return out.dump();
}

}  // namespace BotRules
}  // namespace Zone
}  // namespace Umbra
