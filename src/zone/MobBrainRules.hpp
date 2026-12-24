#pragma once
// MobBrainRules.hpp — regras puras do cérebro dos mobs (E5 da dungeon), sem rede e sem banco.
// Guia: docs_main/GUIA_IA_MOBS_UE561.md. Testado em tests/test_mob_brain.cpp.
//
// Só vale para templates com npc_templates.ai_brain = 1; os outros seguem a IA antiga do NpcAiSystem.
//  - tabela de ameaça: dano = ameaça, cura em quem luta = 0,5x para o curador (dividida entre os mobs);
//  - troca de alvo: o desafiante precisa de 110% da ameaça do alvo (no corpo a corpo do mob) ou 130% (longe);
//  - skill por situação: área vale mais com 2+ jogadores dentro e menos com 1 (e não sai com 0);
//  - círculo no chão mira onde o alvo vai estar no fim do cast (com teto, para ainda dar para esquivar);
//  - skill com relógio próprio (intervalo do perfil), separado do golpe básico;
//  - recuo do ranged em rajadas, com intervalo e limite pelo leash;
//  - vida dos NPCs da cópia pelo tamanho do grupo (curva do molde).
// Todos os números vêm do perfil (npc_ai_profiles, editado no Manager); os padrões ficam aqui.

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <sstream>
#include <string>
#include <vector>

#include "zone/BotBrainRules.hpp"

