#pragma once

// ItemSetRules.hpp — regras puras dos conjuntos de equipamento (sem DB, rede ou relógio).
// Guia: docs_main/GUIA_CONJUNTOS_EQUIPAMENTO_UE561.md

#include "SkillTypes.hpp"

#include <algorithm>
#include <cctype>
#include <cstdint>
#include <string>
#include <unordered_set>
#include <utility>
#include <vector>

namespace Umbra {
namespace Zone {

/** item_set_bonuses.trigger_type. None = bônus só de atributo. */
enum class SetTrigger : uint8_t { None = 0, OnHit, OnCrit, OnHitTaken, OnLowHealth, OnCcTaken };

/** item_set_bonuses.effect_target. */
enum class SetEffectTarget : uint8_t { Self = 0, Target, Area, Party };

/** item_set_bonuses.only_vs: contra quem o efeito dispara e quem a área acerta. */
enum class SetOnlyVs : uint8_t { Any = 0, Player, Npc };

/** item_set_bonuses.effect_type. Restore = vida e mana ao mesmo tempo. */
enum class SetEffectKind : uint8_t {
  None = 0,
  Damage,
  Dot,
  Stun,
  Silence,
  Root,
  Slow,
  Heal,
  Restore,
  Shield,
  BuffStat,
  DebuffStat,
  Cleanse,
  Knockback
};

struct SetBonus {
  uint32_t bonusId = 0;
  uint32_t setId = 0;
  std::string setName;
  std::string iconPath;
  uint8_t piecesRequired = 1;

  // Atributos passivos: flat entra nos totais; percent incide no valor final do atributo.
  std::vector<std::pair<std::string, int32_t>> statsFlat;
  std::vector<std::pair<std::string, int32_t>> statsPercent;

  // Efeito ativado.
  SetTrigger trigger = SetTrigger::None;
  int32_t chancePercent = 0;
  uint32_t cooldownMs = 0;
  int32_t healthThresholdPercent = 35;  // só OnLowHealth
  SetEffectKind effect = SetEffectKind::None;
  SetEffectTarget target = SetEffectTarget::Target;
  SetOnlyVs onlyVs = SetOnlyVs::Any;
  std::string effectStat;  // BuffStat/DebuffStat
  int32_t valueFlat = 0;
  int32_t valuePercent = 0;
  uint16_t radius = 0;
  uint32_t durationMs = 0;
  uint32_t tickIntervalMs = 1000;
  Combat::Element element = Combat::Element::PHYSICAL;

  // Visual (opcode 161).
  std::string vfxPath;
  uint16_t vfxScalePercent = 100;

