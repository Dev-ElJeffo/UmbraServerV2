// Conjuntos de equipamento: contagem de peças, gatilhos, skill sintética, opcode 161 e os
// modificadores de dano contra jogador/monstro.
#include <gtest/gtest.h>

#include "services/CombatCalculator.hpp"
#include "services/StatKeyMapping.hpp"
#include "zone/CombatEffectRuntime.hpp"
#include "zone/ItemSetRules.hpp"
#include "zone/MovementProtocol.hpp"

using namespace Umbra;
using namespace Umbra::Zone;

namespace {

ItemSet makeSet() {
  ItemSet set;
  set.setId = 1;
  set.name = "Fúria";
  set.itemIds = {10, 11, 12, 13, 14, 15};
  for (const int pieces : {2, 4, 6}) {
    SetBonus b;
    b.bonusId = static_cast<uint32_t>(pieces);
    b.piecesRequired = static_cast<uint8_t>(pieces);
    set.bonuses.push_back(b);
  }
  return set;
}

}  // namespace

TEST(ItemSetRules, BonusesAccumulateByPieces) {
  const std::vector<ItemSet> sets{makeSet()};
  EXPECT_EQ(ItemSetRules::activeBonuses(sets, {10}).size(), 0u);
  EXPECT_EQ(ItemSetRules::activeBonuses(sets, {10, 11, 99}).size(), 1u);
  EXPECT_EQ(ItemSetRules::activeBonuses(sets, {10, 11, 12, 13}).size(), 2u);
  EXPECT_EQ(ItemSetRules::activeBonuses(sets, {10, 11, 12, 13, 14, 15}).size(), 3u);
}

TEST(ItemSetRules, SameItemTwiceCountsOnce) {
  EXPECT_EQ(ItemSetRules::countPieces(makeSet(), {10, 10, 0}), 1);
}

TEST(ItemSetRules, ItemCanBelongToTwoSets) {
  ItemSet weapon;
  weapon.setId = 2;
  weapon.itemIds = {15};
  SetBonus own;
  own.piecesRequired = 1;
  weapon.bonuses.push_back(own);
  const std::vector<ItemSet> sets{makeSet(), weapon};
  EXPECT_EQ(ItemSetRules::activeBonuses(sets, {10, 15}).size(), 2u);
}

TEST(ItemSetRules, OnlyVsAndChance) {
  EXPECT_TRUE(ItemSetRules::matchesOnlyVs(SetOnlyVs::Any, true));
  EXPECT_TRUE(ItemSetRules::matchesOnlyVs(SetOnlyVs::Npc, true));
  EXPECT_FALSE(ItemSetRules::matchesOnlyVs(SetOnlyVs::Npc, false));
  EXPECT_FALSE(ItemSetRules::matchesOnlyVs(SetOnlyVs::Player, true));
  SetBonus b;
  b.chancePercent = 12;
  EXPECT_TRUE(ItemSetRules::rollPasses(b, 11));
  EXPECT_FALSE(ItemSetRules::rollPasses(b, 12));
  b.chancePercent = 0;
  EXPECT_FALSE(ItemSetRules::rollPasses(b, 0));
}

TEST(ItemSetRules, ParsersMatchDatabaseEnums) {
  EXPECT_EQ(ItemSetRules::parseTrigger("ON_HIT"), SetTrigger::OnHit);
  EXPECT_EQ(ItemSetRules::parseTrigger("ON_LOW_HEALTH"), SetTrigger::OnLowHealth);
  EXPECT_EQ(ItemSetRules::parseTrigger("NONE"), SetTrigger::None);
  EXPECT_EQ(ItemSetRules::parseTarget("AREA"), SetEffectTarget::Area);
  EXPECT_EQ(ItemSetRules::parseOnlyVs("NPC"), SetOnlyVs::Npc);
  EXPECT_EQ(ItemSetRules::parseEffect("RESTORE"), SetEffectKind::Restore);
  EXPECT_EQ(ItemSetRules::parseEffect("xyz"), SetEffectKind::None);
}

