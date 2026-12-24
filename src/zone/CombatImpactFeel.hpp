#pragma once

// CombatImpactFeel.hpp — sensação de impacto do golpe em resolução (F1, PLANO_FLUIDEZ_COMBATE_UE561).
//
// O tremor de câmera e o hit-stop viajam no fim dos eventos de dano (92 e 103). Como o dano passa
// por muitos caminhos (skill, básico, NPC, reflexo), quem resolve o golpe abre um ImpactFeelScope e
// os pontos que codificam o evento leem currentImpactFeel(). Fora de um escopo (DoT, ambiente,
// reflexo) o valor é zero e o frame sai no tamanho antigo.

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace Umbra {
namespace Zone {

/** bit0 de impactFlags no opcode 92: a origem do golpe é um NPC (o cliente procura o ator NPC). */
inline constexpr uint8_t kImpactFlagSourceNpc = 0x01;

/** Teto do tremor (5,0 = 50 décimos) e do hit-stop (ms) aceitos do Manager. */
inline constexpr float kImpactShakeMax = 5.f;
inline constexpr int kImpactHitStopMaxMs = 200;

struct ImpactFeel {
  /** Força do tremor em décimos (10 = 1,0). 0 = sem tremor. */
  uint8_t shakeTenths = 0;
  /** Congelamento do atacante e do alvo no acerto (ms). */
  uint8_t hitStopMs = 0;
  /** kImpactFlag*. */
  uint8_t flags = 0;
  /** A6: PositionBonus::HitPosition do golpe (0 frente, 1 flanco, 2 costas) — fim do 92/103. */
  uint8_t position = 0;

  bool any() const { return shakeTenths > 0 || hitStopMs > 0; }
};

inline ImpactFeel& currentImpactFeel() {
  thread_local ImpactFeel feel;
  return feel;
}

/** Define a sensação do golpe enquanto o escopo vive; restaura a anterior ao sair (golpes aninhados). */
class ImpactFeelScope {
public:
  explicit ImpactFeelScope(const ImpactFeel& feel) : previous_(currentImpactFeel()) {
    currentImpactFeel() = feel;
  }
  ~ImpactFeelScope() { currentImpactFeel() = previous_; }
  ImpactFeelScope(const ImpactFeelScope&) = delete;
  ImpactFeelScope& operator=(const ImpactFeelScope&) = delete;

private:
  ImpactFeel previous_;
};

/**
 * Valor efetivo de um golpe: configurado < 0 (coluna vazia no Manager) = automático.
 * shake em unidades (0–5), hitStopMs em ms (0–200).
 */
inline ImpactFeel resolveImpactFeel(float configuredShake, int configuredHitStopMs, float autoShake,
                                    int autoHitStopMs, uint8_t flags = 0) {
  const float shake = configuredShake < 0.f ? autoShake : configuredShake;
  const int hitStop = configuredHitStopMs < 0 ? autoHitStopMs : configuredHitStopMs;
  ImpactFeel f;
  f.shakeTenths = static_cast<uint8_t>(std::lround(std::clamp(shake, 0.f, kImpactShakeMax) * 10.f));
  f.hitStopMs = static_cast<uint8_t>(std::clamp(hitStop, 0, kImpactHitStopMaxMs));
  f.flags = flags;
  return f;
}

}  // namespace Zone
}  // namespace Umbra
