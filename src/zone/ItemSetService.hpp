#pragma once

// ItemSetService.hpp — carrega os conjuntos de equipamento do MySQL e guarda, por jogador, os
// efeitos ativos e os cooldowns. O cálculo fica em ItemSetRules; a aplicação, no CombatCoreEngine.

#include "database/MySQLConnector.hpp"
#include "zone/ItemSetRules.hpp"

#include <cstdint>
#include <memory>
#include <mutex>
#include <unordered_map>
#include <vector>

namespace Umbra {
namespace Zone {

class ItemSetService {
public:
  using ProcList = std::shared_ptr<const std::vector<SetBonus>>;

  explicit ItemSetService(std::shared_ptr<Database::MySQLConnector> db);

  /** Relê item_sets/item_set_items/item_set_bonuses. false = tabelas ausentes ou erro (mantém o que tinha). */
  bool reload();
  size_t setCount() const;

  /**
   * Calcula os bônus do equipamento, guarda os efeitos ativados do jogador e devolve todos os
   * bônus ativos (para somar os atributos). Chamado pelo CharacterStateLoader ao ler o banco.
   */
  std::vector<SetBonus> resolveForPlayer(uint32_t playerId, const std::vector<uint32_t>& equippedItemIds);

  /** Efeitos ativados do jogador (nullptr = nenhum). Só memória: pode ser chamado a cada golpe. */
  ProcList procsOf(uint32_t playerId) const;

  /** true se o efeito não está em cooldown agora. */
  bool isReady(uint32_t playerId, uint32_t bonusId, int64_t nowMs) const;
  void startCooldown(uint32_t playerId, uint32_t bonusId, int64_t nowMs, uint32_t cooldownMs);
  void clearCooldowns(uint32_t playerId);

private:
  std::shared_ptr<Database::MySQLConnector> db_;
  mutable std::mutex mu_;
  std::shared_ptr<const std::vector<ItemSet>> sets_;
  std::unordered_map<uint32_t, ProcList> playerProcs_;
  /** playerId → bonusId → fim do cooldown (Core::steadyNowMs). */
  std::unordered_map<uint32_t, std::unordered_map<uint32_t, int64_t>> cooldowns_;
};

}  // namespace Zone
}  // namespace Umbra