namespace Umbra {
namespace Zone {
namespace MobBrain {

/** Perfil de IA (npc_ai_profiles). Os padrões valem para template sem perfil. */
struct MobAiProfile {
  uint32_t profileId = 0;
  uint32_t skillGcdMs = 3000;
  float threatMeleePct = 110.f;
  float threatRangedPct = 130.f;
  float healThreatPct = 50.f;
  bool aggroLos = true;
  float aggroMaxDz = 400.f;
  float packLinkRadius = 3000.f;
  /** 0 = nunca recua; 1 = recua em rajadas. */
  uint8_t kiteMode = 1;
  uint32_t kiteBurstMs = 1500;
  uint32_t kiteCooldownMs = 4000;
  float kiteMaxLeashPct = 50.f;
  float areaMult1 = 30.f;
  float areaMult2 = 200.f;
  float areaMult3 = 250.f;
  bool leadGroundAim = true;
  float leadCapPct = 75.f;
  // A5 (golpe legível, add_npc_strike_readability.sql): ritmo do golpe e teste no impacto.
  uint32_t strikeWindupMs = 450;
  float strikeArcDeg = 120.f;
  float strikeReachSlack = 40.f;
  int32_t unblockablePct = 0;
  int32_t skillEndRangePct = 120;
  int32_t skillMeleeRange = 400;
  float skillMeleeArcDeg = 120.f;
  bool instantSkillWindup = true;
  // A6 (add_action_position_bonus.sql): costas protegidas = golpe pelas costas/flanco sem bônus.
  bool backProtected = false;
  // A7 (add_action_poise.sql): equilíbrio do mob (0 = nunca cambaleia) e quanto o golpe básico dele tira.
  // Quebrar o equilíbrio só cambaleia; derrubada só por skill com o efeito KNOCKDOWN.
  int32_t poiseMax = 60;
  int32_t basicPoiseDamage = 15;
};

/** Perfil de quem não escolheu um: chefe (papel 2/3) usa skill a cada 2 s e não recua. */
inline MobAiProfile defaultProfileForRole(uint8_t dungeonRole) {
  MobAiProfile p;
  if (dungeonRole == 2 || dungeonRole == 3) {
    p.skillGcdMs = 2000;
    p.kiteMode = 0;
  }
  return p;
}

/** Garante faixas sãs (o Manager valida, mas o banco pode vir com qualquer coisa). */
inline MobAiProfile clampProfile(MobAiProfile p) {
  p.skillGcdMs = std::clamp<uint32_t>(p.skillGcdMs, 300, 60000);
  p.threatMeleePct = std::clamp(p.threatMeleePct, 100.f, 500.f);
  p.threatRangedPct = std::clamp(p.threatRangedPct, 100.f, 500.f);
  p.healThreatPct = std::clamp(p.healThreatPct, 0.f, 500.f);
  p.aggroMaxDz = std::clamp(p.aggroMaxDz, 50.f, 5000.f);
  p.packLinkRadius = std::clamp(p.packLinkRadius, 0.f, 20000.f);
  p.kiteMode = p.kiteMode > 1 ? 1 : p.kiteMode;
  p.kiteBurstMs = std::clamp<uint32_t>(p.kiteBurstMs, 100, 20000);
  p.kiteCooldownMs = std::clamp<uint32_t>(p.kiteCooldownMs, 0, 60000);
  p.kiteMaxLeashPct = std::clamp(p.kiteMaxLeashPct, 5.f, 100.f);
  p.areaMult1 = std::clamp(p.areaMult1, 0.f, 1000.f);
  p.areaMult2 = std::clamp(p.areaMult2, 0.f, 1000.f);
  p.areaMult3 = std::clamp(p.areaMult3, 0.f, 1000.f);
  p.leadCapPct = std::clamp(p.leadCapPct, 0.f, 200.f);
  p.strikeWindupMs = std::clamp<uint32_t>(p.strikeWindupMs, 0, 3000);
  p.strikeArcDeg = std::clamp(p.strikeArcDeg, 10.f, 360.f);
  p.strikeReachSlack = std::clamp(p.strikeReachSlack, 0.f, 300.f);
  p.unblockablePct = std::clamp(p.unblockablePct, 0, 100);
  p.skillEndRangePct = std::clamp(p.skillEndRangePct, 100, 300);
  p.skillMeleeRange = std::clamp(p.skillMeleeRange, 0, 2000);
  p.skillMeleeArcDeg = std::clamp(p.skillMeleeArcDeg, 10.f, 360.f);
  return p;
}

/** Uma linha da tabela de ameaça do mob. */
struct ThreatEntry {
  uint32_t playerId = 0;
  float threat = 0.f;
};

/** Soma ameaça (cria a linha se não existe). Valores <= 0 só garantem a linha. */
inline void addThreat(std::vector<ThreatEntry>& table, uint32_t playerId, float amount) {
  if (playerId == 0) return;
  const float add = std::max(0.f, amount);
  for (auto& e : table) {
    if (e.playerId == playerId) {
      e.threat += add;
      return;
    }
  }
  table.push_back({playerId, add});
}

inline float threatOf(const std::vector<ThreatEntry>& table, uint32_t playerId) {
  for (const auto& e : table) {
    if (e.playerId == playerId) return e.threat;
  }
  return 0.f;
}

inline bool hasEntry(const std::vector<ThreatEntry>& table, uint32_t playerId) {
  for (const auto& e : table) {
    if (e.playerId == playerId) return true;
  }
  return false;
}

inline float maxThreat(const std::vector<ThreatEntry>& table) {
  float m = 0.f;
  for (const auto& e : table) m = std::max(m, e.threat);
  return m;
}

/** Provocar (TAUNT): o provocador fica com 110% do topo + 1 e vira o alvo na hora. */
inline void applyTaunt(std::vector<ThreatEntry>& table, uint32_t playerId) {
  if (playerId == 0) return;
  const float top = maxThreat(table);
  addThreat(table, playerId, 0.f);
  for (auto& e : table) {
    if (e.playerId == playerId) e.threat = std::max(e.threat, top * 1.1f + 1.f);
  }
}

/** Tira da tabela quem não vale mais (morto, saiu da camada, longe demais). */
template <typename Keep>
inline void pruneThreat(std::vector<ThreatEntry>& table, Keep keep) {
  table.erase(std::remove_if(table.begin(), table.end(), [&](const ThreatEntry& e) { return !keep(e.playerId); }),
              table.end());
}

/** Candidato à troca de alvo (só jogadores válidos: vivos, na camada, visíveis). */
struct ThreatCandidate {
  uint32_t playerId = 0;
  float threat = 0.f;
  bool inMelee = false;  // dentro do alcance de golpe do mob
};

/**
 * Alvo pela ameaça. O atual só perde o posto se o desafiante passar de 110% (no corpo a corpo do mob) ou
 * 130% (longe). Sem atual válido: o de maior ameaça. 0 = sem candidato.
 */
inline uint32_t pickThreatTarget(const std::vector<ThreatCandidate>& cands, uint32_t currentId,
                                 float meleePct = 110.f, float rangedPct = 130.f) {
  if (cands.empty()) return 0;
  const ThreatCandidate* current = nullptr;
  const ThreatCandidate* best = nullptr;
  for (const auto& c : cands) {
    if (c.playerId == currentId) current = &c;
    if (!best || c.threat > best->threat) best = &c;
  }
  if (!current) return best->playerId;
  uint32_t winner = current->playerId;
  float winnerNeed = 0.f;
  for (const auto& c : cands) {
    if (c.playerId == current->playerId) continue;
    const float need = current->threat * (c.inMelee ? meleePct : rangedPct) / 100.f;
    if (c.threat > need && c.threat - need > winnerNeed) {
      winner = c.playerId;
      winnerNeed = c.threat - need;
    }
  }
  return winner;
}

/** Fatia da ameaça de cura que cada mob recebe: pct% da cura efetiva (padrão 50), dividida pelos mobs na luta. */
inline float healThreatShare(int32_t healed, size_t engagedMobs, float pct = 50.f) {
  if (healed <= 0 || engagedMobs == 0) return 0.f;
  return static_cast<float>(healed) * std::max(0.f, pct) / 100.f / static_cast<float>(engagedMobs);
}

/**
 * A skill acerta em área? aim 1/2/5, a linha (3) e a investida (4), que contam como área estreita, e o salto
 * (7), que acerta um círculo no pouso. Skill de NPC com aim 0 só acerta o alvo, e o projétil (6) para no
 * primeiro que acerta, então não entram.
 */
inline bool isAreaSkill(uint8_t aimMode) {
  return aimMode == 1 || aimMode == 2 || aimMode == 3 || aimMode == 4 || aimMode == 5 || aimMode == 7;
}

/** E6a: avanço máximo da mira do projétil do mob (cm) com lead_cap_pct = 100. */
constexpr float kProjectileLeadRefUu = 300.f;

/**
 * E6a: ponto para onde o mob atira o projétil: onde o alvo vai estar quando o projétil chegar (cast +
 * viagem), com o avanço limitado a capPct% de kProjectileLeadRefUu. Quem muda de direção ainda escapa.
 */
inline void projectileAim(float mx, float my, float tx, float ty, float vx, float vy, float castSec, float speed,
                          float& outX, float& outY, float capPct = 75.f) {
  float px = tx, py = ty;
  BotBrain::leadPoint(mx, my, tx, ty, vx, vy, speed, castSec, px, py);
  const float maxLead = kProjectileLeadRefUu * std::max(0.f, capPct) / 100.f;
  float dx = px - tx, dy = py - ty;
  const float lead = std::sqrt(dx * dx + dy * dy);
  if (lead > maxLead && lead > 0.001f) {
    dx *= maxLead / lead;
    dy *= maxLead / lead;
  }
  outX = tx + dx;
  outY = ty + dy;
}

/**
 * Multiplicador do peso da skill pela situação: área com 2+ jogadores dentro x2 (x2,5 com 3+); área que
 * só pega o alvo x0,3 (o mob prefere guardar para quando o grupo se juntar). Skill de alvo único: x1.
 */
inline float situationalMult(bool area, uint32_t playersInShape, float mult1 = 30.f, float mult2 = 200.f,
                             float mult3 = 250.f) {
  if (!area) return 1.f;
  if (playersInShape >= 3) return mult3 / 100.f;
  if (playersInShape == 2) return mult2 / 100.f;
  return mult1 / 100.f;
}

/** Peso final (inteiro, >= 0) para o sorteio. Os multiplicadores (%) vêm do perfil. */
inline int32_t situationalWeight(int32_t baseWeight, bool area, uint32_t playersInShape, float mult1 = 30.f,
                                 float mult2 = 200.f, float mult3 = 250.f) {
  if (baseWeight <= 0) return 0;
  const float w = static_cast<float>(baseWeight) * situationalMult(area, playersInShape, mult1, mult2, mult3);
  return std::max<int32_t>(1, static_cast<int32_t>(std::lround(w)));
}

/**
 * Centro do círculo no chão: onde o alvo estará no fim do cast. O deslocamento é limitado a `maxLead`
 * (por padrão 75% do raio): quem muda de direção ainda escapa. Fica dentro de rangeMax do mob.
 */
inline void groundCircleAim(float mx, float my, float tx, float ty, float vx, float vy, float castSec, float radius,
                            float rangeMax, float& outX, float& outY, float capPct = 75.f) {
  float px = tx, py = ty;
  BotBrain::leadPoint(mx, my, tx, ty, vx, vy, 0.f, castSec, px, py);
  const float maxLead = std::max(0.f, radius) * std::max(0.f, capPct) / 100.f;
  float dx = px - tx, dy = py - ty;
  const float lead = std::sqrt(dx * dx + dy * dy);
  if (lead > maxLead && lead > 0.001f) {
    dx *= maxLead / lead;
    dy *= maxLead / lead;
  }
  px = tx + dx;
  py = ty + dy;
  const float rx = px - mx, ry = py - my;
  const float r = std::sqrt(rx * rx + ry * ry);
  const float lim = std::max(50.f, rangeMax);
  if (r > lim && r > 0.001f) {
    px = mx + rx * (lim / r);
    py = my + ry * (lim / r);
  }
  outX = px;
  outY = py;
}

/**
 * Rajada de recuo. wantKite = o mob quer recuar agora (alvo perto demais, há espaço atrás, dentro do limite do
 * leash). Recua no máximo burstMs seguidos; ao fim da rajada (ou quando para de querer), espera cooldownMs.
 * Devolve se recua neste tick. active/startMs/cooldownUntilMs ficam no NPC.
 */
inline bool updateKiteBurst(bool wantKite, int64_t nowMs, uint32_t burstMs, uint32_t cooldownMs, bool& active,
                            int64_t& startMs, int64_t& cooldownUntilMs) {
  if (active) {
    if (!wantKite || nowMs - startMs >= static_cast<int64_t>(burstMs)) {
      active = false;
      cooldownUntilMs = nowMs + static_cast<int64_t>(cooldownMs);
      return false;
    }
    return true;
  }
  if (!wantKite || nowMs < cooldownUntilMs) return false;
  active = true;
  startMs = nowMs;
  return true;
}

/** Pode recuar estando a `fromHome` cm do spawn? Só até kiteMaxLeashPct% do leash. */
inline bool kiteWithinLeash(float fromHome, float leash, float maxLeashPct) {
  return fromHome < std::max(0.f, leash) * std::clamp(maxLeashPct, 0.f, 100.f) / 100.f;
}

/** Curva de vida por grupo ("1.0,1.7,2.3"): vazia ou inválida = sem escala. Valores entre 0,1 e 20. */
inline std::vector<float> parseScaleCurve(const std::string& text) {
  std::vector<float> out;
  std::stringstream ss(text);
  std::string item;
  while (std::getline(ss, item, ',')) {
    const auto b = item.find_first_not_of(" \t");
    if (b == std::string::npos) continue;
    try {
      const float v = std::stof(item.substr(b));
      out.push_back(std::clamp(v, 0.1f, 20.f));
    } catch (...) {
      return {};
    }
    if (out.size() >= 20) break;
  }
  return out;
}

/** Multiplicador para `players` jogadores. Acima do fim da curva, vale o último valor. */
inline float partyScaleAt(const std::vector<float>& curve, size_t players) {
  if (curve.empty() || players == 0) return 1.f;
  return curve[std::min(players, curve.size()) - 1];
}

/** Diferença de altura que ainda conta como "mesmo andar" para o aggro de proximidade (cm). */
inline bool sameFloor(float z1, float z2, float maxDz) { return std::fabs(z1 - z2) <= std::max(0.f, maxDz); }

}  // namespace MobBrain
}  // namespace Zone
}  // namespace Umbra
