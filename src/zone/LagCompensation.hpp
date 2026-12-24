// LagCompensation.hpp — histórico curto de posições para a compensação de latência do combate action
// (docs_main/PLANO_COMBATE_ACTION_UE561.md, A1). O golpe é testado contra o alvo onde o atacante o via:
// a posição de N ms atrás (N = atraso de visão informado pelo cliente, limitado pelo teto do Manager).
//
// Gravado pelo worker do combate (mesma thread que lê); o mutex cobre qualquer outra chamada.
// Testado em tests/test_lag_compensation.cpp.
#pragma once

#include <algorithm>
#include <cstdint>
#include <deque>
#include <mutex>
#include <unordered_map>

namespace Umbra {
namespace Zone {

class PositionHistory {
 public:
  struct Sample {
    int64_t tMs = 0;
    float x = 0.f, y = 0.f, z = 0.f;
  };

  /** Chave da entidade: tipo de alvo (1 = player, 2 = NPC) nos 32 bits altos. */
  static uint64_t key(uint8_t targetType, uint32_t id) {
    return (static_cast<uint64_t>(targetType) << 32) | id;
  }

  explicit PositionHistory(int64_t keepMs = 1000) : keepMs_(keepMs) {}

  /** Nova amostra (tMs crescente). Amostra mais velha que keepMs é descartada. */
  void record(uint64_t k, int64_t tMs, float x, float y, float z) {
    std::lock_guard<std::mutex> lock(mu_);
    auto& q = samples_[k];
    if (!q.empty() && tMs < q.back().tMs) q.clear();  // relógio voltou: recomeça
    q.push_back({tMs, x, y, z});
    while (q.size() > 1 && q.front().tMs < tMs - keepMs_) q.pop_front();
  }

  /**
   * Posição da entidade no instante tMs (interpolada entre as amostras vizinhas). Antes da primeira
   * amostra = a primeira; depois da última = a última. false se não há histórico.
   */
  bool sample(uint64_t k, int64_t tMs, float& x, float& y, float& z) const {
    std::lock_guard<std::mutex> lock(mu_);
    const auto it = samples_.find(k);
    if (it == samples_.end() || it->second.empty()) return false;
    const auto& q = it->second;
    if (tMs <= q.front().tMs) {
      x = q.front().x, y = q.front().y, z = q.front().z;
      return true;
    }
    if (tMs >= q.back().tMs) {
      x = q.back().x, y = q.back().y, z = q.back().z;
      return true;
    }
    // Primeira amostra com t > tMs; a anterior tem t <= tMs.
    const auto hi = std::upper_bound(q.begin(), q.end(), tMs,
                                     [](int64_t t, const Sample& s) { return t < s.tMs; });
    const auto lo = hi - 1;
    const int64_t span = hi->tMs - lo->tMs;
    const float a = span > 0 ? static_cast<float>(tMs - lo->tMs) / static_cast<float>(span) : 0.f;
    x = lo->x + (hi->x - lo->x) * a;
    y = lo->y + (hi->y - lo->y) * a;
    z = lo->z + (hi->z - lo->z) * a;
    return true;
  }

  /** Remove entidades sem amostra recente (saiu da zone, NPC sumiu). */
  void pruneStale(int64_t nowMs) {
    std::lock_guard<std::mutex> lock(mu_);
    for (auto it = samples_.begin(); it != samples_.end();) {
      if (it->second.empty() || it->second.back().tMs < nowMs - keepMs_) {
        it = samples_.erase(it);
      } else {
        ++it;
      }
    }
  }

  void erase(uint64_t k) {
    std::lock_guard<std::mutex> lock(mu_);
    samples_.erase(k);
  }

  size_t size() const {
    std::lock_guard<std::mutex> lock(mu_);
    return samples_.size();
  }

 private:
  int64_t keepMs_;
  mutable std::mutex mu_;
  std::unordered_map<uint64_t, std::deque<Sample>> samples_;
};

/** Quanto voltar no tempo: o atraso informado, nunca acima do teto (0 = compensação desligada). */
inline uint32_t clampRewindMs(uint32_t reportedMs, uint32_t maxMs) { return std::min(reportedMs, maxMs); }

}  // namespace Zone
}  // namespace Umbra
