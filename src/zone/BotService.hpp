#pragma once
// BotService.hpp — bots da arena (etapa D1): pool, perfil, player virtual e visual do 117.
// Plano: docs_main/PLANO_ARENA_BOTS_UE561.md §5. Guia: docs_main/GUIA_ARENA_BOTS_UE561.md.
//
// O bot é um personagem de verdade (players.is_bot = 1, conta de sistema). Antes da partida o
// serviço aplica o perfil no banco (nível, atributos, kit e ranks), recarrega o estado do combate
// e põe o bot no MovementServer como player virtual. Daí em diante ele passa pelo mesmo caminho
// do jogador: a arena o leva à cópia, o combate aplica dano e morte, o 153 marca isBot.
//
// Regra da zone: o banco só é tocado em reload() e reserve() (admin/worker da fila), nunca no tick.

#include <cstdint>
#include <memory>
#include <mutex>
#include <string>
#include <unordered_map>
#include <vector>

#include <nlohmann/json.hpp>

#include "zone/MovementProtocol.hpp"

namespace Umbra {
namespace Database {
class MySQLConnector;
}
namespace Zone {

class MovementServer;
class CombatCoreEngine;

class BotService {
 public:
  BotService(std::shared_ptr<Database::MySQLConnector> db, MovementServer* movement, CombatCoreEngine* combat);

  /** arena_bot_profiles + arena_bots + players (reload_arena). false = tabelas ausentes. */
  bool reload();

  struct Profile {
    uint32_t profileId = 0;
    std::string name;
    uint32_t classId = 0;
    bool enabled = true;
    bool mirrorLevel = true;
    int32_t fixedLevel = 20;
    int32_t levelOffset = 0;
    uint32_t statStr = 0, statDex = 0, statInt = 0, statVit = 0, statLuck = 0;
    // Cérebro (D2, §5.3/§5.4 do plano).
    uint32_t reactionMs = 400;
    float aimErrorDeg = 9.f;
    float aimErrorUu = 60.f;
    float dodgeChance = 0.35f;
    float skillUsageRate = 0.8f;
    float focusDiscipline = 0.6f;
    uint8_t targetPolicy = 0;  // 0 nearest, 1 lowest_hp, 2 healer_first, 3 threat
    uint8_t role = 0;          // 0 auto, 1 melee, 2 ranged, 3 support
    float preferredRange = 0.f;
    uint32_t healAllyBelowPct = 50;
    // A12 (combate action, add_arena_bot_guard.sql): guarda e parry contra golpe preparado.
    float guardChance = 0.4f;
    float parryChance = 0.2f;
    /** Grupo do perfil (pool_tag): "" = normal (fila e treino padrão), "elite" = Elite 50 etc. */
    std::string poolTag;
  };

  /** Uma linha da prioridade de skills (só as que o bot aprendeu no nível da partida). */
  struct SkillRule {
    uint32_t skillId = 0;
    uint32_t targetHpBelow = 0;  // % (0 = ignora)
    uint32_t selfHpBelow = 0;
    uint32_t allyHpBelow = 0;
    uint32_t enemiesInRadius = 0;
    float radius = 0.f;  // 0 = area_radius da skill
    bool targetCasting = false;
  };
  /** O que o cérebro precisa do bot reservado. */
  struct Loadout {
    Profile profile;
    uint32_t classId = 0;
    int32_t level = 1;
    /** Lista do perfil (prioridade) ou, sem lista, todas as aprendidas na ordem da árvore. */
    std::vector<SkillRule> rules;
    bool rulesFromProfile = false;
  };
  bool loadoutOf(uint32_t botId, Loadout& out) const;

  /** Pedido de bots para uma partida. */
  struct ReserveRequest {
    size_t count = 0;
    /** 0 = qualquer perfil do grupo (rodízio de classe e conjunto). Perfil dado ignora o grupo. */
    uint32_t profileId = 0;
    /** Grupo de perfis (pool_tag): "" = normais, "elite" = Elite. */
    std::string group;
    /** > 0 = nível fixo para todos (sobrepõe o do perfil). */
    int32_t forcedLevel = 0;
    /** Níveis dos jogadores humanos (perfil em modo espelho). */
    std::vector<int32_t> humanLevels;
    /** Título [BOT] no nameplate. */
    bool showTag = true;
  };
  struct ReserveResult {
    bool ok = false;
    std::vector<uint32_t> botIds;
    std::string message;
  };
  /**
   * Reserva bots livres, aplica o perfil no banco e põe cada um na zone (camada 0, no ponto
   * dado). MySQL direto: chamar fora do tick. Em falha, nada fica reservado.
   */
  ReserveResult reserve(const ReserveRequest& req, float x, float y, float z);

  /** Tira o bot da zone e devolve ao pool (fim da partida ou criação que falhou). */
  void release(const std::vector<uint32_t>& botIds);
  void releaseAll();

  bool isBot(uint32_t playerId) const;
  /** Bots livres / em uso / total (admin). */
  nlohmann::json statusJson() const;

 private:
  struct PoolBot {
    uint32_t playerId = 0;
    uint32_t profileId = 0;
    std::string name;
    uint32_t classId = 0;
    uint32_t hair = 0;
    uint32_t hairColor = 0;  // 0x01RRGGBB; 0 = padrão do modelo
    uint32_t skinTone = 0;
    uint32_t head = 0;
    bool inUse = false;
    /** Carimbo da última partida (useSeq_); maior = jogou há menos tempo. Só em memória. */
    uint64_t lastUsed = 0;
  };

  /** Nível, atributos, kit e ranks no banco; devolve o visual do 117 montado do kit. */
  bool applyProfile(const PoolBot& bot, const Profile& profile, int32_t level,
                    std::vector<EquippedVisualWireEntry>& visualOut, Loadout& loadoutOut, std::string& error);

  std::shared_ptr<Database::MySQLConnector> db_;
  MovementServer* movement_ = nullptr;
  CombatCoreEngine* combat_ = nullptr;

  mutable std::mutex mu_;
  bool tablesReady_ = false;
  int32_t maxLevel_ = 50;
  std::unordered_map<uint32_t, Profile> profiles_;
  std::vector<PoolBot> pool_;
  /** Bots reservados agora (botId -> perfil e skills da partida). */
  std::unordered_map<uint32_t, Loadout> loadouts_;
  /** Serializa reserve(): dois pedidos ao mesmo tempo não escrevem no mesmo bot. */
  std::mutex reserveMu_;
  /** Próximo carimbo do rodízio. Bot novo no pool recebe um sorteado abaixo do inicial. */
  uint64_t useSeq_ = kFirstUseStamp;
  static constexpr uint64_t kFirstUseStamp = 1000000;
};

}  // namespace Zone
}  // namespace Umbra