TEST(ItemSetRules, ProcSkillUsesReservedIdAndNeverCrits) {
  SetBonus b;
  b.bonusId = 7;
  b.setName = "Fúria";
  b.effect = SetEffectKind::Damage;
  b.target = SetEffectTarget::Area;
  b.valuePercent = 120;
  b.radius = 350;
  const Combat::SkillData s = ItemSetRules::buildProcSkill(b, true);
  EXPECT_TRUE(ItemSetRules::isProcSkillId(s.skillId));
  EXPECT_FALSE(ItemSetRules::isProcSkillId(1234));
  EXPECT_FALSE(s.canCrit);
  EXPECT_EQ(s.damageType, Combat::DamageType::MAGIC);
  EXPECT_EQ(s.target, Combat::TargetType::AREA);
  ASSERT_EQ(s.effects.size(), 1u);
  EXPECT_EQ(s.effects[0].valuePercent, 120);
}

TEST(ItemSetRules, RestoreBecomesHealAndMana) {
  SetBonus b;
  b.effect = SetEffectKind::Restore;
  b.target = SetEffectTarget::Self;
  b.valuePercent = 4;
  const Combat::SkillData s = ItemSetRules::buildProcSkill(b, false);
  ASSERT_EQ(s.effects.size(), 2u);
  EXPECT_EQ(s.effects[0].effectType, Combat::EffectType::HEAL);
  EXPECT_TRUE(s.effects[0].conditions.value("_runtime_dispatched_heal", false));
  EXPECT_EQ(s.effects[1].effectType, Combat::EffectType::RESOURCE_RESTORE);
  EXPECT_EQ(s.effects[1].targetStat, "mana");
}

TEST(SetEffectOpcode, RoundTrip161) {
  SetEffectTriggeredPayload in;
  in.ownerId = 91;
  in.placement = static_cast<uint8_t>(SetEffectPlacement::Ground);
  in.targetType = 2;
  in.targetId = 4000;
  in.x = 1.5f;
  in.y = -2.f;
  in.z = 3.f;
  in.radius = 350;
  in.durationMs = 4000;
  in.scalePercent = 150;
  in.bonusId = 12;
  in.setName = "Fúria do Bárbaro";
  in.vfxPath = "/Game/A.A";
  const auto data = encodeSetEffectTriggered(in);
  EXPECT_EQ(data[0], 161);
  SetEffectTriggeredPayload out;
  ASSERT_TRUE(decodeSetEffectTriggered(data, out));
  EXPECT_EQ(out.ownerId, in.ownerId);
  EXPECT_EQ(out.placement, in.placement);
  EXPECT_EQ(out.targetId, in.targetId);
  EXPECT_FLOAT_EQ(out.y, in.y);
  EXPECT_EQ(out.radius, 350);
  EXPECT_EQ(out.scalePercent, 150);
  EXPECT_EQ(out.setName, in.setName);
  EXPECT_EQ(out.vfxPath, in.vfxPath);
  const std::vector<uint8_t> cut(data.begin(), data.begin() + 20);
  EXPECT_FALSE(decodeSetEffectTriggered(cut, out));
}

TEST(VersusModifiers, PvpAndPveDamage) {
  Combat::CharacterState attacker, defender;
  attacker.buffedStats.pvpDamagePercent = 10;
  attacker.buffedStats.pveDamagePercent = 50;
  defender.buffedStats.pvpDefensePercent = 20;
  EXPECT_EQ(Combat::applyVersusModifiers(1000, attacker, defender, true), 880);
  EXPECT_EQ(Combat::applyVersusModifiers(1000, attacker, defender, false), 1500);
}

TEST(VersusModifiers, NewStatKeysArePointPercent) {
  Combat::CharacterStats s;
  for (const char* key : {"pvp_damage", "pvp_defense", "pve_damage", "damage_reduction_percent"}) {
    EXPECT_TRUE(Combat::StatKeyMapping::isPointPercentKey(key));
    Combat::StatKeyMapping::applyPercentToCharacterStats(key, 8, s);
  }
  EXPECT_EQ(s.pvpDamagePercent, 8);
  EXPECT_EQ(s.pvpDefensePercent, 8);
  EXPECT_EQ(s.pveDamagePercent, 8);
  EXPECT_EQ(s.damageReductionPercent, 8);
}

TEST(VersusModifiers, SurvivesBuffRecompose) {
  Combat::CharacterState state;
  state.baseStats.pvpDefensePercent = 12;
  state.baseStats.healingBonus = 15;
  CombatEffectRuntime::recompose(state, {});
  EXPECT_EQ(state.buffedStats.pvpDefensePercent, 12);
  EXPECT_EQ(state.buffedStats.healingBonus, 15);
}