  bool hasProc() const { return trigger != SetTrigger::None && effect != SetEffectKind::None; }
};

struct ItemSet {
  uint32_t setId = 0;
  std::string key;
  std::string name;
  std::unordered_set<uint32_t> itemIds;
  std::vector<SetBonus> bonuses;
};

namespace ItemSetRules {

/** skill_id sintético dos efeitos de conjunto: nunca existe em `skills` (não persistir com FK). */
constexpr uint32_t kProcSkillIdBase = 900000000u;
constexpr uint32_t kProcSkillIdEnd = 910000000u;

inline bool isProcSkillId(uint32_t skillId) {
  return skillId >= kProcSkillIdBase && skillId < kProcSkillIdEnd;
}

inline std::string upper(std::string s) {
  for (char& c : s) c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
  return s;
}

inline SetTrigger parseTrigger(const std::string& raw) {
  const std::string s = upper(raw);
  if (s == "ON_HIT") return SetTrigger::OnHit;
  if (s == "ON_CRIT") return SetTrigger::OnCrit;
  if (s == "ON_HIT_TAKEN") return SetTrigger::OnHitTaken;
  if (s == "ON_LOW_HEALTH") return SetTrigger::OnLowHealth;
  if (s == "ON_CC_TAKEN") return SetTrigger::OnCcTaken;
  return SetTrigger::None;
}

inline SetEffectTarget parseTarget(const std::string& raw) {
  const std::string s = upper(raw);
  if (s == "SELF") return SetEffectTarget::Self;
  if (s == "AREA") return SetEffectTarget::Area;
  if (s == "PARTY") return SetEffectTarget::Party;
  return SetEffectTarget::Target;
}

inline SetOnlyVs parseOnlyVs(const std::string& raw) {
  const std::string s = upper(raw);
  if (s == "PLAYER") return SetOnlyVs::Player;
  if (s == "NPC") return SetOnlyVs::Npc;
  return SetOnlyVs::Any;
}

inline SetEffectKind parseEffect(const std::string& raw) {
  const std::string s = upper(raw);
  if (s == "DAMAGE") return SetEffectKind::Damage;
  if (s == "DOT") return SetEffectKind::Dot;
  if (s == "STUN") return SetEffectKind::Stun;
  if (s == "SILENCE") return SetEffectKind::Silence;
  if (s == "ROOT") return SetEffectKind::Root;
  if (s == "SLOW") return SetEffectKind::Slow;
  if (s == "HEAL") return SetEffectKind::Heal;
  if (s == "RESTORE") return SetEffectKind::Restore;
  if (s == "SHIELD") return SetEffectKind::Shield;
  if (s == "BUFF_STAT") return SetEffectKind::BuffStat;
  if (s == "DEBUFF_STAT") return SetEffectKind::DebuffStat;
  if (s == "CLEANSE") return SetEffectKind::Cleanse;
  if (s == "KNOCKBACK") return SetEffectKind::Knockback;
  return SetEffectKind::None;
}

/** Peças DIFERENTES do conjunto equipadas (dois anéis iguais contam uma vez). */
inline int countPieces(const ItemSet& set, const std::vector<uint32_t>& equippedItemIds) {
  std::unordered_set<uint32_t> seen;
  for (const uint32_t id : equippedItemIds) {
    if (id != 0 && set.itemIds.count(id) > 0) seen.insert(id);
  }
  return static_cast<int>(seen.size());
}

/** Bônus ativos de todos os conjuntos (2, 4, 6... são cumulativos). */
inline std::vector<SetBonus> activeBonuses(const std::vector<ItemSet>& sets,
                                           const std::vector<uint32_t>& equippedItemIds) {
  std::vector<SetBonus> out;
  for (const auto& set : sets) {
    const int pieces = countPieces(set, equippedItemIds);
    if (pieces <= 0) continue;
    for (const auto& bonus : set.bonuses) {
      if (pieces >= std::max<int>(1, bonus.piecesRequired)) out.push_back(bonus);
    }
  }
  return out;
}

inline bool matchesOnlyVs(SetOnlyVs onlyVs, bool otherIsNpc) {
  if (onlyVs == SetOnlyVs::Any) return true;
  return otherIsNpc == (onlyVs == SetOnlyVs::Npc);
}

/** roll em [0,100). Cooldown é decidido antes (ver ItemSetService::tryConsumeCooldown). */
inline bool rollPasses(const SetBonus& bonus, int32_t roll) {
  return roll < std::clamp(bonus.chancePercent, 0, 100);
}

/**
 * SkillData sintética do efeito, para rodar pelo mesmo caminho das skills (resistência a CC,
 * imunidade de chefe, retorno decrescente, escudo, cura...). A chance do conjunto já foi rolada.
 */
inline Combat::SkillData buildProcSkill(const SetBonus& bonus, bool magicAttacker) {
  Combat::SkillData skill;
  skill.skillId = kProcSkillIdBase + bonus.bonusId;
  skill.skillName = bonus.setName;
  skill.iconPath = bonus.iconPath;
  skill.damageType = magicAttacker ? Combat::DamageType::MAGIC : Combat::DamageType::PHYSICAL;
  skill.scalingStat = magicAttacker ? Combat::ScalingStat::MAG_ATK : Combat::ScalingStat::PHYS_ATK;
  skill.element = bonus.element;
  skill.powerCoef = 0;  // cura/buff não somam ATK; DAMAGE usa valuePercent do efeito
  skill.canCrit = false;
  skill.areaRadius = bonus.radius;
  skill.durationMs = bonus.durationMs;
  skill.includeCaster = false;
  switch (bonus.target) {
    case SetEffectTarget::Self: skill.target = Combat::TargetType::SELF; break;
    case SetEffectTarget::Target: skill.target = Combat::TargetType::ENEMY; break;
    case SetEffectTarget::Area: skill.target = Combat::TargetType::AREA; break;
    case SetEffectTarget::Party: skill.target = Combat::TargetType::PARTY; break;
  }

  Combat::SkillEffect eff;
  eff.effectOrder = 1;
  eff.targetStat = bonus.effectStat;
  eff.valueFlat = bonus.valueFlat;
  eff.valuePercent = static_cast<int16_t>(std::clamp(bonus.valuePercent, -32768, 32767));
  eff.durationMs = bonus.durationMs;
  eff.tickIntervalMs = bonus.tickIntervalMs > 0 ? bonus.tickIntervalMs : 1000;
  eff.chancePercent = 100;
  eff.conditions = nlohmann::json::object();

  using ET = Combat::EffectType;
  auto healEffect = [&eff]() {
    Combat::SkillEffect h = eff;
    h.effectType = ET::HEAL;
    h.targetStat.clear();
    h.conditions["_runtime_dispatched_heal"] = true;
    return h;
  };
  switch (bonus.effect) {
    case SetEffectKind::None: return skill;
    case SetEffectKind::Heal: skill.effects = {healEffect()}; return skill;
    case SetEffectKind::Restore: {
      Combat::SkillEffect mana = eff;
      mana.effectType = ET::RESOURCE_RESTORE;
      mana.targetStat = "mana";
      mana.effectOrder = 2;
      skill.effects = {healEffect(), mana};
      return skill;
    }
    case SetEffectKind::Damage: eff.effectType = ET::DAMAGE; break;
    case SetEffectKind::Dot: eff.effectType = ET::DOT; break;
    case SetEffectKind::Stun: eff.effectType = ET::STUN; break;
    case SetEffectKind::Silence: eff.effectType = ET::SILENCE; break;
    case SetEffectKind::Root: eff.effectType = ET::ROOT; break;
    case SetEffectKind::Slow: eff.effectType = ET::SLOW; break;
    case SetEffectKind::Shield: eff.effectType = ET::SHIELD; break;
    case SetEffectKind::BuffStat: eff.effectType = ET::BUFF_STAT; break;
    case SetEffectKind::DebuffStat: eff.effectType = ET::DEBUFF_STAT; break;
    case SetEffectKind::Cleanse: eff.effectType = ET::CLEANSE; break;
    case SetEffectKind::Knockback: eff.effectType = ET::KNOCKBACK; break;
  }
  skill.effects = {eff};
  return skill;
}

}  // namespace ItemSetRules
}  // namespace Zone
}  // namespace Umbra
