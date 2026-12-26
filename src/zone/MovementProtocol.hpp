#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>
#include <cstring>
#include <string>

namespace Umbra {
namespace Zone {

// Frame binário: little-endian
// [msgType: uint8]
// 1 = move_update (client->server)
// 2 = state_update (server->clients)
// 
// Frame antigo (25 bytes):
// [player_id:uint32][x:float][y:float][z:float][yaw:float][ts_ms:uint32]
//
// Frame novo com animação (34 bytes):
// [player_id:uint32][x:float][y:float][z:float][yaw:float][speed:float][velocityZ:float][isInAir:uint8][ts_ms:uint32]

enum class MovementMsgType : uint8_t {
  MoveUpdate = 1,
  StateUpdate = 2,
  PlayerDisconnected = 3,
  PlayerInfoUpdate = 4,
  // ========== MENSAGENS SOCIAIS ==========
  PartyInvite = 10,           // Cliente -> Servidor: Enviar convite
  PartyInviteReceived = 11,   // Servidor -> Cliente: Receber convite
  PartyInviteResponse = 12,   // Cliente -> Servidor: Aceitar/Recusar
  PartyMemberJoined = 13,     // Servidor -> Clientes: Membro entrou
  PartyMemberLeft = 14,       // Servidor -> Clientes: Membro saiu
  PartyDisbanded = 15,        // Servidor -> Clientes: Grupo dissolvido
  TradeRequest = 20,          // Cliente -> Servidor: Solicitar troca
  TradeRequestReceived = 21, // Servidor -> Cliente: Receber solicitação
  TradeRequestResponse = 22,  // Cliente -> Servidor: Aceitar/Recusar
  TradeStarted = 23,          // Servidor -> Clientes: Troca iniciada
  TradeCancelled = 24,        // Servidor -> Clientes: Troca cancelada
  TradeStartedNotify = 25,    // Cliente -> Servidor: Notificar troca aceita (após HTTP)
  PartyAcceptNotify = 26,     // Cliente -> Servidor: Notificar aceite de grupo (após HTTP)
  PartyStatsRefresh = 27,     // Cliente -> Servidor: HP/MP mudou (equip/unequip), broadcast para refrescar
  PartyMemberLeftNotify = 28, // Cliente -> Servidor: Saiu do grupo (após HTTP), broadcast para outros
  FriendRequest = 30,         // Cliente -> Servidor: Solicitar amizade
  FriendRequestReceived = 31,// Servidor -> Cliente: Receber solicitação
  FriendRequestResponse = 32, // Cliente -> Servidor: Aceitar/Recusar
  FriendAdded = 33,           // Servidor -> Clientes: Amigo adicionado
  WhisperMessage = 40,        // Cliente -> Servidor: Enviar whisper
  WhisperReceived = 41,       // Servidor -> Cliente: Receber whisper
  DuelRequest = 50,           // Cliente -> Servidor: [targetPlayerId:4] desafiar duelo (etapa 6)
  DuelRequestReceived = 51,   // Servidor -> Cliente: [fromPlayerId:4][expiresSec:1][name:u16+utf8]
  DuelRequestResponse = 52,   // Cliente -> Servidor: [action:1][otherPlayerId:4] 0 recusa, 1 aceita, 2 desiste, 3 cancela
  DuelStarted = 53,           // Servidor -> os dois: bandeira, raio, contagem, regras (ver encodeDuelStarted)
  DuelEnded = 54,             // Servidor -> Cliente: [duelId:4][winner:4][loser:4][reason:1] (duelId 0 = resposta ao desafio)
  PersonalShopOpenNotify = 60,   // Cliente -> Servidor: loja aberta (após HTTP)
  PersonalShopOpened = 61,       // Servidor -> Clientes: broadcast loja
  PersonalShopCloseNotify = 62,  // Cliente -> Servidor: loja fechada
  PersonalShopClosed = 63,       // Servidor -> Clientes: broadcast fim loja
  // Loja pessoal: após compra HTTP bem-sucedida, o comprador notifica o Zone; todos refrescam listagens via HTTP
  PersonalShopListingSoldNotify = 64,  // Cliente -> Servidor: [buyerId:4][sellerId:4][shopId:4][listingId:4]
  PersonalShopListingsChanged = 65,    // Servidor -> Clientes: [sellerId:4][shopId:4][listingId:4]
  ChatLocalMessage = 66,               // Cliente -> Servidor: [msgType][fromPlayerId:4][msgLen:2][msg:utf8]
  ChatGlobalMessage = 67,              // Cliente -> Servidor: [msgType][fromPlayerId:4][msgLen:2][msg:utf8]
  ChatGroupMessage = 68,               // Cliente -> Servidor: [msgType][fromPlayerId:4][msgLen:2][msg:utf8]
  ChatLocalReceived = 69,              // Servidor -> Cliente: [msgType][fromPlayerId:4][nameLen:2][name:utf8][msgLen:2][msg:utf8]
  ChatGlobalReceived = 70,             // Servidor -> Cliente: [msgType][fromPlayerId:4][nameLen:2][name:utf8][msgLen:2][msg:utf8]
  ChatGroupReceived = 71,              // Servidor -> Cliente: [msgType][fromPlayerId:4][nameLen:2][name:utf8][msgLen:2][msg:utf8]
  ChatServerError = 72,                // Servidor -> Cliente: [msgType][errorCode:2][msgLen:2][error:utf8]
  SystemBroadcast = 73,                // Servidor -> Cliente: [msgType][severity:1][durationMs:2][nameLen:2][name][msgLen:2][msg]
  MailNotify = 74,                     // Servidor -> Cliente: [msgType][mailId:4][fromLen:2][from][subjLen:2][subject]
  GuildInviteReceived = 80,            // Servidor -> Cliente: [msgType][inviteId:4][guildId:4][fromPlayerId:4]
  GuildStateRefresh = 81,              // Servidor -> Cliente: [msgType][guildId:4]
  GuildMemberUpdated = 82,             // Servidor -> Cliente: [msgType][guildId:4][playerId:4]
  GuildMemberKicked = 83,              // Servidor -> Cliente: [msgType][guildId:4][playerId:4]
  BuffAppliedNotify = 84,              // Cliente -> Servidor: payload RemoteBuffUpdate
  RemoteBuffUpdate = 85,               // Servidor -> Clientes: mesmo payload
  PlayerVitalsNotify = 86,             // Cliente -> Servidor: HP/MP do próprio jogador
  PlayerVitalsUpdate = 87,             // Servidor -> Clientes: HP/MP de outro jogador
  ForeignVitalsNotify = 88,            // Cliente -> Servidor: HP/MP de alvo (após apply_vitals.php)
  PlayerDeathNotify = 89,              // Servidor -> Cliente: [type][playerId:4][killerId:4][reason:1]
  RespawnRequest = 90,                 // Cliente -> Servidor: [type][playerId:4][zoneId:4][spawnKeyLen:1][spawnKey]
  PlayerRespawnedNotify = 91,          // Servidor -> Cliente: [type][playerId:4][x:f][y:f][z:f][yaw:f][hp:i32][maxHp:i32][mp:i32][maxMp:i32]
  CombatEventNotify = 92,              // Servidor -> Cliente: [type][targetId:4][sourceId:4][delta:i32][reason:1][isCrit:1][isDouble:1]
  DotTickNotify = 93,                  // Servidor -> Cliente: [type][targetId:4][dotId:8][delta:i32][dotType:1]
  ConsumableEffectNotify = 94,         // Cliente -> Servidor: efeito de poção (HP/MP/buff) para broadcast AOI
  ConsumableEffectUpdate = 95,         // Servidor -> Clientes: mesmo payload que 94
  SkillCastNotify = 96,                // Cliente -> Servidor: intenção de skill
  SkillCastBroadcast = 97,             // Servidor -> Clientes: cast + paths anim/VFX/SFX
  BasicAttackNotify = 98,              // Cliente -> Servidor: ataque básico
  BasicAttackBroadcast = 99,           // Servidor -> Clientes: anim ataque básico
  NpcSpawnNotify = 100,                // Servidor -> Cliente: spawn NPC na zona
  NpcDespawnNotify = 101,              // Servidor -> Cliente: despawn NPC
  NpcStateUpdate = 102,                // Servidor -> Cliente: HP/pos NPC
  NpcCombatEvent = 103,                // Servidor -> Cliente: dano/cura em NPC (floating text)
  SkillBuffSync = 104,                 // Servidor -> Clientes: apply/remove buff de skill
  SkillCastRejected = 105,             // Servidor -> Cliente: cast rejeitado (range/mana/etc.)
  ExpGainNotify = 106,                 // Servidor -> Cliente: ganho de EXP
  LevelUpNotify = 107,                 // Servidor -> Cliente: subiu de nível
  NpcBuffSnapshotRequest = 108,        // Cliente -> Servidor: pede snapshot buffs de um NPC
  SessionAuthNotify = 109,             // Cliente -> Servidor: [msgType][tokenLen:2 LE][token:utf8]
  SessionRevokedNotify = 110,            // Servidor -> Cliente: [msgType][reason:1][msgLen:2 LE][msg:utf8]
  LootWindowOpen = 111,                // Servidor -> Cliente: janela de loot (killer)
  LootWindowClose = 112,               // Servidor -> Cliente: fecha janela
  LootTakeItem = 113,                  // Cliente -> Servidor: loot slot selecionado
  LootTakeAll = 114,                   // Cliente -> Servidor: loot all
  LootWindowUpdate = 115,              // Servidor -> Cliente: slots restantes + gold opcional
	QuestProgressNotify = 116,           // Servidor -> Cliente: progresso/ready de quest (kill)
	PlayerEquipmentVisualUpdate = 117,   // Cliente <-> Servidor: visual de equipamento (paths por slot)
	CombatControlState = 118,            // Servidor -> Cliente: flags CC/visibilidade + velocidade autoritativa
	CombatStanceState = 119,             // Cliente <-> Servidor: modo relaxado/combate (arma nas costas/na mao)
	ChatGuildMessage = 120,              // Cliente -> Servidor: [msgType][fromPlayerId:4][msgLen:2][msg:utf8] (fase 7, K5)
	ChatGuildReceived = 121,             // Servidor -> membros da guilda: [msgType][fromPlayerId:4][nameLen:2][name:utf8][msgLen:2][msg:utf8]
	SkillCastInterrupted = 122,          // Servidor -> Clientes: [msgType][sourceType:1][sourceId:4][skillId:4][reason:1] (cast cancelado)
	PlayerPositionCorrection = 123,      // Servidor -> dono: [msgType][playerId:4][x:f][y:f][z:f][yaw:f][mode:1][reason:1] (blink/teleporte autoritativo)
	CompanionRequest = 124,              // Cliente -> Servidor: [msgType][action:1][companionId:4][minRarity:1][flags:1] (invocar/recolher/filtro)
	CompanionState = 125,                // Servidor -> Clientes: estado visual do companheiro de um player (ver encodeCompanionState)
	CompanionLootCollected = 126,        // Servidor -> dono + AOI: o pet coletou um corpo (ver encodeCompanionLootCollected)
	ConsumableUseRequest = 127,          // Cliente -> Servidor: [msgType][inventoryId:4][itemTemplateId:4] (poção pela zone)
	ConsumableUseResult = 128,           // Servidor -> dono: resultado do uso (ver encodeConsumableUseResult)
	ElementalRulesSet = 129,             // Cliente -> Servidor: regras do elemental (ver decodeElementalRulesSet)
	ElementalRulesState = 130,           // Servidor -> dono: regras gravadas/confirmadas (ver encodeElementalRulesState)
	QuestStateChanged = 131,             // Cliente -> Servidor: [msgType][questId:4] aceitou/abandonou/entregou (HTTP) → recarrega cache
	QuestInteract = 132,                 // Cliente -> Servidor: [msgType][questId:4][itemTemplateId:4] usar item no local (zone valida)
	GuildMissionProgress = 133,          // Servidor -> membros da guilda: [msgType][guildMissionId:4][progress:4][required:4][status:1]
	InstanceEnterRequest = 134,          // Cliente -> Servidor: [msgType][portalNpcInstanceId:4][action:1] sala da instância (abrir/pronto/desmarcar/cancelar)
	InstanceState = 135,                 // Servidor -> dono: entrou/saiu/recusado (ver encodeInstanceState)
	InstanceLeaveRequest = 136,          // Cliente -> Servidor: [msgType] sair da instância atual
	InstanceLobbyState = 137,            // Servidor -> membros da sala: sala aberta/atualizada/fechada (ver encodeInstanceLobbyState)
	DungeonProgress = 138,               // Servidor -> membros da cópia: chefes/inimigos mortos e estado da run (etapa 5)
	DungeonCompleted = 139,              // Servidor -> cada membro: recompensas da conclusão (etapa 5)
	BossState = 140,                     // Servidor -> camada do chefe: fase, enrage, imunidade, aviso (etapa 5b)
	// Canais (Fase 1, docs_main/PLANO_CANAIS_WORLD.md §5)
	ChannelListRequest = 141,            // Cliente -> Servidor: [msgType] pede a lista de canais do mapa
	ChannelList = 142,                   // Servidor -> dono: [count:2] + por canal [serverId:4][channelNo:2][load:1][flags:1][isCurrent:1]
	ChannelSwitchRequest = 143,          // Cliente -> Servidor: [msgType][targetServerId:4][reason:1]
	ChannelSwitchResult = 144,           // Servidor -> dono: [status:1][cooldownS:2][url:str][ticket:str]
	LeaveCheckRequest = 145,             // Cliente -> Servidor: [msgType][phase:1] (0 = início da contagem, 1 = fim) sair p/ lista/login
	LeaveCheckResult = 146,              // Servidor -> dono: [phase:1][status:1 = ChannelSwitchStatus][seconds:2]
	ActorDisplaced = 147,                // Servidor -> Clientes: [msgType][targetType:1][targetId:4][kind:1][from xyz:f*3][to xyz:f*3][durationMs:2] (repulsao/puxao/investida/salto)
	ProjectileEvent = 148,               // Servidor -> Clientes: [msgType][event:1] 0=spawn [projId:4][srcType:1][srcId:4][skillId:4][origin xyz][yaw][speed][maxDist][radius][vfx:str] | 1=fim [projId:4][xyz][reason:1]
	PlayerDashRequest = 149,             // Cliente -> Servidor: [msgType][yawDeg:f32] dash universal (toque duplo na direção)
	PlayerDashResult = 150,              // Servidor -> dono: [msgType][status:1 = PlayerDashStatus][cooldownMs:u32][totalCooldownMs:u32]
	// Arena (docs_main/PLANO_ARENA_BOTS_UE561.md §7).
	ArenaQueueRequest = 151,             // Cliente -> Servidor: [msgType][action:1] + trailing (ver decodeArenaQueueRequest)
	ArenaQueueState = 152,               // Servidor -> dono: estado da fila / ready check (ver encodeArenaQueueState)
	ArenaMatchState = 153,               // Servidor -> jogadores da partida: fase, tempo, placar e roster (ver encodeArenaMatchState)
	ArenaMatchResult = 154,              // Servidor -> cada jogador: vencedor, motivo, rating/honra/ouro, K/D/A (ver encodeArenaMatchResult)
	ArenaKillEvent = 155,                // Servidor -> jogadores da partida: quem morreu, quem matou, assistências e pontos (ver encodeArenaKillEvent)
	ArenaRoomList = 156,                 // Servidor -> quem pediu (151 ação 12): salas abertas (ver encodeArenaRoomList)
	ArenaRoomState = 157,                // Servidor -> membros: a sala em que estou, regras e membros; roomId 0 = fora (ver encodeArenaRoomState)
	ArenaLiveList = 158,                 // Servidor -> quem pediu (151 ação 15): partidas abertas a espectadores (ver encodeArenaLiveList)
	ArenaMapList = 159,                  // Servidor -> quem pediu (151 ação 19): catálogo de mapas da arena (ver encodeArenaMapList)
	NetTimeSync = 160,                   // Cliente <-> Servidor: medição de RTT/relógio (ver encodeNetTimeSyncRequest/Reply)
	SetEffectTriggered = 161,            // Servidor -> Clientes: efeito de conjunto ativou (ver encodeSetEffectTriggered)
	BossMechanic = 162,                  // Servidor -> camada do chefe: áreas de uma onda de mecânica (E6b, ver encodeBossMechanic)
	CombatFeelSync = 163,                // Servidor -> Cliente: sensação de combate global (tremor/hit-stop/VFX, ver encodeCombatFeelSync)
	ActionInput = 164,                   // Cliente -> Servidor: corrida/guarda liga-desliga (A2/A3, ver decodeActionInput)
	ActionVitals = 165,                  // Servidor -> dono: estamina/guarda (kind 0) e ajustes (kind 1) (ver encodeActionVitals*)
	GuardEvent = 166,                    // Servidor -> AOI: guarda erguida/baixada, bloqueio, parry, quebra (ver encodeGuardEvent)
	NpcStrikeWarning = 167,              // Servidor -> AOI: golpe de NPC chegando (A5; ver encodeNpcStrikeWarning)
	PoiseState = 168,                    // Servidor -> alvo/atacante: equilíbrio atual e máximo (A7 HUD; ver encodePoiseState)
	ChannelBeam = 169,                   // A10 feixe canalizado: cliente -> mira/parar; servidor -> início/giro/fim (ver encodeChannelBeam*)
	WsKeepalive = 250                      // Servidor -> Cliente: heartbeat (1 byte); cliente ignora
};

/** kind em slots de loot: 0=item, 1=gold */
enum class LootEntryKind : uint8_t {
  Item = 0,
  Gold = 1
};

enum class LootCloseReason : uint8_t {
  Empty = 0,
  Expired = 1,
  ClosedByClient = 2,
  Error = 3
};

struct LootSlotPayload {
  uint8_t slotIndex = 0;
  uint8_t kind = 0;           // LootEntryKind
  uint32_t itemTemplateId = 0;  // 0 se gold
  uint32_t quantity = 0;
};

struct LootWindowOpenPayload {
  uint64_t corpseId = 0;
  uint32_t npcTemplateId = 0;
  uint32_t npcInstanceId = 0;
  std::vector<LootSlotPayload> slots;  // <= 10
};

struct LootWindowClosePayload {
  uint64_t corpseId = 0;
  uint8_t reason = 0;
};

struct LootTakeItemPayload {
  uint64_t corpseId = 0;
  uint8_t slotIndex = 0;
};

struct LootTakeAllPayload {
  uint64_t corpseId = 0;
};

struct LootWindowUpdatePayload {
  uint64_t corpseId = 0;
  int64_t playerGold = -1;  // <0 = não atualizar; >=0 = novo saldo
  uint8_t inventoryChanged = 0;
  std::vector<LootSlotPayload> slots;  // slots ainda não taken
};

/** Opcode 116: progresso de quest (kill) — status 1=active, 2=ready; flags bit0=progress, bit1=became_ready */
struct QuestProgressNotifyPayload {
  uint32_t playerId = 0;
  uint32_t questId = 0;
  uint8_t status = 1;
  uint8_t flags = 0;
};

/** Motivo de revogacao de sessao WS (opcode 110) */
enum class SessionRevokeReason : uint8_t {
  Generic = 0,
  DuplicateLogin = 1,
  AuthTimeout = 2,
  InvalidToken = 3,
  ServerFull = 4,        // canal no limite rígido (hard_cap)
  CharacterBusy = 5,     // personagem ainda carregado em outro canal (presença)
  ChannelTransfer = 6    // fim normal da sessão depois do 144 ok (o cliente reconecta no destino)
};

/** Motivo de rejeição de skill (opcode 105) */
enum class SkillCastRejectReason : uint8_t {
  Unknown = 0,
  RangeExceeded = 1,
  NoMana = 2,
  OnCooldown = 3,
  CannotCast = 4,
  NoTarget = 5,
  SkillNotFound = 6
};

struct SkillCastRejectedPayload {
  uint32_t playerId = 0;
  uint32_t skillId = 0;
  uint8_t reason = 0;
  std::string message;
};

/** Motivo do opcode 122 (cast com castTimeMs cancelado antes do hit). */
enum class SkillCastInterruptReason : uint8_t {
  Moved = 1,         // o caster andou numa skill sem move cast (mana e CD devolvidos)
  Interrupted = 2,   // efeito INTERRUPT de um inimigo (perde mana e CD)
  CrowdControl = 3,  // stun/silence/knockback no caster (perde mana e CD)
  Died = 4
};

/** Opcode 147: tipo do deslocamento forcado (efeito KNOCKBACK). */
enum class ActorDisplaceKind : uint8_t {
  Knockback = 0,  // value_flat > 0: empurrado para longe do caster
  Pull = 1,       // value_flat < 0: puxado ate o caster
  Dash = 2,       // skill shot aim_mode DASH: o proprio caster investe (sem anim de knockback)
  Leap = 3,       // skill shot aim_mode LEAP: salto do caster (cliente faz o arco em Z)
  Dodge = 4       // opcode 149: dash universal do player (anim de esquiva no ABP)
};

/** Opcode 150: resposta ao pedido de dash (149). */
enum class PlayerDashStatus : uint8_t {
  Ok = 0,
  OnCooldown = 1,
  Blocked = 2,     // stun/root
  Unavailable = 3  // morto, loja pessoal aberta ou sem posição
};

/** Opcode 149: direção do dash no mundo (yaw em graus, já relativo à câmera no cliente). */
struct PlayerDashRequestPayload {
  float yawDeg = 0.f;
};

/** Opcode 150: cooldownMs = quanto falta; totalCooldownMs = duração cheia (para o ícone). */
struct PlayerDashResultPayload {
  uint8_t status = 0;  // PlayerDashStatus
  uint32_t cooldownMs = 0;
  uint32_t totalCooldownMs = 0;
};

/** Opcode 148: evento do projetil (aim_mode PROJECTILE). */
enum class ProjectileEventKind : uint8_t {
  Spawn = 0,
  End = 1
};

/** Opcode 148 (fim): motivo. */
enum class ProjectileEndReason : uint8_t {
  Hit = 0,       // parou no alvo (sem pierce)
  MaxRange = 1,  // chegou ao fim do alcance
  Removed = 2    // caster sumiu/morreu
};

struct ProjectileSpawnPayload {
  uint32_t projectileId = 0;
  uint8_t sourceType = 1;  // CombatTargetType
  uint32_t sourceId = 0;
  uint32_t skillId = 0;
  float originX = 0.f, originY = 0.f, originZ = 0.f;
  float yawDeg = 0.f;
  float speed = 0.f;    // uu/s
  float maxDist = 0.f;  // uu
  float radius = 0.f;   // uu (meia largura)
  std::string vfxPath;
  /**
   * A10 (Alchemist): trailing do arremesso (aim_mode 8). arcApexUu > 0 = voa em arco (parábola) da origem até
   * origem + dir * maxDist, com o topo a arcApexUu acima da reta, e não acerta ninguém no caminho: explode no
   * pouso (End reason Hit). targetZ = altura do pouso. Frame antigo = 0 (reto).
   */
  uint16_t arcApexUu = 0;
  float targetZ = 0.f;
};

struct ProjectileEndPayload {
  uint32_t projectileId = 0;
  float x = 0.f, y = 0.f, z = 0.f;
  uint8_t reason = 0;  // ProjectileEndReason
};

/** Opcode 147: o cliente toca knockback/pulled e desliza o actor de from ate to. */
struct ActorDisplacedPayload {
  uint8_t targetType = 1;  // CombatTargetType: 1 = player, 2 = NPC
  uint32_t targetId = 0;
  uint8_t kind = 0;        // ActorDisplaceKind
  float fromX = 0.f, fromY = 0.f, fromZ = 0.f;
  float toX = 0.f, toY = 0.f, toZ = 0.f;
  uint16_t durationMs = 0;
};

struct SkillCastInterruptedPayload {
  uint8_t sourceType = 1;  // CombatTargetType: 1 = player, 2 = NPC
  uint32_t sourceId = 0;
  uint32_t skillId = 0;
  uint8_t reason = 0;      // SkillCastInterruptReason
};

struct ExpGainNotifyPayload {
  uint32_t playerId = 0;
  int32_t expGained = 0;
  int64_t totalExp = 0;
  int32_t expForNext = 0;
  uint8_t progressPercent = 0;
  int32_t expInCurrentLevel = 0;
};

struct LevelUpNotifyPayload {
  uint32_t playerId = 0;
  uint32_t newLevel = 0;
  uint8_t levelsGained = 0;
  uint16_t statPointsGained = 0;
  uint16_t skillPointsAvail = 0;
};

/** reason em vitals/combate: 0=unknown, 1=DAMAGE, 2=HEAL, 3=SKILL, 4=ENV, 5=DOT */
enum class CombatReason : uint8_t {
  Unknown = 0,
  Damage = 1,
  Heal = 2,
  Skill = 3,
  Env = 4,
  Dot = 5,
  Miss = 6,
  Immune = 7,  // R3: CC bloqueado (retorno decrescente ou NPC cc_immune); delta 0, texto "Imune"
  // A6: o player desviou de fato (saiu do arco do golpe/skill ou estava nos i-frames do dash); delta 0.
  // O cliente mostra o toast "EVADE!" (Miss = 6 fica só para o erro calculado pelos status).
  Evade = 8
};

enum class CombatTargetType : uint8_t {
  Player = 1,
  Npc = 2
};

/** action: 0 = applied/refresh, 1 = removed/expired */
struct RemoteBuffPayload {
  uint32_t playerId = 0;
  uint8_t action = 0;
  std::string buffKey;
  int32_t bonusValue = 0;
  int64_t expiresAtMs = 0;
  uint32_t durationMs = 0;
  uint32_t itemTemplateId = 0;
  std::string itemName;
  std::string iconPath;
};

/** action: 0 = apply/refresh, 1 = remove/expired — buffs de skill (opcode 104) */
struct SkillBuffSyncPayload {
  uint8_t action = 0;
  uint32_t targetPlayerId = 0;
  uint64_t buffId = 0;
  uint32_t skillId = 0;
  uint8_t buffType = 0;
  uint8_t stacks = 1;
  int32_t valueFlat = 0;
  int16_t valuePercent = 0;
  int64_t expiresAtMs = 0;
  uint32_t durationMs = 0;
  std::string targetStat;
  std::string skillName;
  std::string iconPath;
  /** 0 = jogador (targetPlayerId), 1 = NPC (npc_instance_id em targetPlayerId). */
  uint8_t targetType = 0;
  /** STUN/SILENCE/ROOT/SLOW/BUFF_STAT/... — append após targetType (compatível). */
  std::string effectType;
  /** Niagara loop no corpo enquanto o buff estiver ativo (compatível: frames antigos sem campo). */
  std::string buffVfxPath;
};

/** Opcode 118: estado agregado derivado dos efeitos runtime. */
struct CombatControlStatePayload {
  uint32_t targetId = 0;
  uint8_t targetType = 0;  // 0=player, 1=NPC
  uint8_t flags = 0;       // bit0 stun, bit1 silence, bit2 root, bit3 stealth, bit4 invulnerable
  uint16_t movementSpeedPercent = 100;
};

enum class ChatChannel : uint8_t {
  Local = 1,
  Global = 2,
  Group = 3
};

enum class ChatErrorCode : uint16_t {
  Unknown = 0,
  InvalidPayload = 1,
  EmptyMessage = 2,
  MessageTooLong = 3,
  RateLimitExceeded = 4,
  NotAuthenticated = 5
};

struct MovementFrame {
  MovementMsgType type;
  uint32_t playerId;
  float x;
  float y;
  float z;
  float yaw;
  uint32_t tsMs;
};

inline std::vector<uint8_t> encode(const MovementFrame& f) {
  std::vector<uint8_t> out;
  out.reserve(1 + 4 + 4*4 + 4);  // 25 bytes (frame antigo)
  out.push_back(static_cast<uint8_t>(f.type));
  auto write32 = [&out](uint32_t v){
    out.push_back(static_cast<uint8_t>(v & 0xFF));
    out.push_back(static_cast<uint8_t>((v >> 8) & 0xFF));
    out.push_back(static_cast<uint8_t>((v >> 16) & 0xFF));
    out.push_back(static_cast<uint8_t>((v >> 24) & 0xFF));
  };
  auto writeF = [&out, &write32](float fv){
    static_assert(sizeof(float)==4, "float not 4 bytes");
    uint32_t u; std::memcpy(&u, &fv, 4);
    write32(u);
  };
  write32(f.playerId);
  writeF(f.x); writeF(f.y); writeF(f.z); writeF(f.yaw);
  write32(f.tsMs);
  return out;
}

// Codificar frame com animação (34 bytes)
inline std::vector<uint8_t> encodeWithAnimation(const MovementFrame& f,
                                                float speed,
                                                float velocityZ,
                                                bool isInAir) {
  std::vector<uint8_t> out;
  out.reserve(1 + 4 + 4*4 + 4 + 4 + 4 + 1 + 4);  // 34 bytes (frame novo)
  out.push_back(static_cast<uint8_t>(f.type));
  
  auto write32 = [&out](uint32_t v){
    out.push_back(static_cast<uint8_t>(v & 0xFF));
    out.push_back(static_cast<uint8_t>((v >> 8) & 0xFF));
    out.push_back(static_cast<uint8_t>((v >> 16) & 0xFF));
    out.push_back(static_cast<uint8_t>((v >> 24) & 0xFF));
  };
  
  auto writeF = [&out, &write32](float fv){
    static_assert(sizeof(float)==4, "float not 4 bytes");
    uint32_t u;
    std::memcpy(&u, &fv, 4);
    write32(u);
  };
  
  write32(f.playerId);
  writeF(f.x);
  writeF(f.y);
  writeF(f.z);
  writeF(f.yaw);
  writeF(speed);        // NOVO: Velocidade horizontal
  writeF(velocityZ);    // NOVO: Velocidade vertical
  out.push_back(isInAir ? 1u : 0u);  // NOVO: Estado no ar
  write32(f.tsMs);
  
  return out;
}

inline bool decode(const std::vector<uint8_t>& data, MovementFrame& f) {
  const size_t frameSizeOld = 1 + 4 + 4*4 + 4;  // 25 bytes (frame antigo)
  if (data.size() < frameSizeOld) return false;
  
  size_t off = 0;
  f.type = static_cast<MovementMsgType>(data[off++]);
  auto read32 = [&data](size_t& off)->uint32_t{
    uint32_t v = static_cast<uint32_t>(data[off]) |
                 (static_cast<uint32_t>(data[off+1])<<8) |
                 (static_cast<uint32_t>(data[off+2])<<16) |
                 (static_cast<uint32_t>(data[off+3])<<24);
    off += 4; return v;
  };
  auto readF = [&read32](size_t& off)->float{
    uint32_t u = read32(off); float fv; std::memcpy(&fv, &u, 4); return fv;
  };
  f.playerId = read32(off);
  f.x = readF(off); f.y = readF(off); f.z = readF(off); f.yaw = readF(off);
  f.tsMs = read32(off);
  // Ignorar campos de animação se presentes (compatibilidade retroativa)
  return true;
}

// Decodificar frame com animação (34 bytes)
// Retorna true se o frame tinha animação, false se era frame antigo (25 bytes)
inline bool decodeWithAnimation(const std::vector<uint8_t>& data, 
                                 MovementFrame& f,
                                 float& speed,
                                 float& velocityZ,
                                 bool& isInAir) {
  const size_t frameSizeOld = 1 + 4 + 4*4 + 4;      // 25 bytes (frame antigo)
  const size_t frameSizeNew = frameSizeOld + 4 + 4 + 1;  // 34 bytes (frame novo)
  
  if (data.size() < frameSizeOld) return false;
  
  size_t off = 0;
  f.type = static_cast<MovementMsgType>(data[off++]);
  
  auto read32 = [&data](size_t& off)->uint32_t{
    uint32_t v = static_cast<uint32_t>(data[off]) |
                 (static_cast<uint32_t>(data[off+1])<<8) |
                 (static_cast<uint32_t>(data[off+2])<<16) |
                 (static_cast<uint32_t>(data[off+3])<<24);
    off += 4; return v;
  };
  
  auto readF = [&read32](size_t& off)->float{
    uint32_t u = read32(off);
    float fv;
    std::memcpy(&fv, &u, 4);
    return fv;
  };
  
  f.playerId = read32(off);
  f.x = readF(off);
  f.y = readF(off);
  f.z = readF(off);
  f.yaw = readF(off);
  
  // Se há pelo menos 34 bytes, tentar ler campos de animação
  if (data.size() >= frameSizeNew) {
    speed = readF(off);        // Velocidade horizontal
    velocityZ = readF(off);    // Velocidade vertical
    isInAir = (data[off++] != 0);  // Estado no ar
    f.tsMs = read32(off);
    return true;  // Frame com animação
  } else {
    // Frame antigo (25 bytes) - campos de animação com valores padrão
    f.tsMs = read32(off);
    speed = 0.0f;
    velocityZ = 0.0f;
    isInAir = false;
    return false;  // Frame sem animação
  }
}

// Codificar mensagem de desconexão de player (5 bytes: [msgType:uint8][playerId:uint32])
inline std::vector<uint8_t> encodePlayerDisconnected(uint32_t playerId) {
  std::vector<uint8_t> out;
  out.reserve(5);
  out.push_back(static_cast<uint8_t>(MovementMsgType::PlayerDisconnected));
  
  auto write32 = [&out](uint32_t v){
    out.push_back(static_cast<uint8_t>(v & 0xFF));
    out.push_back(static_cast<uint8_t>((v >> 8) & 0xFF));
    out.push_back(static_cast<uint8_t>((v >> 16) & 0xFF));
    out.push_back(static_cast<uint8_t>((v >> 24) & 0xFF));
  };
  
  write32(playerId);
  return out;
}

// Codificar mensagem PlayerInfoUpdate:
// [msgType:uint8][playerId:uint32][nameLen:uint16][name:bytes][titleLen:uint16][title:bytes][guildLen:uint16][guild:bytes]
// [classId:uint32][hair:uint32][head:uint32] — opcional; clientes antigos param após guild
// [hairColor:uint32][skinTone:uint32] — trailing opcional (0x01RRGGBB sRGB; 0 = padrão do modelo)
inline std::vector<uint8_t> encodePlayerInfoUpdate(uint32_t playerId, 
                                                    const std::string& name, 
                                                    const std::string& title,
                                                    const std::string& guildName = "",
                                                    uint32_t classId = 0,
                                                    uint32_t hair = 0,
                                                    uint32_t head = 0,
                                                    uint32_t hairColor = 0,
                                                    uint32_t skinTone = 0) {
  std::vector<uint8_t> out;
  out.reserve(1 + 4 + 2 + name.size() + 2 + title.size() + 2 + guildName.size() + 20);
  
  out.push_back(static_cast<uint8_t>(MovementMsgType::PlayerInfoUpdate));
  
  auto write32 = [&out](uint32_t v){
    out.push_back(static_cast<uint8_t>(v & 0xFF));
    out.push_back(static_cast<uint8_t>((v >> 8) & 0xFF));
    out.push_back(static_cast<uint8_t>((v >> 16) & 0xFF));
    out.push_back(static_cast<uint8_t>((v >> 24) & 0xFF));
  };
  
  auto write16 = [&out](uint16_t v){
    out.push_back(static_cast<uint8_t>(v & 0xFF));
    out.push_back(static_cast<uint8_t>((v >> 8) & 0xFF));
  };
  
  write32(playerId);
  write16(static_cast<uint16_t>(name.size()));
  out.insert(out.end(), name.begin(), name.end());
  write16(static_cast<uint16_t>(title.size()));
  out.insert(out.end(), title.begin(), title.end());
  write16(static_cast<uint16_t>(guildName.size()));
  out.insert(out.end(), guildName.begin(), guildName.end());
  write32(classId);
  write32(hair);
  write32(head);
  write32(hairColor);
  write32(skinTone);
  
  return out;
}

// Decodificar mensagem PlayerInfoUpdate
inline bool decodePlayerInfoUpdate(const std::vector<uint8_t>& data,
                                   uint32_t& playerId,
                                   std::string& name,
                                   std::string& title,
                                   std::string& guildName,
                                   uint32_t* classId = nullptr,
                                   uint32_t* hair = nullptr,
                                   uint32_t* head = nullptr,
                                   uint32_t* hairColor = nullptr,
                                   uint32_t* skinTone = nullptr) {
  guildName.clear();
  if (classId) *classId = 0;
  if (hair) *hair = 0;
  if (head) *head = 0;
  if (hairColor) *hairColor = 0;
  if (skinTone) *skinTone = 0;
  if (data.size() < 7) return false;  // Mínimo: msgType(1) + playerId(4) + nameLen(2)
  
  size_t off = 0;
  MovementMsgType type = static_cast<MovementMsgType>(data[off++]);
  if (type != MovementMsgType::PlayerInfoUpdate) return false;
  
  auto read32 = [&data](size_t& off)->uint32_t{
    uint32_t v = static_cast<uint32_t>(data[off]) |
                 (static_cast<uint32_t>(data[off+1])<<8) |
                 (static_cast<uint32_t>(data[off+2])<<16) |
                 (static_cast<uint32_t>(data[off+3])<<24);
    off += 4; return v;
  };
  
  auto read16 = [&data](size_t& off)->uint16_t{
    uint16_t v = static_cast<uint16_t>(data[off]) |
                 (static_cast<uint16_t>(data[off+1])<<8);
    off += 2; return v;
  };
  
  playerId = read32(off);
  uint16_t nameLen = read16(off);
  if (data.size() < off + nameLen + 2) return false;
  
  name.assign(reinterpret_cast<const char*>(data.data() + off), nameLen);
  off += nameLen;
  
  uint16_t titleLen = read16(off);
  if (data.size() < off + titleLen) return false;
  
  title.assign(reinterpret_cast<const char*>(data.data() + off), titleLen);
  off += titleLen;

  // Campo opcional no final do payload (compat com clientes/servidores antigos)
  if (data.size() >= off + 2) {
    uint16_t guildLen = read16(off);
    if (data.size() < off + guildLen) return false;
    guildName.assign(reinterpret_cast<const char*>(data.data() + off), guildLen);
    off += guildLen;
  }

  if (data.size() >= off + 12) {
    if (classId) *classId = read32(off);
    else off += 4;
    if (hair) *hair = read32(off);
    else off += 4;
    if (head) *head = read32(off);
    else off += 4;
  }
  if (data.size() >= off + 8) {
    const uint32_t hc = read32(off);
    const uint32_t st = read32(off);
    if (hairColor) *hairColor = hc;
    if (skinTone) *skinTone = st;
  }
  return true;
}

// Compatibilidade com chamadas antigas sem guildName.
inline bool decodePlayerInfoUpdate(const std::vector<uint8_t>& data,
                                   uint32_t& playerId,
                                   std::string& name,
                                   std::string& title) {
  std::string ignoredGuild;
  return decodePlayerInfoUpdate(data, playerId, name, title, ignoredGuild);
}

struct EquippedVisualWireEntry {
  uint8_t equipSlot = 0;
  std::string meshPath;
  uint8_t flags = 0;  // bit0 = hide_hair
  uint8_t refinementLevel = 0;  // 0–12; frames antigos sem byte → 0
  std::string hideBodySlots;    // slots de material do body a esconder ("Hands,Feet"); antigo → vazio
  std::string materialPath;     // material que troca o da malha (cor do conjunto); antigo/vazio → o da malha
};

/** Limite de bytes de hide_body_slots por entrada no opcode 117. */
constexpr size_t kEquipHideBodySlotsMaxBytes = 256;
/** Limite de bytes do path do material por entrada no opcode 117. */
constexpr size_t kEquipMaterialPathMaxBytes = 256;

// PlayerEquipmentVisualUpdate (117):
// [msgType:uint8][playerId:uint32][count:uint8]
// repeat count: [equipSlot:uint8][pathLen:uint16 LE][path:utf8]
// trailing (opcional, legado ignora se curto): repeat count [flags:uint8]  bit0=hide_hair
// trailing2 (opcional): repeat count [refinementLevel:uint8]
// trailing3 (opcional): repeat count [len:uint16 LE][hide_body_slots:utf8 <= 256]
// trailing4 (opcional): repeat count [len:uint16 LE][material_path:utf8 <= 256]
inline std::vector<uint8_t> encodePlayerEquipmentVisualUpdate(
    uint32_t playerId,
    const std::vector<EquippedVisualWireEntry>& entries) {
  std::vector<uint8_t> out;
  out.reserve(6 + entries.size() * 10);
  out.push_back(static_cast<uint8_t>(MovementMsgType::PlayerEquipmentVisualUpdate));

  auto write32 = [&out](uint32_t v) {
    out.push_back(static_cast<uint8_t>(v & 0xFF));
    out.push_back(static_cast<uint8_t>((v >> 8) & 0xFF));
    out.push_back(static_cast<uint8_t>((v >> 16) & 0xFF));
    out.push_back(static_cast<uint8_t>((v >> 24) & 0xFF));
  };
  auto write16 = [&out](uint16_t v) {
    out.push_back(static_cast<uint8_t>(v & 0xFF));
    out.push_back(static_cast<uint8_t>((v >> 8) & 0xFF));
  };

  write32(playerId);
  const uint8_t count = static_cast<uint8_t>(std::min<size_t>(entries.size(), 255));
  out.push_back(count);
  for (size_t i = 0; i < count; ++i) {
    const auto& e = entries[i];
    out.push_back(e.equipSlot);
    const uint16_t pathLen = static_cast<uint16_t>(std::min<size_t>(e.meshPath.size(), 65535));
    write16(pathLen);
    out.insert(out.end(), e.meshPath.begin(), e.meshPath.begin() + pathLen);
  }
  for (size_t i = 0; i < count; ++i) {
    out.push_back(entries[i].flags);
  }
  for (size_t i = 0; i < count; ++i) {
    out.push_back(entries[i].refinementLevel);
  }
  for (size_t i = 0; i < count; ++i) {
    const auto& s = entries[i].hideBodySlots;
    const uint16_t len = static_cast<uint16_t>(std::min<size_t>(s.size(), kEquipHideBodySlotsMaxBytes));
    write16(len);
    out.insert(out.end(), s.begin(), s.begin() + len);
  }
  for (size_t i = 0; i < count; ++i) {
    // Path cortado não carrega: acima do limite vai vazio (material da malha).
    const auto& s = entries[i].materialPath;
    const uint16_t len = s.size() <= kEquipMaterialPathMaxBytes ? static_cast<uint16_t>(s.size()) : 0;
    write16(len);
    out.insert(out.end(), s.begin(), s.begin() + len);
  }
  return out;
}

inline bool decodePlayerEquipmentVisualUpdate(
    const std::vector<uint8_t>& data,
    uint32_t& playerId,
    std::vector<EquippedVisualWireEntry>& outEntries) {
  outEntries.clear();
  if (data.size() < 6) return false;
  if (static_cast<MovementMsgType>(data[0]) != MovementMsgType::PlayerEquipmentVisualUpdate) return false;

  size_t off = 1;
  auto read32 = [&]() -> uint32_t {
    if (off + 4 > data.size()) return 0;
    uint32_t v = static_cast<uint32_t>(data[off])
               | (static_cast<uint32_t>(data[off + 1]) << 8)
               | (static_cast<uint32_t>(data[off + 2]) << 16)
               | (static_cast<uint32_t>(data[off + 3]) << 24);
    off += 4;
    return v;
  };
  auto read16 = [&]() -> uint16_t {
    if (off + 2 > data.size()) return 0;
    uint16_t v = static_cast<uint16_t>(data[off])
               | (static_cast<uint16_t>(data[off + 1]) << 8);
    off += 2;
    return v;
  };

  playerId = read32();
  if (off >= data.size()) return false;
  const uint8_t count = data[off++];
  outEntries.reserve(count);
  for (uint8_t i = 0; i < count; ++i) {
    if (off >= data.size()) return false;
    EquippedVisualWireEntry entry;
    entry.equipSlot = data[off++];
    const uint16_t pathLen = read16();
    if (off + pathLen > data.size()) return false;
    entry.meshPath.assign(reinterpret_cast<const char*>(data.data() + off), pathLen);
    off += pathLen;
    outEntries.push_back(std::move(entry));
  }
  // Flags trailing (compat: buffer curto → flags=0)
  if (off + count <= data.size()) {
    for (uint8_t i = 0; i < count; ++i) {
      outEntries[i].flags = data[off++];
    }
  }
  // Refinement trailing (compat: buffer curto → 0)
  if (off + count <= data.size()) {
    for (uint8_t i = 0; i < count; ++i) {
      outEntries[i].refinementLevel = data[off++];
    }
  }
  // hide_body_slots trailing3 (compat: buffer curto → vazio; string truncada → para sem erro)
  for (uint8_t i = 0; i < count; ++i) {
    if (off + 2 > data.size()) return true;
    const uint16_t len = read16();
    if (len > kEquipHideBodySlotsMaxBytes || off + len > data.size()) return true;
    outEntries[i].hideBodySlots.assign(reinterpret_cast<const char*>(data.data() + off), len);
    off += len;
  }
  // material_path trailing4 (compat: buffer curto → vazio = material da malha)
  for (uint8_t i = 0; i < count; ++i) {
    if (off + 2 > data.size()) break;
    const uint16_t len = read16();
    if (len > kEquipMaterialPathMaxBytes || off + len > data.size()) break;
    outEntries[i].materialPath.assign(reinterpret_cast<const char*>(data.data() + off), len);
    off += len;
  }
  return true;
}

// CombatStanceState (119): modo relaxado/combate do player (cliente -> zone -> todos).
// [msgType:uint8][playerId:uint32 LE][stance:uint8][flags:uint8]
// stance: 0 = relaxado (arma nas costas), 1 = combate (arma na mao)
// flags: bit0 = automatico (entrou em combate pelo ataque; sem anim de sacar)
constexpr uint8_t kCombatStanceFlagAuto = 0x01;

struct CombatStancePayload {
  uint32_t playerId = 0;
  uint8_t stance = 0;
  uint8_t flags = 0;
};

inline std::vector<uint8_t> encodeCombatStanceState(const CombatStancePayload& p) {
  std::vector<uint8_t> out;
  out.reserve(7);
  out.push_back(static_cast<uint8_t>(MovementMsgType::CombatStanceState));
  out.push_back(static_cast<uint8_t>(p.playerId & 0xFF));
  out.push_back(static_cast<uint8_t>((p.playerId >> 8) & 0xFF));
  out.push_back(static_cast<uint8_t>((p.playerId >> 16) & 0xFF));
  out.push_back(static_cast<uint8_t>((p.playerId >> 24) & 0xFF));
  out.push_back(p.stance ? 1 : 0);
  out.push_back(p.flags);
  return out;
}

inline bool decodeCombatStanceState(const std::vector<uint8_t>& data, CombatStancePayload& p) {
  if (data.size() < 6) return false;
  if (static_cast<MovementMsgType>(data[0]) != MovementMsgType::CombatStanceState) return false;
  p.playerId = static_cast<uint32_t>(data[1])
             | (static_cast<uint32_t>(data[2]) << 8)
             | (static_cast<uint32_t>(data[3]) << 16)
             | (static_cast<uint32_t>(data[4]) << 24);
  p.stance = data[5] ? 1 : 0;
  // flags trailing (frame curto -> 0)
  p.flags = data.size() > 6 ? data[6] : 0;
  return true;
}

inline std::vector<uint8_t> encodeGuildNotify(MovementMsgType msgType, uint32_t guildId) {
  std::vector<uint8_t> out;
  out.reserve(5);
  out.push_back(static_cast<uint8_t>(msgType));
  out.push_back(static_cast<uint8_t>(guildId & 0xFF));
  out.push_back(static_cast<uint8_t>((guildId >> 8) & 0xFF));
  out.push_back(static_cast<uint8_t>((guildId >> 16) & 0xFF));
  out.push_back(static_cast<uint8_t>((guildId >> 24) & 0xFF));
  return out;
}

inline std::vector<uint8_t> encodeGuildMemberNotify(MovementMsgType msgType, uint32_t guildId, uint32_t playerId) {
  std::vector<uint8_t> out;
  out.reserve(9);
  out.push_back(static_cast<uint8_t>(msgType));
  auto write32 = [&out](uint32_t v){
    out.push_back(static_cast<uint8_t>(v & 0xFF));
    out.push_back(static_cast<uint8_t>((v >> 8) & 0xFF));
    out.push_back(static_cast<uint8_t>((v >> 16) & 0xFF));
    out.push_back(static_cast<uint8_t>((v >> 24) & 0xFF));
  };
  write32(guildId);
  write32(playerId);
  return out;
}

inline bool decodeGuildNotify(const std::vector<uint8_t>& data, uint32_t& guildId) {
  if (data.size() < 5) return false;
  guildId = static_cast<uint32_t>(data[1]) |
            (static_cast<uint32_t>(data[2]) << 8) |
            (static_cast<uint32_t>(data[3]) << 16) |
            (static_cast<uint32_t>(data[4]) << 24);
  return true;
}

inline std::vector<uint8_t> encodeGuildInviteReceived(uint32_t inviteId, uint32_t guildId, uint32_t fromPlayerId, uint32_t toPlayerId) {
  std::vector<uint8_t> out;
  out.reserve(17);
  out.push_back(static_cast<uint8_t>(MovementMsgType::GuildInviteReceived));
  auto write32 = [&out](uint32_t v){
    out.push_back(static_cast<uint8_t>(v & 0xFF));
    out.push_back(static_cast<uint8_t>((v >> 8) & 0xFF));
    out.push_back(static_cast<uint8_t>((v >> 16) & 0xFF));
    out.push_back(static_cast<uint8_t>((v >> 24) & 0xFF));
  };
  write32(inviteId);
  write32(guildId);
  write32(fromPlayerId);
  write32(toPlayerId);
  return out;
}

inline bool decodeGuildInviteReceived(const std::vector<uint8_t>& data, uint32_t& inviteId, uint32_t& guildId, uint32_t& fromPlayerId, uint32_t& toPlayerId) {
  if (data.size() < 17) return false;
  size_t off = 1;
  auto read32 = [&data](size_t& o)->uint32_t{
    uint32_t v = static_cast<uint32_t>(data[o]) |
                 (static_cast<uint32_t>(data[o+1])<<8) |
                 (static_cast<uint32_t>(data[o+2])<<16) |
                 (static_cast<uint32_t>(data[o+3])<<24);
    o += 4; return v;
  };
  inviteId = read32(off);
  guildId = read32(off);
  fromPlayerId = read32(off);
  toPlayerId = read32(off);
  return true;
}

// ============================================================================
// MENSAGENS SOCIAIS - ENCODE/DECODE
// ============================================================================

// Codificar mensagem de convite de grupo: [msgType:uint8][fromPlayerId:uint32][toPlayerId:uint32][partyId:uint32]
inline std::vector<uint8_t> encodePartyInvite(uint32_t fromPlayerId, uint32_t toPlayerId, uint32_t partyId = 0) {
  std::vector<uint8_t> out;
  out.reserve(13);
  out.push_back(static_cast<uint8_t>(MovementMsgType::PartyInvite));
  
  auto write32 = [&out](uint32_t v){
    out.push_back(static_cast<uint8_t>(v & 0xFF));
    out.push_back(static_cast<uint8_t>((v >> 8) & 0xFF));
    out.push_back(static_cast<uint8_t>((v >> 16) & 0xFF));
    out.push_back(static_cast<uint8_t>((v >> 24) & 0xFF));
  };
  
  write32(fromPlayerId);
  write32(toPlayerId);
  write32(partyId);
  return out;
}

// Decodificar mensagem de convite de grupo
inline bool decodePartyInvite(const std::vector<uint8_t>& data, uint32_t& fromPlayerId, uint32_t& toPlayerId, uint32_t& partyId) {
  if (data.size() < 13) return false;
  size_t off = 1; // Skip msgType
  
  auto read32 = [&data](size_t& off)->uint32_t{
    uint32_t v = static_cast<uint32_t>(data[off]) |
                 (static_cast<uint32_t>(data[off+1])<<8) |
                 (static_cast<uint32_t>(data[off+2])<<16) |
                 (static_cast<uint32_t>(data[off+3])<<24);
    off += 4; return v;
  };
  
  fromPlayerId = read32(off);
  toPlayerId = read32(off);
  partyId = read32(off);
  return true;
}

// Codificar mensagem de solicitação de troca: [msgType:uint8][fromPlayerId:uint32][toPlayerId:uint32]
inline std::vector<uint8_t> encodeTradeRequest(uint32_t fromPlayerId, uint32_t toPlayerId) {
  std::vector<uint8_t> out;
  out.reserve(9);
  out.push_back(static_cast<uint8_t>(MovementMsgType::TradeRequest));
  
  auto write32 = [&out](uint32_t v){
    out.push_back(static_cast<uint8_t>(v & 0xFF));
    out.push_back(static_cast<uint8_t>((v >> 8) & 0xFF));
    out.push_back(static_cast<uint8_t>((v >> 16) & 0xFF));
    out.push_back(static_cast<uint8_t>((v >> 24) & 0xFF));
  };
  
  write32(fromPlayerId);
  write32(toPlayerId);
  return out;
}

// Decodificar mensagem de solicitação de troca
inline bool decodeTradeRequest(const std::vector<uint8_t>& data, uint32_t& fromPlayerId, uint32_t& toPlayerId) {
  if (data.size() < 9) return false;
  size_t off = 1;
  
  auto read32 = [&data](size_t& off)->uint32_t{
    uint32_t v = static_cast<uint32_t>(data[off]) |
                 (static_cast<uint32_t>(data[off+1])<<8) |
                 (static_cast<uint32_t>(data[off+2])<<16) |
                 (static_cast<uint32_t>(data[off+3])<<24);
    off += 4; return v;
  };
  
  fromPlayerId = read32(off);
  toPlayerId = read32(off);
  return true;
}

// Codificar mensagem de solicitação de amizade: [msgType:uint8][fromPlayerId:uint32][toPlayerId:uint32]
inline std::vector<uint8_t> encodeFriendRequest(uint32_t fromPlayerId, uint32_t toPlayerId) {
  std::vector<uint8_t> out;
  out.reserve(9);
  out.push_back(static_cast<uint8_t>(MovementMsgType::FriendRequest));
  
  auto write32 = [&out](uint32_t v){
    out.push_back(static_cast<uint8_t>(v & 0xFF));
    out.push_back(static_cast<uint8_t>((v >> 8) & 0xFF));
    out.push_back(static_cast<uint8_t>((v >> 16) & 0xFF));
    out.push_back(static_cast<uint8_t>((v >> 24) & 0xFF));
  };
  
  write32(fromPlayerId);
  write32(toPlayerId);
  return out;
}

// Decodificar mensagem de solicitação de amizade
inline bool decodeFriendRequest(const std::vector<uint8_t>& data, uint32_t& fromPlayerId, uint32_t& toPlayerId) {
  if (data.size() < 9) return false;
  size_t off = 1;
  
  auto read32 = [&data](size_t& off)->uint32_t{
    uint32_t v = static_cast<uint32_t>(data[off]) |
                 (static_cast<uint32_t>(data[off+1])<<8) |
                 (static_cast<uint32_t>(data[off+2])<<16) |
                 (static_cast<uint32_t>(data[off+3])<<24);
    off += 4; return v;
  };
  
  fromPlayerId = read32(off);
  toPlayerId = read32(off);
  return true;
}

// Codificar mensagem de whisper: [msgType:uint8][fromPlayerId:uint32][toPlayerId:uint32][msgLen:uint16][message:bytes]
inline std::vector<uint8_t> encodeWhisper(uint32_t fromPlayerId, uint32_t toPlayerId, const std::string& message) {
  std::vector<uint8_t> out;
  out.reserve(1 + 4 + 4 + 2 + message.size());
  
  out.push_back(static_cast<uint8_t>(MovementMsgType::WhisperMessage));
  
  auto write32 = [&out](uint32_t v){
    out.push_back(static_cast<uint8_t>(v & 0xFF));
    out.push_back(static_cast<uint8_t>((v >> 8) & 0xFF));
    out.push_back(static_cast<uint8_t>((v >> 16) & 0xFF));
    out.push_back(static_cast<uint8_t>((v >> 24) & 0xFF));
  };
  
  auto write16 = [&out](uint16_t v){
    out.push_back(static_cast<uint8_t>(v & 0xFF));
    out.push_back(static_cast<uint8_t>((v >> 8) & 0xFF));
  };
  
  write32(fromPlayerId);
  write32(toPlayerId);
  write16(static_cast<uint16_t>(message.size()));
  out.insert(out.end(), message.begin(), message.end());
  
  return out;
}

// Chat (cliente -> servidor): [msgType][fromPlayerId:4][msgLen:2][message:utf8]
inline std::vector<uint8_t> encodeChatClientMessage(MovementMsgType msgType, uint32_t fromPlayerId, const std::string& message) {
  std::vector<uint8_t> out;
  out.reserve(1 + 4 + 2 + message.size());
  out.push_back(static_cast<uint8_t>(msgType));
  auto write32 = [&out](uint32_t v) {
    out.push_back(static_cast<uint8_t>(v & 0xFF));
    out.push_back(static_cast<uint8_t>((v >> 8) & 0xFF));
    out.push_back(static_cast<uint8_t>((v >> 16) & 0xFF));
    out.push_back(static_cast<uint8_t>((v >> 24) & 0xFF));
  };
  auto write16 = [&out](uint16_t v) {
    out.push_back(static_cast<uint8_t>(v & 0xFF));
    out.push_back(static_cast<uint8_t>((v >> 8) & 0xFF));
  };
  write32(fromPlayerId);
  write16(static_cast<uint16_t>(message.size()));
  out.insert(out.end(), message.begin(), message.end());
  return out;
}

inline bool decodeChatClientMessage(const std::vector<uint8_t>& data, uint32_t& fromPlayerId, std::string& message) {
  if (data.size() < 7) return false;
  size_t off = 1;
  auto read32 = [&data](size_t& o)->uint32_t{
    uint32_t v = static_cast<uint32_t>(data[o]) |
                 (static_cast<uint32_t>(data[o+1])<<8) |
                 (static_cast<uint32_t>(data[o+2])<<16) |
                 (static_cast<uint32_t>(data[o+3])<<24);
    o += 4;
    return v;
  };
  auto read16 = [&data](size_t& o)->uint16_t{
    uint16_t v = static_cast<uint16_t>(data[o]) |
                 (static_cast<uint16_t>(data[o+1])<<8);
    o += 2;
    return v;
  };
  fromPlayerId = read32(off);
  uint16_t msgLen = read16(off);
  if (data.size() < off + msgLen) return false;
  message.assign(reinterpret_cast<const char*>(data.data() + off), msgLen);
  return true;
}

// Chat recebido (servidor -> cliente): [msgType][fromPlayerId:4][nameLen:2][name:utf8][msgLen:2][msg:utf8]
inline std::vector<uint8_t> encodeChatReceived(MovementMsgType msgType, uint32_t fromPlayerId,
                                                const std::string& fromPlayerName, const std::string& message) {
  std::vector<uint8_t> out;
  out.reserve(1 + 4 + 2 + fromPlayerName.size() + 2 + message.size());
  out.push_back(static_cast<uint8_t>(msgType));
  auto write32 = [&out](uint32_t v){
    out.push_back(static_cast<uint8_t>(v & 0xFF));
    out.push_back(static_cast<uint8_t>((v >> 8) & 0xFF));
    out.push_back(static_cast<uint8_t>((v >> 16) & 0xFF));
    out.push_back(static_cast<uint8_t>((v >> 24) & 0xFF));
  };
  auto write16 = [&out](uint16_t v){
    out.push_back(static_cast<uint8_t>(v & 0xFF));
    out.push_back(static_cast<uint8_t>((v >> 8) & 0xFF));
  };
  write32(fromPlayerId);
  write16(static_cast<uint16_t>(fromPlayerName.size()));
  out.insert(out.end(), fromPlayerName.begin(), fromPlayerName.end());
  write16(static_cast<uint16_t>(message.size()));
  out.insert(out.end(), message.begin(), message.end());
  return out;
}

// System broadcast toast (73): [msgType][severity:u8][durationMs:u16 LE][nameLen:u16][name][msgLen:u16][msg]
inline std::vector<uint8_t> encodeSystemBroadcast(uint8_t severity, uint16_t durationMs,
                                                   const std::string& fromName,
                                                   const std::string& message) {
  std::vector<uint8_t> out;
  out.reserve(1 + 1 + 2 + 2 + fromName.size() + 2 + message.size());
  out.push_back(static_cast<uint8_t>(MovementMsgType::SystemBroadcast));
  out.push_back(severity);
  out.push_back(static_cast<uint8_t>(durationMs & 0xFF));
  out.push_back(static_cast<uint8_t>((durationMs >> 8) & 0xFF));
  auto write16 = [&out](uint16_t v) {
    out.push_back(static_cast<uint8_t>(v & 0xFF));
    out.push_back(static_cast<uint8_t>((v >> 8) & 0xFF));
  };
  write16(static_cast<uint16_t>(fromName.size()));
  out.insert(out.end(), fromName.begin(), fromName.end());
  write16(static_cast<uint16_t>(message.size()));
  out.insert(out.end(), message.begin(), message.end());
  return out;
}

inline bool decodeSystemBroadcast(const std::vector<uint8_t>& data, uint8_t& severity,
                                  uint16_t& durationMs, std::string& fromName,
                                  std::string& message) {
  if (data.size() < 6) return false;
  size_t off = 1;
  severity = data[off++];
  durationMs = static_cast<uint16_t>(data[off] | (static_cast<uint16_t>(data[off + 1]) << 8));
  off += 2;
  if (off + 2 > data.size()) return false;
  uint16_t nameLen = static_cast<uint16_t>(data[off] | (static_cast<uint16_t>(data[off + 1]) << 8));
  off += 2;
  if (off + nameLen + 2 > data.size()) return false;
  fromName.assign(reinterpret_cast<const char*>(data.data() + off), nameLen);
  off += nameLen;
  uint16_t msgLen = static_cast<uint16_t>(data[off] | (static_cast<uint16_t>(data[off + 1]) << 8));
  off += 2;
  if (off + msgLen > data.size()) return false;
  message.assign(reinterpret_cast<const char*>(data.data() + off), msgLen);
  return true;
}

// Mail notify (74): [msgType][mailId:u32 LE][fromLen:u16][from][subjLen:u16][subject]
inline std::vector<uint8_t> encodeMailNotify(uint32_t mailId, const std::string& fromName,
                                              const std::string& subject) {
  std::vector<uint8_t> out;
  out.reserve(1 + 4 + 2 + fromName.size() + 2 + subject.size());
  out.push_back(static_cast<uint8_t>(MovementMsgType::MailNotify));
  auto write32 = [&out](uint32_t v) {
    out.push_back(static_cast<uint8_t>(v & 0xFF));
    out.push_back(static_cast<uint8_t>((v >> 8) & 0xFF));
    out.push_back(static_cast<uint8_t>((v >> 16) & 0xFF));
    out.push_back(static_cast<uint8_t>((v >> 24) & 0xFF));
  };
  auto write16 = [&out](uint16_t v) {
    out.push_back(static_cast<uint8_t>(v & 0xFF));
    out.push_back(static_cast<uint8_t>((v >> 8) & 0xFF));
  };
  write32(mailId);
  write16(static_cast<uint16_t>(fromName.size()));
  out.insert(out.end(), fromName.begin(), fromName.end());
  write16(static_cast<uint16_t>(subject.size()));
  out.insert(out.end(), subject.begin(), subject.end());
  return out;
}

inline bool decodeMailNotify(const std::vector<uint8_t>& data, uint32_t& mailId,
                             std::string& fromName, std::string& subject) {
  if (data.size() < 7) return false;
  size_t off = 1;
  mailId = static_cast<uint32_t>(data[off]) |
           (static_cast<uint32_t>(data[off + 1]) << 8) |
           (static_cast<uint32_t>(data[off + 2]) << 16) |
           (static_cast<uint32_t>(data[off + 3]) << 24);
  off += 4;
  if (off + 2 > data.size()) return false;
  uint16_t fromLen = static_cast<uint16_t>(data[off] | (static_cast<uint16_t>(data[off + 1]) << 8));
  off += 2;
  if (off + fromLen + 2 > data.size()) return false;
  fromName.assign(reinterpret_cast<const char*>(data.data() + off), fromLen);
  off += fromLen;
  uint16_t subjLen = static_cast<uint16_t>(data[off] | (static_cast<uint16_t>(data[off + 1]) << 8));
  off += 2;
  if (off + subjLen > data.size()) return false;
  subject.assign(reinterpret_cast<const char*>(data.data() + off), subjLen);
  return true;
}

inline bool decodeChatReceived(const std::vector<uint8_t>& data, uint32_t& fromPlayerId,
                               std::string& fromPlayerName, std::string& message) {
  if (data.size() < 9) return false;
  size_t off = 1;
  auto read32 = [&data](size_t& o)->uint32_t{
    uint32_t v = static_cast<uint32_t>(data[o]) |
                 (static_cast<uint32_t>(data[o+1])<<8) |
                 (static_cast<uint32_t>(data[o+2])<<16) |
                 (static_cast<uint32_t>(data[o+3])<<24);
    o += 4;
    return v;
  };
  auto read16 = [&data](size_t& o)->uint16_t{
    uint16_t v = static_cast<uint16_t>(data[o]) |
                 (static_cast<uint16_t>(data[o+1])<<8);
    o += 2;
    return v;
  };
  fromPlayerId = read32(off);
  uint16_t nameLen = read16(off);
  if (data.size() < off + nameLen + 2) return false;
  fromPlayerName.assign(reinterpret_cast<const char*>(data.data() + off), nameLen);
  off += nameLen;
  uint16_t msgLen = read16(off);
  if (data.size() < off + msgLen) return false;
  message.assign(reinterpret_cast<const char*>(data.data() + off), msgLen);
  return true;
}

// Erro de chat (servidor -> cliente): [msgType][errorCode:2][msgLen:2][error:utf8]
inline std::vector<uint8_t> encodeChatServerError(ChatErrorCode errorCode, const std::string& errorMessage) {
  std::vector<uint8_t> out;
  out.reserve(1 + 2 + 2 + errorMessage.size());
  out.push_back(static_cast<uint8_t>(MovementMsgType::ChatServerError));
  uint16_t code = static_cast<uint16_t>(errorCode);
  out.push_back(static_cast<uint8_t>(code & 0xFF));
  out.push_back(static_cast<uint8_t>((code >> 8) & 0xFF));
  uint16_t msgLen = static_cast<uint16_t>(errorMessage.size());
  out.push_back(static_cast<uint8_t>(msgLen & 0xFF));
  out.push_back(static_cast<uint8_t>((msgLen >> 8) & 0xFF));
  out.insert(out.end(), errorMessage.begin(), errorMessage.end());
  return out;
}

inline bool decodeChatServerError(const std::vector<uint8_t>& data, ChatErrorCode& errorCode, std::string& errorMessage) {
  if (data.size() < 5) return false;
  uint16_t code = static_cast<uint16_t>(data[1]) | (static_cast<uint16_t>(data[2]) << 8);
  uint16_t msgLen = static_cast<uint16_t>(data[3]) | (static_cast<uint16_t>(data[4]) << 8);
  if (data.size() < 5 + msgLen) return false;
  errorCode = static_cast<ChatErrorCode>(code);
  errorMessage.assign(reinterpret_cast<const char*>(data.data() + 5), msgLen);
  return true;
}

// Decodificar mensagem de whisper
inline bool decodeWhisper(const std::vector<uint8_t>& data, uint32_t& fromPlayerId, uint32_t& toPlayerId, std::string& message) {
  if (data.size() < 11) return false; // Mínimo: msgType(1) + fromId(4) + toId(4) + msgLen(2)
  
  size_t off = 1;
  
  auto read32 = [&data](size_t& off)->uint32_t{
    uint32_t v = static_cast<uint32_t>(data[off]) |
                 (static_cast<uint32_t>(data[off+1])<<8) |
                 (static_cast<uint32_t>(data[off+2])<<16) |
                 (static_cast<uint32_t>(data[off+3])<<24);
    off += 4; return v;
  };
  
  auto read16 = [&data](size_t& off)->uint16_t{
    uint16_t v = static_cast<uint16_t>(data[off]) |
                 (static_cast<uint16_t>(data[off+1])<<8);
    off += 2; return v;
  };
  
  fromPlayerId = read32(off);
  toPlayerId = read32(off);
  uint16_t msgLen = read16(off);
  
  if (data.size() < off + msgLen) return false;
  
  message.assign(reinterpret_cast<const char*>(data.data() + off), msgLen);
  return true;
}

// Codificar resposta de convite/solicitação: [msgType:uint8][requestId:uint32][accepted:uint8]
inline std::vector<uint8_t> encodeSocialResponse(MovementMsgType responseType, uint32_t requestId, bool accepted) {
  std::vector<uint8_t> out;
  out.reserve(6);
  out.push_back(static_cast<uint8_t>(responseType));
  
  auto write32 = [&out](uint32_t v){
    out.push_back(static_cast<uint8_t>(v & 0xFF));
    out.push_back(static_cast<uint8_t>((v >> 8) & 0xFF));
    out.push_back(static_cast<uint8_t>((v >> 16) & 0xFF));
    out.push_back(static_cast<uint8_t>((v >> 24) & 0xFF));
  };
  
  write32(requestId);
  out.push_back(accepted ? 1u : 0u);
  return out;
}

// Decodificar resposta de convite/solicitação
inline bool decodeSocialResponse(const std::vector<uint8_t>& data, uint32_t& requestId, bool& accepted) {
  if (data.size() < 6) return false;
  size_t off = 1;
  
  auto read32 = [&data](size_t& off)->uint32_t{
    uint32_t v = static_cast<uint32_t>(data[off]) |
                 (static_cast<uint32_t>(data[off+1])<<8) |
                 (static_cast<uint32_t>(data[off+2])<<16) |
                 (static_cast<uint32_t>(data[off+3])<<24);
    off += 4; return v;
  };
  
  requestId = read32(off);
  accepted = (data[off] != 0);
  return true;
}

// Limite do nome do remetente nos pedidos sociais (11/21/31), em bytes UTF-8.
constexpr size_t kSocialSenderNameMaxBytes = 32;

// Campo trailing dos pedidos sociais: [nameLen:u16 LE][name:utf8]. Corta no limite sem partir
// um caractere UTF-8 no meio. Cliente antigo ignora os bytes a mais (frame continua válido).
inline void appendSocialSenderName(std::vector<uint8_t>& out, const std::string& name) {
  size_t len = name.size() < kSocialSenderNameMaxBytes ? name.size() : kSocialSenderNameMaxBytes;
  while (len > 0 && len < name.size() && (static_cast<uint8_t>(name[len]) & 0xC0) == 0x80) {
    --len;
  }
  out.push_back(static_cast<uint8_t>(len & 0xFF));
  out.push_back(static_cast<uint8_t>((len >> 8) & 0xFF));
  out.insert(out.end(), name.begin(), name.begin() + static_cast<std::ptrdiff_t>(len));
}

// Codificar mensagens de recebimento (servidor -> cliente)
// PartyInviteReceived (11): [msgType][fromId:4][toId:4][partyId:4][nameLen:2][name:utf8] (nome trailing)
inline std::vector<uint8_t> encodePartyInviteReceived(uint32_t fromPlayerId, uint32_t toPlayerId, uint32_t partyId,
  const std::string& fromPlayerName = std::string()) {
  std::vector<uint8_t> out;
  out.reserve(15 + kSocialSenderNameMaxBytes);
  out.push_back(static_cast<uint8_t>(MovementMsgType::PartyInviteReceived));
  
  auto write32 = [&out](uint32_t v){
    out.push_back(static_cast<uint8_t>(v & 0xFF));
    out.push_back(static_cast<uint8_t>((v >> 8) & 0xFF));
    out.push_back(static_cast<uint8_t>((v >> 16) & 0xFF));
    out.push_back(static_cast<uint8_t>((v >> 24) & 0xFF));
  };
  
  write32(fromPlayerId);
  write32(toPlayerId);
  write32(partyId);
  appendSocialSenderName(out, fromPlayerName);
  return out;
}

// TradeRequestReceived (21): [msgType][fromId:4][toId:4][nameLen:2][name:utf8] (nome trailing)
inline std::vector<uint8_t> encodeTradeRequestReceived(uint32_t fromPlayerId, uint32_t toPlayerId,
  const std::string& fromPlayerName = std::string()) {
  std::vector<uint8_t> out;
  out.reserve(11 + kSocialSenderNameMaxBytes);
  out.push_back(static_cast<uint8_t>(MovementMsgType::TradeRequestReceived));
  
  auto write32 = [&out](uint32_t v){
    out.push_back(static_cast<uint8_t>(v & 0xFF));
    out.push_back(static_cast<uint8_t>((v >> 8) & 0xFF));
    out.push_back(static_cast<uint8_t>((v >> 16) & 0xFF));
    out.push_back(static_cast<uint8_t>((v >> 24) & 0xFF));
  };
  
  write32(fromPlayerId);
  write32(toPlayerId);
  appendSocialSenderName(out, fromPlayerName);
  return out;
}

// Cliente -> Servidor: Notificar troca aceita (após HTTP)
// [msgType:25][tradeSessionId:uint32][player1Id:uint32][player2Id:uint32]
inline std::vector<uint8_t> encodeTradeStartedNotify(uint32_t tradeSessionId, uint32_t player1Id, uint32_t player2Id) {
  std::vector<uint8_t> out;
  out.reserve(13);
  out.push_back(static_cast<uint8_t>(MovementMsgType::TradeStartedNotify));
  auto write32 = [&out](uint32_t v){
    out.push_back(static_cast<uint8_t>(v & 0xFF));
    out.push_back(static_cast<uint8_t>((v >> 8) & 0xFF));
    out.push_back(static_cast<uint8_t>((v >> 16) & 0xFF));
    out.push_back(static_cast<uint8_t>((v >> 24) & 0xFF));
  };
  write32(tradeSessionId);
  write32(player1Id);
  write32(player2Id);
  return out;
}

// Servidor -> Clientes: Troca iniciada
// [msgType:23][tradeSessionId:uint32][player1Id:uint32][player2Id:uint32]
inline std::vector<uint8_t> encodeTradeStarted(uint32_t tradeSessionId, uint32_t player1Id, uint32_t player2Id) {
  std::vector<uint8_t> out;
  out.reserve(13);
  out.push_back(static_cast<uint8_t>(MovementMsgType::TradeStarted));
  auto write32 = [&out](uint32_t v){
    out.push_back(static_cast<uint8_t>(v & 0xFF));
    out.push_back(static_cast<uint8_t>((v >> 8) & 0xFF));
    out.push_back(static_cast<uint8_t>((v >> 16) & 0xFF));
    out.push_back(static_cast<uint8_t>((v >> 24) & 0xFF));
  };
  write32(tradeSessionId);
  write32(player1Id);
  write32(player2Id);
  return out;
}

// Decodificar TradeStartedNotify (cliente -> servidor)
inline bool decodeTradeStartedNotify(const std::vector<uint8_t>& data, uint32_t& tradeSessionId, uint32_t& player1Id, uint32_t& player2Id) {
  if (data.size() < 13) return false;
  size_t off = 1;
  auto read32 = [&data](size_t& o)->uint32_t{
    uint32_t v = static_cast<uint32_t>(data[o]) |
                 (static_cast<uint32_t>(data[o+1])<<8) |
                 (static_cast<uint32_t>(data[o+2])<<16) |
                 (static_cast<uint32_t>(data[o+3])<<24);
    o += 4; return v;
  };
  tradeSessionId = read32(off);
  player1Id = read32(off);
  player2Id = read32(off);
  return true;
}

// Decodificar TradeStarted (servidor -> cliente)
inline bool decodeTradeStarted(const std::vector<uint8_t>& data, uint32_t& tradeSessionId, uint32_t& player1Id, uint32_t& player2Id) {
  if (data.size() < 13) return false;
  size_t off = 1;
  auto read32 = [&data](size_t& o)->uint32_t{
    uint32_t v = static_cast<uint32_t>(data[o]) |
                 (static_cast<uint32_t>(data[o+1])<<8) |
                 (static_cast<uint32_t>(data[o+2])<<16) |
                 (static_cast<uint32_t>(data[o+3])<<24);
    o += 4; return v;
  };
  tradeSessionId = read32(off);
  player1Id = read32(off);
  player2Id = read32(off);
  return true;
}

// FriendRequestReceived (31): [msgType][fromId:4][toId:4][nameLen:2][name:utf8] (nome trailing)
inline std::vector<uint8_t> encodeFriendRequestReceived(uint32_t fromPlayerId, uint32_t toPlayerId,
  const std::string& fromPlayerName = std::string()) {
  std::vector<uint8_t> out;
  out.reserve(11 + kSocialSenderNameMaxBytes);
  out.push_back(static_cast<uint8_t>(MovementMsgType::FriendRequestReceived));
  
  auto write32 = [&out](uint32_t v){
    out.push_back(static_cast<uint8_t>(v & 0xFF));
    out.push_back(static_cast<uint8_t>((v >> 8) & 0xFF));
    out.push_back(static_cast<uint8_t>((v >> 16) & 0xFF));
    out.push_back(static_cast<uint8_t>((v >> 24) & 0xFF));
  };
  
  write32(fromPlayerId);
  write32(toPlayerId);
  appendSocialSenderName(out, fromPlayerName);
  return out;
}

// WhisperReceived: [msgType=41][fromId:4][toId:4][nameLen:2][name:UTF-8][msgLen:2][message:UTF-8]
inline std::vector<uint8_t> encodeWhisperReceived(uint32_t fromPlayerId, uint32_t toPlayerId,
  const std::string& fromPlayerName, const std::string& message) {
  std::vector<uint8_t> out;
  out.reserve(1 + 4 + 4 + 2 + fromPlayerName.size() + 2 + message.size());
  
  out.push_back(static_cast<uint8_t>(MovementMsgType::WhisperReceived));
  
  auto write32 = [&out](uint32_t v){
    out.push_back(static_cast<uint8_t>(v & 0xFF));
    out.push_back(static_cast<uint8_t>((v >> 8) & 0xFF));
    out.push_back(static_cast<uint8_t>((v >> 16) & 0xFF));
    out.push_back(static_cast<uint8_t>((v >> 24) & 0xFF));
  };
  
  auto write16 = [&out](uint16_t v){
    out.push_back(static_cast<uint8_t>(v & 0xFF));
    out.push_back(static_cast<uint8_t>((v >> 8) & 0xFF));
  };
  
  write32(fromPlayerId);
  write32(toPlayerId);
  write16(static_cast<uint16_t>(fromPlayerName.size()));
  out.insert(out.end(), fromPlayerName.begin(), fromPlayerName.end());
  write16(static_cast<uint16_t>(message.size()));
  out.insert(out.end(), message.begin(), message.end());
  
  return out;
}

// Cliente -> Servidor: Notificar aceite de grupo (após HTTP)
inline std::vector<uint8_t> encodePartyAcceptNotify(uint32_t partyId) {
  std::vector<uint8_t> out;
  out.reserve(5);
  out.push_back(static_cast<uint8_t>(MovementMsgType::PartyAcceptNotify));
  auto write32 = [&out](uint32_t v){
    out.push_back(static_cast<uint8_t>(v & 0xFF));
    out.push_back(static_cast<uint8_t>((v >> 8) & 0xFF));
    out.push_back(static_cast<uint8_t>((v >> 16) & 0xFF));
    out.push_back(static_cast<uint8_t>((v >> 24) & 0xFF));
  };
  write32(partyId);
  return out;
}

inline bool decodePartyAcceptNotify(const std::vector<uint8_t>& data, uint32_t& partyId) {
  if (data.size() < 5) return false;
  partyId = static_cast<uint32_t>(data[1]) | (static_cast<uint32_t>(data[2]) << 8) |
            (static_cast<uint32_t>(data[3]) << 16) | (static_cast<uint32_t>(data[4]) << 24);
  return true;
}

// Servidor -> Clientes: Membro entrou no grupo (broadcast para todos refrescarem)
inline std::vector<uint8_t> encodePartyMemberJoined(uint32_t partyId) {
  std::vector<uint8_t> out;
  out.reserve(5);
  out.push_back(static_cast<uint8_t>(MovementMsgType::PartyMemberJoined));
  auto write32 = [&out](uint32_t v){
    out.push_back(static_cast<uint8_t>(v & 0xFF));
    out.push_back(static_cast<uint8_t>((v >> 8) & 0xFF));
    out.push_back(static_cast<uint8_t>((v >> 16) & 0xFF));
    out.push_back(static_cast<uint8_t>((v >> 24) & 0xFF));
  };
  write32(partyId);
  return out;
}

inline bool decodePartyMemberJoined(const std::vector<uint8_t>& data, uint32_t& partyId) {
  if (data.size() < 5) return false;
  partyId = static_cast<uint32_t>(data[1]) | (static_cast<uint32_t>(data[2]) << 8) |
            (static_cast<uint32_t>(data[3]) << 16) | (static_cast<uint32_t>(data[4]) << 24);
  return true;
}

// Servidor -> Clientes: Membro saiu (broadcast para refrescarem)
inline std::vector<uint8_t> encodePartyMemberLeft(uint32_t partyId) {
  std::vector<uint8_t> out;
  out.reserve(5);
  out.push_back(static_cast<uint8_t>(MovementMsgType::PartyMemberLeft));
  auto write32 = [&out](uint32_t v){
    out.push_back(static_cast<uint8_t>(v & 0xFF));
    out.push_back(static_cast<uint8_t>((v >> 8) & 0xFF));
    out.push_back(static_cast<uint8_t>((v >> 16) & 0xFF));
    out.push_back(static_cast<uint8_t>((v >> 24) & 0xFF));
  };
  write32(partyId);
  return out;
}

inline bool decodePartyMemberLeft(const std::vector<uint8_t>& data, uint32_t& partyId) {
  if (data.size() < 5) return false;
  partyId = static_cast<uint32_t>(data[1]) | (static_cast<uint32_t>(data[2]) << 8) |
            (static_cast<uint32_t>(data[3]) << 16) | (static_cast<uint32_t>(data[4]) << 24);
  return true;
}

// PartyStatsRefresh e PartyMemberLeftNotify usam mesmo formato [msgType][partyId]
inline std::vector<uint8_t> encodePartyStatsRefresh(uint32_t partyId) {
  std::vector<uint8_t> out;
  out.reserve(5);
  out.push_back(static_cast<uint8_t>(MovementMsgType::PartyStatsRefresh));
  auto write32 = [&out](uint32_t v){
    out.push_back(static_cast<uint8_t>(v & 0xFF));
    out.push_back(static_cast<uint8_t>((v >> 8) & 0xFF));
    out.push_back(static_cast<uint8_t>((v >> 16) & 0xFF));
    out.push_back(static_cast<uint8_t>((v >> 24) & 0xFF));
  };
  write32(partyId);
  return out;
}

inline bool decodePartyStatsRefresh(const std::vector<uint8_t>& data, uint32_t& partyId) {
  if (data.size() < 5) return false;
  partyId = static_cast<uint32_t>(data[1]) | (static_cast<uint32_t>(data[2]) << 8) |
            (static_cast<uint32_t>(data[3]) << 16) | (static_cast<uint32_t>(data[4]) << 24);
  return true;
}

inline bool decodePartyMemberLeftNotify(const std::vector<uint8_t>& data, uint32_t& partyId) {
  return decodePartyStatsRefresh(data, partyId);  // mesmo formato
}

// Loja pessoal: [msgType][sellerId:4][shopId:4][nameLen:2 LE][name UTF-8]
inline std::vector<uint8_t> encodePersonalShopOpenPayload(MovementMsgType msgType, uint32_t sellerId,
                                                          uint32_t shopId, const std::string& shopNameUtf8) {
  std::vector<uint8_t> out;
  const size_t maxNameBytes = 256;
  size_t nb = shopNameUtf8.size();
  if (nb > maxNameBytes) nb = maxNameBytes;
  uint16_t nameLen = static_cast<uint16_t>(nb);
  out.reserve(1 + 4 + 4 + 2 + nb);
  out.push_back(static_cast<uint8_t>(msgType));
  auto write32 = [&out](uint32_t v) {
    out.push_back(static_cast<uint8_t>(v & 0xFF));
    out.push_back(static_cast<uint8_t>((v >> 8) & 0xFF));
    out.push_back(static_cast<uint8_t>((v >> 16) & 0xFF));
    out.push_back(static_cast<uint8_t>((v >> 24) & 0xFF));
  };
  write32(sellerId);
  write32(shopId);
  out.push_back(static_cast<uint8_t>(nameLen & 0xFF));
  out.push_back(static_cast<uint8_t>((nameLen >> 8) & 0xFF));
  for (uint16_t i = 0; i < nameLen; ++i) {
    out.push_back(static_cast<uint8_t>(shopNameUtf8[i]));
  }
  return out;
}

inline std::vector<uint8_t> encodePersonalShopOpenNotify(uint32_t sellerId, uint32_t shopId,
                                                         const std::string& shopNameUtf8) {
  return encodePersonalShopOpenPayload(MovementMsgType::PersonalShopOpenNotify, sellerId, shopId, shopNameUtf8);
}

inline std::vector<uint8_t> encodePersonalShopOpened(uint32_t sellerId, uint32_t shopId,
                                                     const std::string& shopNameUtf8) {
  return encodePersonalShopOpenPayload(MovementMsgType::PersonalShopOpened, sellerId, shopId, shopNameUtf8);
}

inline bool decodePersonalShopOpenPayload(const std::vector<uint8_t>& data, uint32_t& sellerId, uint32_t& shopId,
                                          std::string& shopNameUtf8) {
  if (data.size() < 1 + 4 + 4 + 2) return false;
  size_t off = 1;
  auto read32 = [&data](size_t& o) -> uint32_t {
    uint32_t v = static_cast<uint32_t>(data[o]) | (static_cast<uint32_t>(data[o + 1]) << 8) |
                 (static_cast<uint32_t>(data[o + 2]) << 16) | (static_cast<uint32_t>(data[o + 3]) << 24);
    o += 4;
    return v;
  };
  sellerId = read32(off);
  shopId = read32(off);
  uint16_t nameLen = static_cast<uint16_t>(data[off]) | (static_cast<uint16_t>(data[off + 1]) << 8);
  off += 2;
  if (data.size() < off + nameLen) return false;
  shopNameUtf8.assign(reinterpret_cast<const char*>(data.data() + off), nameLen);
  return true;
}

// [msgType][sellerId:4][shopId:4]
inline std::vector<uint8_t> encodePersonalShopCloseNotify(uint32_t sellerId, uint32_t shopId) {
  std::vector<uint8_t> out;
  out.reserve(9);
  out.push_back(static_cast<uint8_t>(MovementMsgType::PersonalShopCloseNotify));
  auto write32 = [&out](uint32_t v) {
    out.push_back(static_cast<uint8_t>(v & 0xFF));
    out.push_back(static_cast<uint8_t>((v >> 8) & 0xFF));
    out.push_back(static_cast<uint8_t>((v >> 16) & 0xFF));
    out.push_back(static_cast<uint8_t>((v >> 24) & 0xFF));
  };
  write32(sellerId);
  write32(shopId);
  return out;
}

inline std::vector<uint8_t> encodePersonalShopClosed(uint32_t sellerId, uint32_t shopId) {
  std::vector<uint8_t> out;
  out.reserve(9);
  out.push_back(static_cast<uint8_t>(MovementMsgType::PersonalShopClosed));
  auto write32 = [&out](uint32_t v) {
    out.push_back(static_cast<uint8_t>(v & 0xFF));
    out.push_back(static_cast<uint8_t>((v >> 8) & 0xFF));
    out.push_back(static_cast<uint8_t>((v >> 16) & 0xFF));
    out.push_back(static_cast<uint8_t>((v >> 24) & 0xFF));
  };
  write32(sellerId);
  write32(shopId);
  return out;
}

inline bool decodePersonalShopClosePayload(const std::vector<uint8_t>& data, uint32_t& sellerId, uint32_t& shopId) {
  if (data.size() < 9) return false;
  size_t off = 1;
  sellerId = static_cast<uint32_t>(data[off]) | (static_cast<uint32_t>(data[off + 1]) << 8) |
             (static_cast<uint32_t>(data[off + 2]) << 16) | (static_cast<uint32_t>(data[off + 3]) << 24);
  off += 4;
  shopId = static_cast<uint32_t>(data[off]) | (static_cast<uint32_t>(data[off + 1]) << 8) |
           (static_cast<uint32_t>(data[off + 2]) << 16) | (static_cast<uint32_t>(data[off + 3]) << 24);
  return true;
}

// [64][buyerId:4][sellerId:4][shopId:4][listingId:4]
inline std::vector<uint8_t> encodePersonalShopListingSoldNotify(uint32_t buyerId, uint32_t sellerId, uint32_t shopId,
                                                                uint32_t listingId) {
  std::vector<uint8_t> out;
  out.reserve(17);
  out.push_back(static_cast<uint8_t>(MovementMsgType::PersonalShopListingSoldNotify));
  auto write32 = [&out](uint32_t v) {
    out.push_back(static_cast<uint8_t>(v & 0xFF));
    out.push_back(static_cast<uint8_t>((v >> 8) & 0xFF));
    out.push_back(static_cast<uint8_t>((v >> 16) & 0xFF));
    out.push_back(static_cast<uint8_t>((v >> 24) & 0xFF));
  };
  write32(buyerId);
  write32(sellerId);
  write32(shopId);
  write32(listingId);
  return out;
}

inline bool decodePersonalShopListingSoldNotify(const std::vector<uint8_t>& data, uint32_t& buyerId, uint32_t& sellerId,
                                                uint32_t& shopId, uint32_t& listingId) {
  if (data.size() < 17) return false;
  size_t off = 1;
  auto read32 = [&data](size_t& o) -> uint32_t {
    uint32_t v = static_cast<uint32_t>(data[o]) | (static_cast<uint32_t>(data[o + 1]) << 8) |
                 (static_cast<uint32_t>(data[o + 2]) << 16) | (static_cast<uint32_t>(data[o + 3]) << 24);
    o += 4;
    return v;
  };
  buyerId = read32(off);
  sellerId = read32(off);
  shopId = read32(off);
  listingId = read32(off);
  return true;
}

// [65][sellerId:4][shopId:4][listingId:4]
inline std::vector<uint8_t> encodePersonalShopListingsChanged(uint32_t sellerId, uint32_t shopId, uint32_t listingId) {
  std::vector<uint8_t> out;
  out.reserve(13);
  out.push_back(static_cast<uint8_t>(MovementMsgType::PersonalShopListingsChanged));
  auto write32 = [&out](uint32_t v) {
    out.push_back(static_cast<uint8_t>(v & 0xFF));
    out.push_back(static_cast<uint8_t>((v >> 8) & 0xFF));
    out.push_back(static_cast<uint8_t>((v >> 16) & 0xFF));
    out.push_back(static_cast<uint8_t>((v >> 24) & 0xFF));
  };
  write32(sellerId);
  write32(shopId);
  write32(listingId);
  return out;
}

inline bool decodePersonalShopListingsChanged(const std::vector<uint8_t>& data, uint32_t& sellerId, uint32_t& shopId,
                                              uint32_t& listingId) {
  if (data.size() < 13) return false;
  size_t off = 1;
  sellerId = static_cast<uint32_t>(data[off]) | (static_cast<uint32_t>(data[off + 1]) << 8) |
             (static_cast<uint32_t>(data[off + 2]) << 16) | (static_cast<uint32_t>(data[off + 3]) << 24);
  off += 4;
  shopId = static_cast<uint32_t>(data[off]) | (static_cast<uint32_t>(data[off + 1]) << 8) |
           (static_cast<uint32_t>(data[off + 2]) << 16) | (static_cast<uint32_t>(data[off + 3]) << 24);
  off += 4;
  listingId = static_cast<uint32_t>(data[off]) | (static_cast<uint32_t>(data[off + 1]) << 8) |
              (static_cast<uint32_t>(data[off + 2]) << 16) | (static_cast<uint32_t>(data[off + 3]) << 24);
  return true;
}

// Remote buff: [msgType][playerId:4][action:1][buffKeyLen:2 LE][buffKey][bonusValue:4 LE][expiresAtMs:8 LE]
// [durationMs:4 LE][itemTemplateId:4 LE][itemNameLen:2 LE][itemName][iconPathLen:2 LE][iconPath]
inline void appendStringField(std::vector<uint8_t>& out, const std::string& s, size_t maxBytes = 128) {
  size_t nb = s.size();
  if (nb > maxBytes) nb = maxBytes;
  const uint16_t len = static_cast<uint16_t>(nb);
  out.push_back(static_cast<uint8_t>(len & 0xFF));
  out.push_back(static_cast<uint8_t>((len >> 8) & 0xFF));
  for (uint16_t i = 0; i < len; ++i) {
    out.push_back(static_cast<uint8_t>(s[i]));
  }
}

inline bool readStringField(const std::vector<uint8_t>& data, size_t& off, std::string& out, size_t maxBytes = 128) {
  if (off + 2 > data.size()) return false;
  const uint16_t len = static_cast<uint16_t>(data[off]) | (static_cast<uint16_t>(data[off + 1]) << 8);
  off += 2;
  if (len > maxBytes || off + len > data.size()) return false;
  out.assign(reinterpret_cast<const char*>(&data[off]), len);
  off += len;
  return true;
}

inline std::vector<uint8_t> encodeRemoteBuffUpdate(MovementMsgType msgType, const RemoteBuffPayload& p) {
  std::vector<uint8_t> out;
  out.reserve(64);
  out.push_back(static_cast<uint8_t>(msgType));
  auto write32 = [&out](uint32_t v) {
    out.push_back(static_cast<uint8_t>(v & 0xFF));
    out.push_back(static_cast<uint8_t>((v >> 8) & 0xFF));
    out.push_back(static_cast<uint8_t>((v >> 16) & 0xFF));
    out.push_back(static_cast<uint8_t>((v >> 24) & 0xFF));
  };
  auto write64 = [&out](int64_t v) {
    for (int i = 0; i < 8; ++i) {
      out.push_back(static_cast<uint8_t>((v >> (i * 8)) & 0xFF));
    }
  };
  write32(p.playerId);
  out.push_back(p.action);
  appendStringField(out, p.buffKey, 64);
  write32(static_cast<uint32_t>(p.bonusValue));
  write64(p.expiresAtMs);
  write32(p.durationMs);
  write32(p.itemTemplateId);
  appendStringField(out, p.itemName, 64);
  appendStringField(out, p.iconPath, 128);
  return out;
}

inline bool decodeRemoteBuffUpdate(const std::vector<uint8_t>& data, RemoteBuffPayload& p) {
  if (data.size() < 1 + 4 + 1 + 2 + 4 + 8 + 4 + 4 + 2 + 2) return false;
  size_t off = 1;
  auto read32 = [&data](size_t& o) -> uint32_t {
    uint32_t v = static_cast<uint32_t>(data[o]) | (static_cast<uint32_t>(data[o + 1]) << 8) |
                 (static_cast<uint32_t>(data[o + 2]) << 16) | (static_cast<uint32_t>(data[o + 3]) << 24);
    o += 4;
    return v;
  };
  auto read64 = [&data](size_t& o) -> int64_t {
    int64_t v = 0;
    for (int i = 0; i < 8; ++i) {
      v |= static_cast<int64_t>(data[o + i]) << (i * 8);
    }
    o += 8;
    return v;
  };
  p.playerId = read32(off);
  if (off >= data.size()) return false;
  p.action = data[off++];
  if (!readStringField(data, off, p.buffKey, 64)) return false;
  p.bonusValue = static_cast<int32_t>(read32(off));
  p.expiresAtMs = read64(off);
  p.durationMs = read32(off);
  p.itemTemplateId = read32(off);
  if (!readStringField(data, off, p.itemName, 64)) return false;
  if (!readStringField(data, off, p.iconPath, 128)) return false;
  return true;
}

inline bool decodeBuffAppliedNotify(const std::vector<uint8_t>& data, RemoteBuffPayload& p) {
  if (data.empty() || static_cast<MovementMsgType>(data[0]) != MovementMsgType::BuffAppliedNotify) return false;
  return decodeRemoteBuffUpdate(data, p);
}

/** HP/MP em tempo real para party/AOI */
struct PlayerVitalsPayload {
  uint32_t playerId = 0;
  int32_t currentHealth = 0;
  int32_t maxHealth = 0;
  int32_t currentMana = 0;
  int32_t maxMana = 0;
  uint32_t sourcePlayerId = 0;
  uint8_t reason = 0;
  /** Opcional em ForeignVitalsNotify (88): delta de HP aplicado pelo PHP (ex.: -10). */
  int32_t deltaAppliedHealth = 0;
};

struct PlayerDeathPayload {
  uint32_t playerId = 0;
  uint32_t killerId = 0;
  uint8_t reason = 0;
};

struct PlayerRespawnPayload {
  uint32_t playerId = 0;
  float x = 0.0f;
  float y = 0.0f;
  float z = 0.0f;
  float yaw = 0.0f;
  int32_t currentHealth = 0;
  int32_t maxHealth = 0;
  int32_t currentMana = 0;
  int32_t maxMana = 0;
};

struct CombatEventPayload {
  uint32_t targetId = 0;
  uint32_t sourceId = 0;
  int32_t delta = 0;
  uint8_t reason = 0;
  uint8_t isCrit = 0;
  uint8_t isDouble = 0;
  /**
   * Trailing (F1, sensação de impacto): [impactShakeTenths:u8][hitStopMs:u8][impactFlags:u8].
   * Só vai no frame quando algum dos dois é > 0; frame antigo = 0. impactFlags bit0 = origem NPC.
   */
  uint8_t impactShakeTenths = 0;
  uint8_t hitStopMs = 0;
  uint8_t impactFlags = 0;
  /** Trailing A6 depois do impactFlags: [positionFlag:u8] 0 frente, 1 flanco, 2 costas. Só vai se > 0. */
  uint8_t positionFlag = 0;
};

struct DotTickPayload {
  uint32_t targetId = 0;
  uint64_t dotId = 0;
  int32_t delta = 0;
  uint8_t dotType = 0;
};

/** Efeito visual de consumível (poção HP/MP/buff) para floating text multiplayer */
struct ConsumableEffectPayload {
  uint32_t targetPlayerId = 0;
  uint32_t sourcePlayerId = 0;
  int32_t healthRestore = 0;
  int32_t manaRestore = 0;
  int32_t buffValue = 0;
  std::string buffKey;
};

inline std::vector<uint8_t> encodePlayerVitalsUpdate(MovementMsgType msgType, const PlayerVitalsPayload& p) {
  std::vector<uint8_t> data;
  data.reserve(26);
  data.push_back(static_cast<uint8_t>(msgType));
  auto writeI32 = [&data](int32_t v) {
    const uint32_t u = static_cast<uint32_t>(v);
    data.push_back(static_cast<uint8_t>(u & 0xFF));
    data.push_back(static_cast<uint8_t>((u >> 8) & 0xFF));
    data.push_back(static_cast<uint8_t>((u >> 16) & 0xFF));
    data.push_back(static_cast<uint8_t>((u >> 24) & 0xFF));
  };
  auto writeU32 = [&data](uint32_t v) {
    data.push_back(static_cast<uint8_t>(v & 0xFF));
    data.push_back(static_cast<uint8_t>((v >> 8) & 0xFF));
    data.push_back(static_cast<uint8_t>((v >> 16) & 0xFF));
    data.push_back(static_cast<uint8_t>((v >> 24) & 0xFF));
  };
  writeU32(p.playerId);
  writeI32(p.currentHealth);
  writeI32(p.maxHealth);
  writeI32(p.currentMana);
  writeI32(p.maxMana);
  writeU32(p.sourcePlayerId);
  data.push_back(p.reason);
  return data;
}

inline bool decodePlayerVitalsPayload(const std::vector<uint8_t>& data, PlayerVitalsPayload& p) {
  if (data.size() < 21) return false;
  p.sourcePlayerId = 0;
  p.reason = 0;
  size_t off = 1;
  auto readU32 = [&data, &off]() -> uint32_t {
    uint32_t v = static_cast<uint32_t>(data[off])
      | (static_cast<uint32_t>(data[off + 1]) << 8)
      | (static_cast<uint32_t>(data[off + 2]) << 16)
      | (static_cast<uint32_t>(data[off + 3]) << 24);
    off += 4;
    return v;
  };
  p.playerId = readU32();
  p.currentHealth = static_cast<int32_t>(readU32());
  p.maxHealth = static_cast<int32_t>(readU32());
  p.currentMana = static_cast<int32_t>(readU32());
  p.maxMana = static_cast<int32_t>(readU32());
  if (data.size() >= off + 5) {
    p.sourcePlayerId = readU32();
    p.reason = data[off];
    ++off;
  }
  return true;
}

inline std::vector<uint8_t> encodePlayerDeathNotify(const PlayerDeathPayload& p) {
  std::vector<uint8_t> data;
  data.reserve(10);
  data.push_back(static_cast<uint8_t>(MovementMsgType::PlayerDeathNotify));
  auto writeU32 = [&data](uint32_t v) {
    data.push_back(static_cast<uint8_t>(v & 0xFF));
    data.push_back(static_cast<uint8_t>((v >> 8) & 0xFF));
    data.push_back(static_cast<uint8_t>((v >> 16) & 0xFF));
    data.push_back(static_cast<uint8_t>((v >> 24) & 0xFF));
  };
  writeU32(p.playerId);
  writeU32(p.killerId);
  data.push_back(p.reason);
  return data;
}

inline bool decodePlayerDeathNotify(const std::vector<uint8_t>& data, PlayerDeathPayload& p) {
  if (data.size() < 10) return false;
  if (static_cast<MovementMsgType>(data[0]) != MovementMsgType::PlayerDeathNotify) return false;
  size_t off = 1;
  auto readU32 = [&data, &off]() -> uint32_t {
    uint32_t v = static_cast<uint32_t>(data[off])
      | (static_cast<uint32_t>(data[off + 1]) << 8)
      | (static_cast<uint32_t>(data[off + 2]) << 16)
      | (static_cast<uint32_t>(data[off + 3]) << 24);
    off += 4;
    return v;
  };
  p.playerId = readU32();
  p.killerId = readU32();
  p.reason = data[off];
  return true;
}

inline std::vector<uint8_t> encodeRespawnRequest(uint32_t playerId, uint32_t zoneId, const std::string& spawnKey) {
  std::vector<uint8_t> data;
  data.reserve(10 + spawnKey.size());
  data.push_back(static_cast<uint8_t>(MovementMsgType::RespawnRequest));
  auto writeU32 = [&data](uint32_t v) {
    data.push_back(static_cast<uint8_t>(v & 0xFF));
    data.push_back(static_cast<uint8_t>((v >> 8) & 0xFF));
    data.push_back(static_cast<uint8_t>((v >> 16) & 0xFF));
    data.push_back(static_cast<uint8_t>((v >> 24) & 0xFF));
  };
  writeU32(playerId);
  writeU32(zoneId);
  const uint8_t keyLen = static_cast<uint8_t>(std::min<size_t>(spawnKey.size(), 64));
  data.push_back(keyLen);
  data.insert(data.end(), spawnKey.begin(), spawnKey.begin() + keyLen);
  return data;
}

inline bool decodeRespawnRequest(const std::vector<uint8_t>& data, uint32_t& playerId, uint32_t& zoneId, std::string& spawnKey) {
  if (data.size() < 10) return false;
  if (static_cast<MovementMsgType>(data[0]) != MovementMsgType::RespawnRequest) return false;
  size_t off = 1;
  auto readU32 = [&data, &off]() -> uint32_t {
    uint32_t v = static_cast<uint32_t>(data[off])
      | (static_cast<uint32_t>(data[off + 1]) << 8)
      | (static_cast<uint32_t>(data[off + 2]) << 16)
      | (static_cast<uint32_t>(data[off + 3]) << 24);
    off += 4;
    return v;
  };
  playerId = readU32();
  zoneId = readU32();
  const uint8_t keyLen = data[off++];
  if (data.size() < off + keyLen) return false;
  spawnKey.assign(reinterpret_cast<const char*>(data.data() + off), keyLen);
  return true;
}

inline std::vector<uint8_t> encodePlayerRespawnedNotify(const PlayerRespawnPayload& p) {
  std::vector<uint8_t> data;
  data.reserve(38);
  data.push_back(static_cast<uint8_t>(MovementMsgType::PlayerRespawnedNotify));
  auto writeU32 = [&data](uint32_t v) {
    data.push_back(static_cast<uint8_t>(v & 0xFF));
    data.push_back(static_cast<uint8_t>((v >> 8) & 0xFF));
    data.push_back(static_cast<uint8_t>((v >> 16) & 0xFF));
    data.push_back(static_cast<uint8_t>((v >> 24) & 0xFF));
  };
  auto writeI32 = [&writeU32](int32_t v) { writeU32(static_cast<uint32_t>(v)); };
  auto writeF32 = [&writeU32](float v) {
    uint32_t bits = 0;
    std::memcpy(&bits, &v, sizeof(float));
    writeU32(bits);
  };
  writeU32(p.playerId);
  writeF32(p.x);
  writeF32(p.y);
  writeF32(p.z);
  writeF32(p.yaw);
  writeI32(p.currentHealth);
  writeI32(p.maxHealth);
  writeI32(p.currentMana);
  writeI32(p.maxMana);
  return data;
}

inline bool decodePlayerRespawnedNotify(const std::vector<uint8_t>& data, PlayerRespawnPayload& p) {
  if (data.size() < 38) return false;
  if (static_cast<MovementMsgType>(data[0]) != MovementMsgType::PlayerRespawnedNotify) return false;
  size_t off = 1;
  auto readU32 = [&data, &off]() -> uint32_t {
    uint32_t v = static_cast<uint32_t>(data[off])
      | (static_cast<uint32_t>(data[off + 1]) << 8)
      | (static_cast<uint32_t>(data[off + 2]) << 16)
      | (static_cast<uint32_t>(data[off + 3]) << 24);
    off += 4;
    return v;
  };
  auto readF32 = [&readU32]() -> float {
    uint32_t bits = readU32();
    float v = 0.0f;
    std::memcpy(&v, &bits, sizeof(float));
    return v;
  };
  p.playerId = readU32();
  p.x = readF32();
  p.y = readF32();
  p.z = readF32();
  p.yaw = readF32();
  p.currentHealth = static_cast<int32_t>(readU32());
  p.maxHealth = static_cast<int32_t>(readU32());
  p.currentMana = static_cast<int32_t>(readU32());
  p.maxMana = static_cast<int32_t>(readU32());
  return true;
}

inline std::vector<uint8_t> encodeCombatEventNotify(const CombatEventPayload& p) {
  std::vector<uint8_t> data;
  data.reserve(16);
  data.push_back(static_cast<uint8_t>(MovementMsgType::CombatEventNotify));
  auto writeU32 = [&data](uint32_t v) {
    data.push_back(static_cast<uint8_t>(v & 0xFF));
    data.push_back(static_cast<uint8_t>((v >> 8) & 0xFF));
    data.push_back(static_cast<uint8_t>((v >> 16) & 0xFF));
    data.push_back(static_cast<uint8_t>((v >> 24) & 0xFF));
  };
  auto writeI32 = [&writeU32](int32_t v) { writeU32(static_cast<uint32_t>(v)); };
  writeU32(p.targetId);
  writeU32(p.sourceId);
  writeI32(p.delta);
  data.push_back(p.reason);
  data.push_back(p.isCrit);
  data.push_back(p.isDouble);
  if (p.impactShakeTenths > 0 || p.hitStopMs > 0 || p.positionFlag > 0) {
    data.push_back(p.impactShakeTenths);
    data.push_back(p.hitStopMs);
    data.push_back(p.impactFlags);
    if (p.positionFlag > 0) data.push_back(p.positionFlag);
  }
  return data;
}

inline bool decodeCombatEventNotify(const std::vector<uint8_t>& data, CombatEventPayload& p) {
  if (data.size() < 15) return false;
  if (static_cast<MovementMsgType>(data[0]) != MovementMsgType::CombatEventNotify) return false;
  size_t off = 1;
  auto readU32 = [&data, &off]() -> uint32_t {
    uint32_t v = static_cast<uint32_t>(data[off])
      | (static_cast<uint32_t>(data[off + 1]) << 8)
      | (static_cast<uint32_t>(data[off + 2]) << 16)
      | (static_cast<uint32_t>(data[off + 3]) << 24);
    off += 4;
    return v;
  };
  p.targetId = readU32();
  p.sourceId = readU32();
  p.delta = static_cast<int32_t>(readU32());
  p.reason = data[off++];
  p.isCrit = data[off++];
  p.isDouble = (data.size() > off) ? data[off++] : 0;
  p.impactShakeTenths = 0;
  p.hitStopMs = 0;
  p.impactFlags = 0;
  p.positionFlag = 0;
  if (off + 3 <= data.size()) {
    p.impactShakeTenths = data[off++];
    p.hitStopMs = data[off++];
    p.impactFlags = data[off++];
    if (off < data.size()) p.positionFlag = data[off++];
  }
  return true;
}

inline std::vector<uint8_t> encodeDotTickNotify(const DotTickPayload& p) {
  std::vector<uint8_t> data;
  data.reserve(19);
  data.push_back(static_cast<uint8_t>(MovementMsgType::DotTickNotify));
  auto writeU32 = [&data](uint32_t v) {
    data.push_back(static_cast<uint8_t>(v & 0xFF));
    data.push_back(static_cast<uint8_t>((v >> 8) & 0xFF));
    data.push_back(static_cast<uint8_t>((v >> 16) & 0xFF));
    data.push_back(static_cast<uint8_t>((v >> 24) & 0xFF));
  };
  auto writeU64 = [&data](uint64_t v) {
    for (int i = 0; i < 8; ++i) {
      data.push_back(static_cast<uint8_t>((v >> (8 * i)) & 0xFF));
    }
  };
  auto writeI32 = [&writeU32](int32_t v) { writeU32(static_cast<uint32_t>(v)); };
  writeU32(p.targetId);
  writeU64(p.dotId);
  writeI32(p.delta);
  data.push_back(p.dotType);
  return data;
}

inline bool decodeDotTickNotify(const std::vector<uint8_t>& data, DotTickPayload& p) {
  if (data.size() < 19) return false;
  if (static_cast<MovementMsgType>(data[0]) != MovementMsgType::DotTickNotify) return false;
  size_t off = 1;
  auto readU32 = [&data, &off]() -> uint32_t {
    uint32_t v = static_cast<uint32_t>(data[off])
      | (static_cast<uint32_t>(data[off + 1]) << 8)
      | (static_cast<uint32_t>(data[off + 2]) << 16)
      | (static_cast<uint32_t>(data[off + 3]) << 24);
    off += 4;
    return v;
  };
  p.targetId = readU32();
  uint64_t dotId = 0;
  for (int i = 0; i < 8; ++i) {
    dotId |= static_cast<uint64_t>(data[off + i]) << (8 * i);
  }
  off += 8;
  p.dotId = dotId;
  p.delta = static_cast<int32_t>(readU32());
  p.dotType = data[off];
  return true;
}

inline std::vector<uint8_t> encodeConsumableEffectUpdate(MovementMsgType msgType, const ConsumableEffectPayload& p) {
  std::vector<uint8_t> data;
  data.reserve(86);
  data.push_back(static_cast<uint8_t>(msgType));
  auto writeU32 = [&data](uint32_t v) {
    data.push_back(static_cast<uint8_t>(v & 0xFF));
    data.push_back(static_cast<uint8_t>((v >> 8) & 0xFF));
    data.push_back(static_cast<uint8_t>((v >> 16) & 0xFF));
    data.push_back(static_cast<uint8_t>((v >> 24) & 0xFF));
  };
  auto writeI32 = [&writeU32](int32_t v) { writeU32(static_cast<uint32_t>(v)); };
  writeU32(p.targetPlayerId);
  writeU32(p.sourcePlayerId);
  writeI32(p.healthRestore);
  writeI32(p.manaRestore);
  writeI32(p.buffValue);
  appendStringField(data, p.buffKey, 64);
  return data;
}

inline bool decodeConsumableEffectPayload(const std::vector<uint8_t>& data, ConsumableEffectPayload& p) {
  if (data.size() < 1 + 4 + 4 + 4 + 4 + 4 + 2) return false;
  size_t off = 1;
  auto readU32 = [&data, &off]() -> uint32_t {
    uint32_t v = static_cast<uint32_t>(data[off])
      | (static_cast<uint32_t>(data[off + 1]) << 8)
      | (static_cast<uint32_t>(data[off + 2]) << 16)
      | (static_cast<uint32_t>(data[off + 3]) << 24);
    off += 4;
    return v;
  };
  p.targetPlayerId = readU32();
  p.sourcePlayerId = readU32();
  p.healthRestore = static_cast<int32_t>(readU32());
  p.manaRestore = static_cast<int32_t>(readU32());
  p.buffValue = static_cast<int32_t>(readU32());
  if (!readStringField(data, off, p.buffKey, 64)) return false;
  return true;
}

inline bool decodeConsumableEffectNotify(const std::vector<uint8_t>& data, ConsumableEffectPayload& p) {
  if (data.empty() || static_cast<MovementMsgType>(data[0]) != MovementMsgType::ConsumableEffectNotify) return false;
  return decodeConsumableEffectPayload(data, p);
}

inline bool decodePlayerVitalsNotify(const std::vector<uint8_t>& data, PlayerVitalsPayload& p) {
  if (data.empty() || static_cast<MovementMsgType>(data[0]) != MovementMsgType::PlayerVitalsNotify) return false;
  return decodePlayerVitalsPayload(data, p);
}

inline bool decodeForeignVitalsNotify(const std::vector<uint8_t>& data, PlayerVitalsPayload& p) {
  if (data.empty() || static_cast<MovementMsgType>(data[0]) != MovementMsgType::ForeignVitalsNotify) return false;
  if (!decodePlayerVitalsPayload(data, p)) return false;
  p.deltaAppliedHealth = 0;
  // Layout 88: [type][playerId:4][hp:4][maxHp:4][mp:4][maxMp:4][sourceId:4][reason:1][deltaApplied:4]
  if (data.size() >= 30) {
    p.deltaAppliedHealth = static_cast<int32_t>(
      static_cast<uint32_t>(data[26])
      | (static_cast<uint32_t>(data[27]) << 8)
      | (static_cast<uint32_t>(data[28]) << 16)
      | (static_cast<uint32_t>(data[29]) << 24));
  }
  return true;
}

// ============================================================================
// Combat V2 payloads (96-103)
// ============================================================================

struct SkillCastPayload {
  uint32_t sourcePlayerId = 0;
  uint32_t skillId = 0;
  uint8_t targetType = 1;
  uint32_t targetId = 0;
  float targetX = 0.f;
  float targetY = 0.f;
  float targetZ = 0.f;
  /** Trailing (skill shot): bit0 = aimYawDeg válido. Frame de 26 B = 0. */
  uint8_t aimFlags = 0;
  float aimYawDeg = 0.f;
};

struct SkillCastBroadcastPayload {
  uint32_t sourcePlayerId = 0;
  uint32_t skillId = 0;
  uint32_t targetId = 0;
  uint32_t castTimeMs = 0;
  std::string castAnimPath;
  std::string vfxPath;
  std::string sfxPath;
  uint8_t sourceType = static_cast<uint8_t>(CombatTargetType::Player);
  std::string hitVfxPath;
  uint8_t targetType = static_cast<uint8_t>(CombatTargetType::Player);
  /** Trailing (skill shot): forma travada para VFX orientado e telegraph. 0 = sem forma. */
  uint8_t aimMode = 0;
  float aimX = 0.f, aimY = 0.f, aimZ = 0.f;
  float aimYawDeg = 0.f;
  uint16_t shapeLength = 0;
  uint16_t shapeWidth = 0;
  uint16_t shapeAngleDeg = 0;
  uint16_t areaRadius = 0;
  /** Trailing após a forma: 0 = ofensiva, 1 = suporte (buff/cura em área). Frame antigo = 0. */
  uint8_t telegraphKind = 0;
  /**
   * F2 (fases do golpe, PLANO_FLUIDEZ_COMBATE_UE561 §7): trailing depois do telegraphKind.
   * [contactMs:u16][linkMs:u16][cancelMs:u16][strikeFlags:u8]. 0 = automático (marca do clipe ou padrão).
   * Com fases, o bloco da forma vai sempre (aimMode 0 = sem forma). Frame antigo = sem fases.
   */
  bool hasStrike = false;
  uint16_t contactMs = 0;
  uint16_t linkMs = 0;
  uint16_t cancelMs = 0;
  /** bit0 = super armor (reação de dano leve ignorada na antecipação). */
  uint8_t strikeFlags = 0;
  /**
   * A11a (barras sobre a cabeça): nome da skill, trailing depois das fases ([len:u16][utf8], até
   * kSkillCastNameMaxBytes). Com nome, a forma e as fases vão sempre (zeros = sem forma / automático).
   * Frame antigo = vazio.
   */
  std::string skillName;
};

constexpr uint8_t kStrikeFlagSuperArmor = 0x01;
constexpr size_t kSkillCastNameMaxBytes = 96;

/** Corta em até maxBytes sem partir um caractere UTF-8 no meio. */
inline std::string truncateUtf8(const std::string& s, size_t maxBytes) {
  if (s.size() <= maxBytes) return s;
  size_t n = maxBytes;
  while (n > 0 && (static_cast<uint8_t>(s[n]) & 0xC0) == 0x80) --n;
  return s.substr(0, n);
}

struct BasicAttackPayload {
  uint32_t sourcePlayerId = 0;
  uint8_t targetType = 1;
  uint32_t targetId = 0;
  /** A1 (combate action): trailing [flags:u8][aimYawCdeg:i16][viewDelayMs:u16]. Frame antigo = 0. */
  uint8_t actionFlags = 0;
  /** Direção da mira no clique (graus, -180..180), em centésimos no fio. */
  float aimYawDeg = 0.f;
  /** Atraso com que o cliente vê os outros (RTT/2 + interpolação), para a compensação de latência. */
  uint16_t viewDelayMs = 0;
  /** A10 (só no servidor, não vai no fio): multiplicadores do golpe carregado e da fúria, decididos pela zone
   *  na soltura e guardados até o contato. */
  float boostDamageMult = 1.f;
  float boostPoiseMult = 1.f;
};

/** bit0 = golpe action: acerta quem estiver nas cápsulas do golpe (o alvo é opcional). */
constexpr uint8_t kBasicAttackFlagAction = 0x01;
/** A10: bit1 = soltou o golpe carregado (o 164 kind 2 começou a carga; a zone mede o tempo no relógio dela). */
constexpr uint8_t kBasicAttackFlagCharged = 0x02;

/** F3: cast_anim_path do 99 lista os golpes do combo (5 caminhos passam de 255). Tamanho vai em u16. */
constexpr size_t kBasicAttackAnimPathMax = 1024;

struct BasicAttackBroadcastPayload {
  uint32_t sourcePlayerId = 0;
  uint32_t classId = 0;
  uint32_t targetId = 0;
  uint32_t hitWindowMs = 300;
  std::string castAnimPath;
  /** 1 = player (default legado), 2 = NPC. Byte opcional no fim do frame. */
  uint8_t sourceType = static_cast<uint8_t>(CombatTargetType::Player);
  /** Índice em attacks[]; 255 = default (0). Byte opcional após sourceType. */
  uint8_t animIndex = 0;
  /** Niagara (opcional após animIndex; frames antigos sem estes campos). */
  std::string vfxPath;
  std::string sfxPath;
  std::string hitVfxPath;
  /** F2: trailing [linkMs:u16][cancelMs:u16] depois do hitVfxPath. 0 = automático. */
  uint16_t linkMs = 0;
  uint16_t cancelMs = 0;
  /** F3: etapa do combo do básico (0..n-1, índice no cast_anim_path), decidida pela zone.
   *  Trailing [comboStep:u8] depois do cancelMs; 255 = sem combo (NPC ou frame antigo). */
  uint8_t comboStep = 255;
  /** A1: trailing [aimYawCdeg:i16][hitShapesJson:u16+UTF-8] depois do comboStep. Golpe action: direção
   *  da mira; hitShapesJson só com a depuração ligada no Manager (desenho das cápsulas no cliente). */
  float aimYawDeg = 0.f;
  std::string hitShapesJson;
  /** A5/A6: trailing [strikeReach:u16][strikeArcDeg:u16] depois do hitShapesJson. Golpe action de player:
   *  alcance e arco das cápsulas para o cone no chão e o brilho do parry em quem vai apanhar. 0 = sem aviso. */
  uint16_t strikeReach = 0;
  uint16_t strikeArcDeg = 0;
  /** A10: trailing [chargePct:u8] depois do strikeArcDeg. Golpe carregado: carga na soltura (1..100), para o
   *  cliente tocar o clipe charge_release. 0 = golpe normal (frame antigo). Com carga, reach/arc vão sempre. */
  uint8_t chargePct = 0;
};

/** Teto do JSON das cápsulas no 99 (depuração; 3 cápsulas cabem com folga). */
constexpr size_t kBasicAttackHitShapesMax = 512;

struct NpcHandAttachOffset {
  float x = 0.f;
  float y = 0.f;
  float z = 0.f;
  float pitch = 0.f;
  float yaw = 0.f;
  float roll = 0.f;
  float scale = 1.f;
};

struct NpcSpawnPayload {
  uint32_t npcId = 0;
  uint32_t templateId = 0;
  float x = 0.f;
  float y = 0.f;
  float z = 0.f;
  float yaw = 0.f;
  int32_t currentHealth = 0;
  int32_t maxHealth = 0;
  uint32_t level = 1;
  std::string npcName;
  std::string skeletalMeshPath;
  std::string animBlueprintPath;
  uint8_t flags = 0x01;  // bit0=attackable, bit1=vendor, bit2=quest
  float interactionRadius = 300.f;
  uint32_t vendorId = 0;
  float meshScale = 1.f;
  float collisionRadius = 42.f;
  float nameplateRadius = 2000.f;
  std::string rightHandMeshPath;
  std::string leftHandMeshPath;
  NpcHandAttachOffset rightHandOffset;
  NpcHandAttachOffset leftHandOffset;
  std::vector<std::string> attackAnimPaths;
  std::vector<std::string> hitAnimPaths;
  std::string deathAnimPath;
  std::string skillAnimPath;
  std::string idleAnimPath;
  std::string walkAnimPath;
  std::string walkFwdPath;
  std::string walkBwdPath;
  std::string walkLeftPath;
  std::string walkRightPath;
  std::string runFwdPath;
  std::string runBwdPath;
  std::string runLeftPath;
  std::string runRightPath;
  std::vector<std::string> castAnimPaths;
  std::vector<std::string> buffAnimPaths;
  uint16_t deathDurationMs = 0;
  /** Trailing (etapa 4): molde de instância do NPC portal (0 = não é portal). flags bit3 = portal. */
  uint32_t portalInstanceTemplateId = 0;
  /** Trailing (arena, etapa C): bit0 = Mestre da Arena (abre a fila). Frame antigo = 0. */
  uint8_t npcRoleFlags = 0;
  /** Trailing (kit quadrúpede): velocidade de referência dos clipes de andar/correr (cm/s; 0 = sem ajuste). */
  float walkRefSpeed = 0.f;
  float runRefSpeed = 0.f;
  /** Trailing (kit quadrúpede): one-shot ao surgir. Frame antigo = vazio. */
  std::string spawnAnimPath;
  /**
   * Trailing (derrubada nos mobs): JSON só com as chaves de reação do anim_states_json
   * (stun, knockdown, getup, stagger, parried, guard_*, ...). Frame antigo = vazio.
   */
  std::string reactionAnimsJson;
};

/** Limite do JSON de clipes de reação no NpcSpawnNotify (bytes). */
constexpr size_t kNpcReactionAnimsJsonMax = 4096;

constexpr uint8_t kNpcRoleArenaMaster = 0x01;
/** Kit quadrúpede: o NPC acabou de surgir (respawn ou add de chefe); o cliente toca o one-shot `spawn`. */
constexpr uint8_t kNpcRoleFreshSpawn = 0x02;

struct NpcDespawnPayload {
  uint32_t npcId = 0;
  uint8_t reason = 0;
};

struct NpcStatePayload {
  uint32_t npcId = 0;
  int32_t currentHealth = 0;
  int32_t maxHealth = 0;
  float x = 0.f;
  float y = 0.f;
  float z = 0.f;
  float yaw = 0.f;
  uint8_t aiState = 0;  // NpcAiState; compat se ausente
  /** M5: relógio monotônico da zone (ms, u32) em que o NPC estava nesta pose; mesmo relógio do 160. */
  uint32_t serverMs = 0;
  /** M5: frame veio com serverMs (frame antigo de 29/30 B = false). */
  bool hasServerMs = false;
  /** M5: bit 0 = andando neste tick da IA (o cliente não extrapola o frame de parada). */
  uint8_t flags = 0;
  /** M5: frame veio com flags (35 B). */
  bool hasFlags = false;
};

/** M5: bits de NpcStatePayload::flags (opcode 102). */
constexpr uint8_t kNpcStateFlagMoving = 0x01;

struct NpcCombatEventPayload {
  uint32_t npcId = 0;
  uint32_t sourcePlayerId = 0;
  int32_t delta = 0;
  uint8_t reason = 1;
  uint8_t isCrit = 0;
  uint8_t isDouble = 0;
  uint8_t animIndex = 255;  // 255 = cliente escolhe (random); futuro: índice em hits[]
  /** Trailing (F1) depois do animIndex: [impactShakeTenths:u8][hitStopMs:u8]. Frame antigo = 0. */
  uint8_t impactShakeTenths = 0;
  uint8_t hitStopMs = 0;
  /** Trailing A6 depois do hitStopMs: [positionFlag:u8] 0 frente, 1 flanco, 2 costas. Só vai se > 0. */
  uint8_t positionFlag = 0;
};

struct BasicAttackDef {
  uint32_t classId = 0;
  uint16_t powerCoef = 80;
  uint32_t cooldownMs = 800;
  uint16_t rangeMax = 250;
  /** 0=PHYSICAL, 1=MAGIC, 2=TRUE (espelha Combat::DamageType). */
  uint8_t damageType = 0;
  std::string castAnimPath;
  std::string vfxPath;
  std::string sfxPath;
  std::string hitVfxPath;
  /** F1: skills (is_basic_attack).impact_shake / hit_stop_ms; -1 = automático (0,4 / 35 ms). */
  float impactShake = -1.f;
  int hitStopMs = -1;
  /** F1: skills.hit_window_ms do básico; 0 = padrão 300 ms (vai no opcode 99). */
  uint32_t hitWindowMs = 0;
  /** F2: skills.link_ms / cancel_ms do básico (ms do início do clipe); 0 = automático no cliente. */
  uint16_t linkMs = 0;
  uint16_t cancelMs = 0;
  /** F3: skills.combo_hit_ms do básico, um contato (ms) por etapa do combo; vazio = hitWindowMs em todas. */
  std::vector<uint16_t> comboHitMs;
  /**
   * A10: golpe carregado (Manager → Skills → básico). chargeMaxMs 0 = não carrega. Segurar o LMB começa a
   * carga (164 kind 2); soltar desfere com dano/equilíbrio interpolados de 100% até o máximo.
   */
  uint32_t chargeMaxMs = 0;
  uint16_t chargeDamagePct = 250;
  uint16_t chargePoisePct = 300;
  float chargeStaminaPerSec = 10.f;
  uint16_t chargeMoveSpeedPct = 40;
  uint16_t chargeSuperArmorPct = 100;
  /**
   * A9: básico à distância como projétil (skills.aim_mode = 6 no básico da classe). O golpe action
   * dispara pelo 148 em vez da cápsula; o acerto é o do básico (dano, costas/flanco, guarda).
   */
  uint32_t skillId = 0;
  bool projectile = false;
  float projectileLength = 0.f;
  float projectileWidth = 0.f;
  float projectileSpeed = 0.f;
  std::string projectileVfxPath;
};

/** F3: quantos golpes tem o combo = paths não vazios do cast_anim_path (separados por ';' ou ','), até 8. */
inline size_t countComboPaths(const std::string& pathList) {
  size_t n = 0;
  bool inPath = false;
  for (char c : pathList) {
    if (c == ';' || c == ',') {
      inPath = false;
    } else if (c != ' ' && c != '\t' && !inPath) {
      inPath = true;
      ++n;
    }
  }
  return std::min<size_t>(n, 8);
}

/** F3: "380, 330,360" -> {380,330,360}; item inválido ou 0 = 0 (usa o hit_window_ms). Até 8, cada um até 3000. */
inline std::vector<uint16_t> parseComboHitList(const std::string& text) {
  std::vector<uint16_t> out;
  std::string cur;
  auto flush = [&]() {
    uint32_t v = 0;
    bool ok = !cur.empty();
    for (char c : cur) {
      if (c < '0' || c > '9') {
        ok = false;
        break;
      }
      v = v * 10 + static_cast<uint32_t>(c - '0');
      if (v > 3000) v = 3000;
    }
    out.push_back(ok ? static_cast<uint16_t>(v) : 0);
    cur.clear();
  };
  for (char c : text) {
    if (c == ',' || c == ';') {
      flush();
    } else if (c != ' ' && c != '\t') {
      cur.push_back(c);
    }
    if (out.size() >= 8) return out;
  }
  if (!cur.empty()) flush();
  return out;
}

inline std::vector<uint8_t> encodeSkillCastNotify(const SkillCastPayload& p) {
  std::vector<uint8_t> data;
  data.reserve(26);
  data.push_back(static_cast<uint8_t>(MovementMsgType::SkillCastNotify));
  auto writeU32 = [&data](uint32_t v) {
    data.push_back(static_cast<uint8_t>(v & 0xFF));
    data.push_back(static_cast<uint8_t>((v >> 8) & 0xFF));
    data.push_back(static_cast<uint8_t>((v >> 16) & 0xFF));
    data.push_back(static_cast<uint8_t>((v >> 24) & 0xFF));
  };
  auto writeF32 = [&data](float f) {
    uint32_t u;
    std::memcpy(&u, &f, sizeof(u));
    data.push_back(static_cast<uint8_t>(u & 0xFF));
    data.push_back(static_cast<uint8_t>((u >> 8) & 0xFF));
    data.push_back(static_cast<uint8_t>((u >> 16) & 0xFF));
    data.push_back(static_cast<uint8_t>((u >> 24) & 0xFF));
  };
  writeU32(p.sourcePlayerId);
  writeU32(p.skillId);
  data.push_back(p.targetType);
  writeU32(p.targetId);
  writeF32(p.targetX);
  writeF32(p.targetY);
  writeF32(p.targetZ);
  // Trailing (skill shot): 31 B. Sem mira mantém o frame legado de 26 B.
  if (p.aimFlags != 0) {
    data.push_back(p.aimFlags);
    writeF32(p.aimYawDeg);
  }
  return data;
}

inline bool decodeSkillCastNotify(const std::vector<uint8_t>& data, SkillCastPayload& p) {
  if (data.size() < 26 || static_cast<MovementMsgType>(data[0]) != MovementMsgType::SkillCastNotify) return false;
  size_t off = 1;
  auto readU32 = [&]() -> uint32_t {
    uint32_t v = static_cast<uint32_t>(data[off]) | (static_cast<uint32_t>(data[off + 1]) << 8)
      | (static_cast<uint32_t>(data[off + 2]) << 16) | (static_cast<uint32_t>(data[off + 3]) << 24);
    off += 4;
    return v;
  };
  auto readF32 = [&]() -> float {
    uint32_t u = readU32();
    float f;
    std::memcpy(&f, &u, sizeof(f));
    return f;
  };
  p.sourcePlayerId = readU32();
  p.skillId = readU32();
  p.targetType = data[off++];
  p.targetId = readU32();
  p.targetX = readF32();
  p.targetY = readF32();
  p.targetZ = readF32();
  p.aimFlags = 0;
  p.aimYawDeg = 0.f;
  if (data.size() >= 31) {
    p.aimFlags = data[off++];
    p.aimYawDeg = readF32();
    if (!std::isfinite(p.aimYawDeg)) {
      p.aimFlags = 0;
      p.aimYawDeg = 0.f;
    }
  }
  return true;
}

inline std::vector<uint8_t> encodeSkillCastBroadcast(const SkillCastBroadcastPayload& p) {
  std::vector<uint8_t> data;
  data.push_back(static_cast<uint8_t>(MovementMsgType::SkillCastBroadcast));
  auto writeU32 = [&data](uint32_t v) {
    data.push_back(static_cast<uint8_t>(v & 0xFF));
    data.push_back(static_cast<uint8_t>((v >> 8) & 0xFF));
    data.push_back(static_cast<uint8_t>((v >> 16) & 0xFF));
    data.push_back(static_cast<uint8_t>((v >> 24) & 0xFF));
  };
  writeU32(p.sourcePlayerId);
  writeU32(p.skillId);
  writeU32(p.targetId);
  writeU32(p.castTimeMs);
  appendStringField(data, p.castAnimPath, 255);
  appendStringField(data, p.vfxPath, 255);
  appendStringField(data, p.sfxPath, 255);
  data.push_back(p.sourceType == 0 ? static_cast<uint8_t>(CombatTargetType::Player) : p.sourceType);
  appendStringField(data, p.hitVfxPath, 255);
  data.push_back(p.targetType == 0 ? static_cast<uint8_t>(CombatTargetType::Player) : p.targetType);
  // Trailing (skill shot): só quando há forma; [aimMode:1][aim xyz][yaw][len:2][width:2][angle:2][radius:2].
  // F2: com fases do golpe o bloco vai sempre (aimMode 0 = sem forma), seguido das fases.
  // A11a: com nome da skill, forma e fases vão sempre (zeros) e o nome fecha o frame.
  const bool hasName = !p.skillName.empty();
  if (p.aimMode != 0 || p.hasStrike || hasName) {
    auto writeF32 = [&data](float f) {
      uint32_t u;
      std::memcpy(&u, &f, sizeof(u));
      data.push_back(static_cast<uint8_t>(u & 0xFF));
      data.push_back(static_cast<uint8_t>((u >> 8) & 0xFF));
      data.push_back(static_cast<uint8_t>((u >> 16) & 0xFF));
      data.push_back(static_cast<uint8_t>((u >> 24) & 0xFF));
    };
    auto writeU16 = [&data](uint16_t v) {
      data.push_back(static_cast<uint8_t>(v & 0xFF));
      data.push_back(static_cast<uint8_t>((v >> 8) & 0xFF));
    };
    data.push_back(p.aimMode);
    writeF32(p.aimX);
    writeF32(p.aimY);
    writeF32(p.aimZ);
    writeF32(p.aimYawDeg);
    writeU16(p.shapeLength);
    writeU16(p.shapeWidth);
    writeU16(p.shapeAngleDeg);
    writeU16(p.areaRadius);
    data.push_back(p.telegraphKind);
    if (p.hasStrike || hasName) {
      writeU16(p.contactMs);
      writeU16(p.linkMs);
      writeU16(p.cancelMs);
      data.push_back(p.strikeFlags);
    }
    if (hasName) {
      appendStringField(data, truncateUtf8(p.skillName, kSkillCastNameMaxBytes), kSkillCastNameMaxBytes);
    }
  }
  return data;
}

inline bool decodeSkillCastBroadcast(const std::vector<uint8_t>& data, SkillCastBroadcastPayload& p) {
  if (data.size() < 17 || static_cast<MovementMsgType>(data[0]) != MovementMsgType::SkillCastBroadcast) return false;
  size_t off = 1;
  auto readU32 = [&]() -> uint32_t {
    uint32_t v = static_cast<uint32_t>(data[off]) | (static_cast<uint32_t>(data[off + 1]) << 8)
      | (static_cast<uint32_t>(data[off + 2]) << 16) | (static_cast<uint32_t>(data[off + 3]) << 24);
    off += 4;
    return v;
  };
  p.sourcePlayerId = readU32();
  p.skillId = readU32();
  p.targetId = readU32();
  p.castTimeMs = readU32();
  if (!readStringField(data, off, p.castAnimPath, 255)) return false;
  if (!readStringField(data, off, p.vfxPath, 255)) return false;
  if (!readStringField(data, off, p.sfxPath, 255)) return false;
  p.sourceType = (off < data.size())
                     ? data[off++]
                     : static_cast<uint8_t>(CombatTargetType::Player);
  if (p.sourceType == 0) p.sourceType = static_cast<uint8_t>(CombatTargetType::Player);
  if (off < data.size()) {
    if (!readStringField(data, off, p.hitVfxPath, 255)) p.hitVfxPath.clear();
  } else {
    p.hitVfxPath.clear();
  }
  p.targetType = (off < data.size())
                      ? data[off++]
                      : (p.sourceType == static_cast<uint8_t>(CombatTargetType::Npc)
                             ? static_cast<uint8_t>(CombatTargetType::Player)
                             : static_cast<uint8_t>(CombatTargetType::Npc));
  if (p.targetType == 0) p.targetType = static_cast<uint8_t>(CombatTargetType::Player);
  p.aimMode = 0;
  p.telegraphKind = 0;
  p.hasStrike = false;
  p.contactMs = p.linkMs = p.cancelMs = 0;
  p.strikeFlags = 0;
  // Trailing (skill shot): 1 + 16 + 8 bytes (+ telegraphKind:1 opcional).
  if (off + 25 <= data.size()) {
    p.aimMode = data[off++];
    auto readF32 = [&]() -> float {
      const uint32_t u = static_cast<uint32_t>(data[off]) | (static_cast<uint32_t>(data[off + 1]) << 8) |
                         (static_cast<uint32_t>(data[off + 2]) << 16) |
                         (static_cast<uint32_t>(data[off + 3]) << 24);
      off += 4;
      float f;
      std::memcpy(&f, &u, sizeof(f));
      return f;
    };
    auto readU16 = [&]() -> uint16_t {
      const uint16_t v = static_cast<uint16_t>(data[off] | (data[off + 1] << 8));
      off += 2;
      return v;
    };
    p.aimX = readF32();
    p.aimY = readF32();
    p.aimZ = readF32();
    p.aimYawDeg = readF32();
    p.shapeLength = readU16();
    p.shapeWidth = readU16();
    p.shapeAngleDeg = readU16();
    p.areaRadius = readU16();
    if (off < data.size()) p.telegraphKind = data[off++];
    p.hasStrike = off + 7 <= data.size();
    if (p.hasStrike) {
      p.contactMs = readU16();
      p.linkMs = readU16();
      p.cancelMs = readU16();
      p.strikeFlags = data[off++];
    }
    // A11a: nome da skill (trailing); frame antigo = vazio.
    p.skillName.clear();
    if (p.hasStrike && off + 2 <= data.size()) {
      if (!readStringField(data, off, p.skillName, kSkillCastNameMaxBytes)) p.skillName.clear();
    }
  }
  return true;
}

inline std::vector<uint8_t> encodeProjectileSpawn(const ProjectileSpawnPayload& p) {
  std::vector<uint8_t> data;
  data.reserve(64 + p.vfxPath.size());
  data.push_back(static_cast<uint8_t>(MovementMsgType::ProjectileEvent));
  data.push_back(static_cast<uint8_t>(ProjectileEventKind::Spawn));
  auto writeU32 = [&data](uint32_t v) {
    for (int i = 0; i < 4; ++i) data.push_back(static_cast<uint8_t>((v >> (8 * i)) & 0xFF));
  };
  auto writeF32 = [&writeU32](float f) {
    uint32_t u;
    std::memcpy(&u, &f, sizeof(u));
    writeU32(u);
  };
  writeU32(p.projectileId);
  data.push_back(p.sourceType);
  writeU32(p.sourceId);
  writeU32(p.skillId);
  writeF32(p.originX);
  writeF32(p.originY);
  writeF32(p.originZ);
  writeF32(p.yawDeg);
  writeF32(p.speed);
  writeF32(p.maxDist);
  writeF32(p.radius);
  appendStringField(data, p.vfxPath, 255);
  if (p.arcApexUu > 0) {
    data.push_back(static_cast<uint8_t>(p.arcApexUu & 0xFF));
    data.push_back(static_cast<uint8_t>((p.arcApexUu >> 8) & 0xFF));
    writeF32(p.targetZ);
  }
  return data;
}

inline std::vector<uint8_t> encodeProjectileEnd(const ProjectileEndPayload& p) {
  std::vector<uint8_t> data;
  data.reserve(20);
  data.push_back(static_cast<uint8_t>(MovementMsgType::ProjectileEvent));
  data.push_back(static_cast<uint8_t>(ProjectileEventKind::End));
  auto writeU32 = [&data](uint32_t v) {
    for (int i = 0; i < 4; ++i) data.push_back(static_cast<uint8_t>((v >> (8 * i)) & 0xFF));
  };
  auto writeF32 = [&writeU32](float f) {
    uint32_t u;
    std::memcpy(&u, &f, sizeof(u));
    writeU32(u);
  };
  writeU32(p.projectileId);
  writeF32(p.x);
  writeF32(p.y);
  writeF32(p.z);
  data.push_back(p.reason);
  return data;
}

/** Decoders do 148 (testes e ferramentas; o cliente UE tem o próprio parse). */
inline bool decodeProjectileSpawn(const std::vector<uint8_t>& data, ProjectileSpawnPayload& p) {
  // 2 (tipo + evento) + 4 + 1 + 4 + 4 + 7 * 4 + 2 (tamanho da string) = 45
  if (data.size() < 45 || data[0] != static_cast<uint8_t>(MovementMsgType::ProjectileEvent) ||
      data[1] != static_cast<uint8_t>(ProjectileEventKind::Spawn)) {
    return false;
  }
  size_t off = 2;
  auto readU32 = [&]() -> uint32_t {
    const uint32_t v = static_cast<uint32_t>(data[off]) | (static_cast<uint32_t>(data[off + 1]) << 8) |
                       (static_cast<uint32_t>(data[off + 2]) << 16) |
                       (static_cast<uint32_t>(data[off + 3]) << 24);
    off += 4;
    return v;
  };
  auto readF32 = [&]() -> float {
    const uint32_t u = readU32();
    float f;
    std::memcpy(&f, &u, sizeof(f));
    return f;
  };
  p.projectileId = readU32();
  p.sourceType = data[off++];
  p.sourceId = readU32();
  p.skillId = readU32();
  p.originX = readF32();
  p.originY = readF32();
  p.originZ = readF32();
  p.yawDeg = readF32();
  p.speed = readF32();
  p.maxDist = readF32();
  p.radius = readF32();
  if (!readStringField(data, off, p.vfxPath, 255)) return false;
  // A10: arco do arremesso (trailing opcional).
  p.arcApexUu = 0;
  p.targetZ = p.originZ;
  if (off + 6 <= data.size()) {
    p.arcApexUu = static_cast<uint16_t>(data[off] | (data[off + 1] << 8));
    off += 2;
    p.targetZ = readF32();
  }
  return true;
}

inline bool decodeProjectileEnd(const std::vector<uint8_t>& data, ProjectileEndPayload& p) {
  if (data.size() < 19 || data[0] != static_cast<uint8_t>(MovementMsgType::ProjectileEvent) ||
      data[1] != static_cast<uint8_t>(ProjectileEventKind::End)) {
    return false;
  }
  size_t off = 2;
  auto readU32 = [&]() -> uint32_t {
    const uint32_t v = static_cast<uint32_t>(data[off]) | (static_cast<uint32_t>(data[off + 1]) << 8) |
                       (static_cast<uint32_t>(data[off + 2]) << 16) |
                       (static_cast<uint32_t>(data[off + 3]) << 24);
    off += 4;
    return v;
  };
  auto readF32 = [&]() -> float {
    const uint32_t u = readU32();
    float f;
    std::memcpy(&f, &u, sizeof(f));
    return f;
  };
  p.projectileId = readU32();
  p.x = readF32();
  p.y = readF32();
  p.z = readF32();
  p.reason = data[off++];
  return true;
}

inline std::vector<uint8_t> encodeBasicAttackNotify(const BasicAttackPayload& p) {
  std::vector<uint8_t> data;
  data.reserve(10);
  data.push_back(static_cast<uint8_t>(MovementMsgType::BasicAttackNotify));
  auto writeU32 = [&data](uint32_t v) {
    data.push_back(static_cast<uint8_t>(v & 0xFF));
    data.push_back(static_cast<uint8_t>((v >> 8) & 0xFF));
    data.push_back(static_cast<uint8_t>((v >> 16) & 0xFF));
    data.push_back(static_cast<uint8_t>((v >> 24) & 0xFF));
  };
  writeU32(p.sourcePlayerId);
  data.push_back(p.targetType);
  writeU32(p.targetId);
  data.push_back(p.actionFlags);
  const auto yawC = static_cast<int16_t>(std::clamp<long>(std::lround(p.aimYawDeg * 100.f), -18000L, 18000L));
  data.push_back(static_cast<uint8_t>(static_cast<uint16_t>(yawC) & 0xFF));
  data.push_back(static_cast<uint8_t>((static_cast<uint16_t>(yawC) >> 8) & 0xFF));
  data.push_back(static_cast<uint8_t>(p.viewDelayMs & 0xFF));
  data.push_back(static_cast<uint8_t>((p.viewDelayMs >> 8) & 0xFF));
  return data;
}

inline bool decodeBasicAttackNotify(const std::vector<uint8_t>& data, BasicAttackPayload& p) {
  if (data.size() < 10 || static_cast<MovementMsgType>(data[0]) != MovementMsgType::BasicAttackNotify) return false;
  size_t off = 1;
  p.sourcePlayerId = static_cast<uint32_t>(data[off]) | (static_cast<uint32_t>(data[off + 1]) << 8)
    | (static_cast<uint32_t>(data[off + 2]) << 16) | (static_cast<uint32_t>(data[off + 3]) << 24);
  off += 4;
  p.targetType = data[off++];
  p.targetId = static_cast<uint32_t>(data[off]) | (static_cast<uint32_t>(data[off + 1]) << 8)
    | (static_cast<uint32_t>(data[off + 2]) << 16) | (static_cast<uint32_t>(data[off + 3]) << 24);
  off += 4;
  // A1: trailing do golpe action (frame antigo de 10 bytes = golpe com alvo, como antes).
  p.actionFlags = 0;
  p.aimYawDeg = 0.f;
  p.viewDelayMs = 0;
  if (off + 5 <= data.size()) {
    p.actionFlags = data[off++];
    const auto yawC =
        static_cast<int16_t>(static_cast<uint16_t>(data[off]) | (static_cast<uint16_t>(data[off + 1]) << 8));
    off += 2;
    p.aimYawDeg = std::clamp(static_cast<float>(yawC) / 100.f, -180.f, 180.f);
    p.viewDelayMs = static_cast<uint16_t>(data[off] | (data[off + 1] << 8));
    off += 2;
  }
  return true;
}

inline std::vector<uint8_t> encodeBasicAttackBroadcast(const BasicAttackBroadcastPayload& p) {
  std::vector<uint8_t> data;
  data.push_back(static_cast<uint8_t>(MovementMsgType::BasicAttackBroadcast));
  auto writeU32 = [&data](uint32_t v) {
    data.push_back(static_cast<uint8_t>(v & 0xFF));
    data.push_back(static_cast<uint8_t>((v >> 8) & 0xFF));
    data.push_back(static_cast<uint8_t>((v >> 16) & 0xFF));
    data.push_back(static_cast<uint8_t>((v >> 24) & 0xFF));
  };
  writeU32(p.sourcePlayerId);
  writeU32(p.classId);
  writeU32(p.targetId);
  writeU32(p.hitWindowMs);
  appendStringField(data, p.castAnimPath, kBasicAttackAnimPathMax);
  data.push_back(p.sourceType == 0 ? static_cast<uint8_t>(CombatTargetType::Player) : p.sourceType);
  data.push_back(p.animIndex);
  appendStringField(data, p.vfxPath, 255);
  appendStringField(data, p.sfxPath, 255);
  appendStringField(data, p.hitVfxPath, 255);
  data.push_back(static_cast<uint8_t>(p.linkMs & 0xFF));
  data.push_back(static_cast<uint8_t>((p.linkMs >> 8) & 0xFF));
  data.push_back(static_cast<uint8_t>(p.cancelMs & 0xFF));
  data.push_back(static_cast<uint8_t>((p.cancelMs >> 8) & 0xFF));
  data.push_back(p.comboStep);
  const auto yawC = static_cast<int16_t>(std::clamp<long>(std::lround(p.aimYawDeg * 100.f), -18000L, 18000L));
  data.push_back(static_cast<uint8_t>(static_cast<uint16_t>(yawC) & 0xFF));
  data.push_back(static_cast<uint8_t>((static_cast<uint16_t>(yawC) >> 8) & 0xFF));
  appendStringField(data, p.hitShapesJson, kBasicAttackHitShapesMax);
  if (p.strikeReach > 0 || p.chargePct > 0) {
    data.push_back(static_cast<uint8_t>(p.strikeReach & 0xFF));
    data.push_back(static_cast<uint8_t>((p.strikeReach >> 8) & 0xFF));
    data.push_back(static_cast<uint8_t>(p.strikeArcDeg & 0xFF));
    data.push_back(static_cast<uint8_t>((p.strikeArcDeg >> 8) & 0xFF));
  }
  if (p.chargePct > 0) data.push_back(p.chargePct);
  return data;
}

inline bool decodeBasicAttackBroadcast(const std::vector<uint8_t>& data, BasicAttackBroadcastPayload& p) {
  if (data.size() < 17 || static_cast<MovementMsgType>(data[0]) != MovementMsgType::BasicAttackBroadcast) return false;
  size_t off = 1;
  auto readU32 = [&]() -> uint32_t {
    uint32_t v = static_cast<uint32_t>(data[off]) | (static_cast<uint32_t>(data[off + 1]) << 8)
      | (static_cast<uint32_t>(data[off + 2]) << 16) | (static_cast<uint32_t>(data[off + 3]) << 24);
    off += 4;
    return v;
  };
  p.sourcePlayerId = readU32();
  p.classId = readU32();
  p.targetId = readU32();
  p.hitWindowMs = readU32();
  if (!readStringField(data, off, p.castAnimPath, kBasicAttackAnimPathMax)) return false;
  // Compat: frames antigos sem sourceType → Player.
  p.sourceType = (off < data.size())
                     ? data[off++]
                     : static_cast<uint8_t>(CombatTargetType::Player);
  if (p.sourceType == 0) p.sourceType = static_cast<uint8_t>(CombatTargetType::Player);
  p.animIndex = (off < data.size()) ? data[off++] : 0;
  p.vfxPath.clear();
  p.sfxPath.clear();
  p.hitVfxPath.clear();
  if (off < data.size()) {
    if (!readStringField(data, off, p.vfxPath, 255)) p.vfxPath.clear();
  }
  if (off < data.size()) {
    if (!readStringField(data, off, p.sfxPath, 255)) p.sfxPath.clear();
  }
  if (off < data.size()) {
    if (!readStringField(data, off, p.hitVfxPath, 255)) p.hitVfxPath.clear();
  }
  p.linkMs = 0;
  p.cancelMs = 0;
  if (off + 4 <= data.size()) {
    p.linkMs = static_cast<uint16_t>(data[off] | (data[off + 1] << 8));
    p.cancelMs = static_cast<uint16_t>(data[off + 2] | (data[off + 3] << 8));
    off += 4;
  }
  p.comboStep = (off < data.size()) ? data[off++] : static_cast<uint8_t>(255);
  // A1: direção da mira + cápsulas de depuração (frame antigo = 0 / vazio).
  p.aimYawDeg = 0.f;
  p.hitShapesJson.clear();
  if (off + 2 <= data.size()) {
    const auto yawC =
        static_cast<int16_t>(static_cast<uint16_t>(data[off]) | (static_cast<uint16_t>(data[off + 1]) << 8));
    off += 2;
    p.aimYawDeg = static_cast<float>(yawC) / 100.f;
  }
  if (off < data.size() && !readStringField(data, off, p.hitShapesJson, kBasicAttackHitShapesMax)) {
    p.hitShapesJson.clear();
  }
  p.strikeReach = 0;
  p.strikeArcDeg = 0;
  if (off + 4 <= data.size()) {
    p.strikeReach = static_cast<uint16_t>(data[off] | (data[off + 1] << 8));
    p.strikeArcDeg = static_cast<uint16_t>(data[off + 2] | (data[off + 3] << 8));
    off += 4;
  }
  p.chargePct = off < data.size() ? data[off] : 0;
  return true;
}

inline std::vector<uint8_t> encodeNpcSpawnNotify(const NpcSpawnPayload& p) {
  std::vector<uint8_t> data;
  data.push_back(static_cast<uint8_t>(MovementMsgType::NpcSpawnNotify));
  auto writeU32 = [&data](uint32_t v) {
    data.push_back(static_cast<uint8_t>(v & 0xFF));
    data.push_back(static_cast<uint8_t>((v >> 8) & 0xFF));
    data.push_back(static_cast<uint8_t>((v >> 16) & 0xFF));
    data.push_back(static_cast<uint8_t>((v >> 24) & 0xFF));
  };
  auto writeI32 = [&writeU32](int32_t v) { writeU32(static_cast<uint32_t>(v)); };
  auto writeF32 = [&data](float f) {
    uint32_t u;
    std::memcpy(&u, &f, sizeof(u));
    data.push_back(static_cast<uint8_t>(u & 0xFF));
    data.push_back(static_cast<uint8_t>((u >> 8) & 0xFF));
    data.push_back(static_cast<uint8_t>((u >> 16) & 0xFF));
    data.push_back(static_cast<uint8_t>((u >> 24) & 0xFF));
  };
  writeU32(p.npcId);
  writeU32(p.templateId);
  writeF32(p.x);
  writeF32(p.y);
  writeF32(p.z);
  writeF32(p.yaw);
  writeI32(p.currentHealth);
  writeI32(p.maxHealth);
  writeU32(p.level);
  appendStringField(data, p.npcName, 100);
  appendStringField(data, p.skeletalMeshPath, 255);
  appendStringField(data, p.animBlueprintPath, 255);
  data.push_back(p.flags);
  writeF32(p.interactionRadius);
  writeU32(p.vendorId);
  writeF32(p.meshScale);
  appendStringField(data, p.rightHandMeshPath, 255);
  appendStringField(data, p.leftHandMeshPath, 255);
  auto writeHand = [&](const NpcHandAttachOffset& h) {
    writeF32(h.x);
    writeF32(h.y);
    writeF32(h.z);
    writeF32(h.pitch);
    writeF32(h.yaw);
    writeF32(h.roll);
    writeF32(h.scale);
  };
  writeHand(p.rightHandOffset);
  writeHand(p.leftHandOffset);
  auto writePathList = [&](const std::vector<std::string>& paths) {
    const size_t n = paths.size() > 16 ? 16 : paths.size();
    const uint8_t count = static_cast<uint8_t>(n);
    data.push_back(count);
    for (uint8_t i = 0; i < count; ++i) {
      appendStringField(data, paths[i], 255);
    }
  };
  writePathList(p.attackAnimPaths);
  writePathList(p.hitAnimPaths);
  appendStringField(data, p.deathAnimPath, 255);
  appendStringField(data, p.skillAnimPath, 255);
  appendStringField(data, p.idleAnimPath, 255);
  appendStringField(data, p.walkAnimPath, 255);
  data.push_back(static_cast<uint8_t>(p.deathDurationMs & 0xFF));
  data.push_back(static_cast<uint8_t>((p.deathDurationMs >> 8) & 0xFF));
  appendStringField(data, p.walkFwdPath, 255);
  appendStringField(data, p.walkBwdPath, 255);
  appendStringField(data, p.walkLeftPath, 255);
  appendStringField(data, p.walkRightPath, 255);
  appendStringField(data, p.runFwdPath, 255);
  appendStringField(data, p.runBwdPath, 255);
  appendStringField(data, p.runLeftPath, 255);
  appendStringField(data, p.runRightPath, 255);
  writePathList(p.castAnimPaths);
  writePathList(p.buffAnimPaths);
  writeF32(p.collisionRadius);
  writeF32(p.nameplateRadius);
  writeU32(p.portalInstanceTemplateId);
  data.push_back(p.npcRoleFlags);
  writeF32(p.walkRefSpeed);
  writeF32(p.runRefSpeed);
  appendStringField(data, p.spawnAnimPath, 255);
  appendStringField(data, p.reactionAnimsJson, kNpcReactionAnimsJsonMax);
  return data;
}

inline bool decodeNpcSpawnNotify(const std::vector<uint8_t>& data, NpcSpawnPayload& p) {
  if (data.size() < 37 || static_cast<MovementMsgType>(data[0]) != MovementMsgType::NpcSpawnNotify) return false;
  size_t off = 1;
  auto readU32 = [&]() -> uint32_t {
    uint32_t v = static_cast<uint32_t>(data[off]) | (static_cast<uint32_t>(data[off + 1]) << 8)
      | (static_cast<uint32_t>(data[off + 2]) << 16) | (static_cast<uint32_t>(data[off + 3]) << 24);
    off += 4;
    return v;
  };
  auto readI32 = [&]() -> int32_t { return static_cast<int32_t>(readU32()); };
  auto readF32 = [&]() -> float {
    uint32_t u = readU32();
    float f;
    std::memcpy(&f, &u, sizeof(f));
    return f;
  };
  p.npcId = readU32();
  p.templateId = readU32();
  p.x = readF32();
  p.y = readF32();
  p.z = readF32();
  p.yaw = readF32();
  p.currentHealth = readI32();
  p.maxHealth = readI32();
  p.level = readU32();
  if (!readStringField(data, off, p.npcName, 100)) return false;
  if (!readStringField(data, off, p.skeletalMeshPath, 255)) return false;
  if (!readStringField(data, off, p.animBlueprintPath, 255)) return false;
  if (off < data.size()) {
    p.flags = data[off++];
    if (off + 4 <= data.size()) {
      p.interactionRadius = readF32();
    }
    if (off + 4 <= data.size()) {
      p.vendorId = readU32();
    }
    if (off + 4 <= data.size()) {
      p.meshScale = readF32();
    }
    if (off < data.size()) {
      if (!readStringField(data, off, p.rightHandMeshPath, 255)) return false;
    }
    if (off < data.size()) {
      if (!readStringField(data, off, p.leftHandMeshPath, 255)) return false;
    }
    auto readHand = [&](NpcHandAttachOffset& h) {
      if (off + 28 > data.size()) return;
      h.x = readF32();
      h.y = readF32();
      h.z = readF32();
      h.pitch = readF32();
      h.yaw = readF32();
      h.roll = readF32();
      h.scale = readF32();
      if (h.scale <= 0.01f) h.scale = 1.f;
    };
    readHand(p.rightHandOffset);
    readHand(p.leftHandOffset);
    auto readPathList = [&](std::vector<std::string>& out) {
      out.clear();
      if (off >= data.size()) return;
      const uint8_t count = data[off++];
      out.reserve(count);
      for (uint8_t i = 0; i < count; ++i) {
        std::string path;
        if (!readStringField(data, off, path, 255)) return;
        out.push_back(std::move(path));
      }
    };
    if (off < data.size()) {
      readPathList(p.attackAnimPaths);
      readPathList(p.hitAnimPaths);
      if (off < data.size()) {
        if (!readStringField(data, off, p.deathAnimPath, 255)) return false;
      }
      if (off < data.size()) {
        if (!readStringField(data, off, p.skillAnimPath, 255)) return false;
      }
      if (off < data.size()) {
        if (!readStringField(data, off, p.idleAnimPath, 255)) return false;
      }
      if (off < data.size()) {
        if (!readStringField(data, off, p.walkAnimPath, 255)) return false;
      }
      if (off + 2 <= data.size()) {
        p.deathDurationMs = static_cast<uint16_t>(data[off] | (static_cast<uint16_t>(data[off + 1]) << 8));
        off += 2;
      }
      if (off < data.size()) {
        if (!readStringField(data, off, p.walkFwdPath, 255)) return false;
        if (off < data.size() && !readStringField(data, off, p.walkBwdPath, 255)) return false;
        if (off < data.size() && !readStringField(data, off, p.walkLeftPath, 255)) return false;
        if (off < data.size() && !readStringField(data, off, p.walkRightPath, 255)) return false;
        if (off < data.size() && !readStringField(data, off, p.runFwdPath, 255)) return false;
        if (off < data.size() && !readStringField(data, off, p.runBwdPath, 255)) return false;
        if (off < data.size() && !readStringField(data, off, p.runLeftPath, 255)) return false;
        if (off < data.size() && !readStringField(data, off, p.runRightPath, 255)) return false;
        if (off < data.size()) readPathList(p.castAnimPaths);
        if (off < data.size()) readPathList(p.buffAnimPaths);
      }
    }
  }
  if (off + 4 <= data.size()) {
    p.collisionRadius = readF32();
    if (p.collisionRadius < 1.f) p.collisionRadius = 42.f;
  }
  if (off + 4 <= data.size()) {
    p.nameplateRadius = readF32();
    if (p.nameplateRadius < 1.f) p.nameplateRadius = 2000.f;
  }
  if (off + 4 <= data.size()) {
    p.portalInstanceTemplateId = static_cast<uint32_t>(data[off]) | (static_cast<uint32_t>(data[off + 1]) << 8) |
                                 (static_cast<uint32_t>(data[off + 2]) << 16) |
                                 (static_cast<uint32_t>(data[off + 3]) << 24);
    off += 4;
  }
  if (off < data.size()) p.npcRoleFlags = data[off++];
  if (off + 8 <= data.size()) {
    p.walkRefSpeed = readF32();
    p.runRefSpeed = readF32();
  }
  if (off < data.size() && !readStringField(data, off, p.spawnAnimPath, 255)) p.spawnAnimPath.clear();
  if (off < data.size() &&
      !readStringField(data, off, p.reactionAnimsJson, kNpcReactionAnimsJsonMax)) {
    p.reactionAnimsJson.clear();
  }
  return true;
}

inline std::vector<uint8_t> encodeNpcDespawnNotify(const NpcDespawnPayload& p) {
  std::vector<uint8_t> data;
  data.reserve(6);
  data.push_back(static_cast<uint8_t>(MovementMsgType::NpcDespawnNotify));
  data.push_back(static_cast<uint8_t>(p.npcId & 0xFF));
  data.push_back(static_cast<uint8_t>((p.npcId >> 8) & 0xFF));
  data.push_back(static_cast<uint8_t>((p.npcId >> 16) & 0xFF));
  data.push_back(static_cast<uint8_t>((p.npcId >> 24) & 0xFF));
  data.push_back(p.reason);
  return data;
}

inline bool decodeNpcDespawnNotify(const std::vector<uint8_t>& data, NpcDespawnPayload& p) {
  if (data.size() < 6 || static_cast<MovementMsgType>(data[0]) != MovementMsgType::NpcDespawnNotify) return false;
  p.npcId = static_cast<uint32_t>(data[1]) | (static_cast<uint32_t>(data[2]) << 8)
    | (static_cast<uint32_t>(data[3]) << 16) | (static_cast<uint32_t>(data[4]) << 24);
  p.reason = data[5];
  return true;
}

inline std::vector<uint8_t> encodeNpcStateUpdate(const NpcStatePayload& p) {
  std::vector<uint8_t> data;
  data.reserve(35);
  data.push_back(static_cast<uint8_t>(MovementMsgType::NpcStateUpdate));
  auto writeU32 = [&data](uint32_t v) {
    data.push_back(static_cast<uint8_t>(v & 0xFF));
    data.push_back(static_cast<uint8_t>((v >> 8) & 0xFF));
    data.push_back(static_cast<uint8_t>((v >> 16) & 0xFF));
    data.push_back(static_cast<uint8_t>((v >> 24) & 0xFF));
  };
  auto writeI32 = [&writeU32](int32_t v) { writeU32(static_cast<uint32_t>(v)); };
  auto writeF32 = [&data](float f) {
    uint32_t u;
    std::memcpy(&u, &f, sizeof(u));
    data.push_back(static_cast<uint8_t>(u & 0xFF));
    data.push_back(static_cast<uint8_t>((u >> 8) & 0xFF));
    data.push_back(static_cast<uint8_t>((u >> 16) & 0xFF));
    data.push_back(static_cast<uint8_t>((u >> 24) & 0xFF));
  };
  writeU32(p.npcId);
  writeI32(p.currentHealth);
  writeI32(p.maxHealth);
  writeF32(p.x);
  writeF32(p.y);
  writeF32(p.z);
  writeF32(p.yaw);
  data.push_back(p.aiState);
  writeU32(p.serverMs);  // M5: trailing (bytes 30..33)
  data.push_back(p.flags);  // M5: trailing (byte 34)
  return data;
}

inline bool decodeNpcStateUpdate(const std::vector<uint8_t>& data, NpcStatePayload& p) {
  if (data.size() < 29 || static_cast<MovementMsgType>(data[0]) != MovementMsgType::NpcStateUpdate) return false;
  size_t off = 1;
  auto readU32 = [&]() -> uint32_t {
    uint32_t v = static_cast<uint32_t>(data[off]) | (static_cast<uint32_t>(data[off + 1]) << 8)
      | (static_cast<uint32_t>(data[off + 2]) << 16) | (static_cast<uint32_t>(data[off + 3]) << 24);
    off += 4;
    return v;
  };
  auto readI32 = [&]() -> int32_t { return static_cast<int32_t>(readU32()); };
  auto readF32 = [&]() -> float {
    uint32_t u = readU32();
    float f;
    std::memcpy(&f, &u, sizeof(f));
    return f;
  };
  p.npcId = readU32();
  p.currentHealth = readI32();
  p.maxHealth = readI32();
  p.x = readF32();
  p.y = readF32();
  p.z = readF32();
  p.yaw = readF32();
  p.aiState = (off < data.size()) ? data[off] : 0;
  ++off;
  // M5: serverMs trailing; frame antigo (29/30 B) fica sem timestamp.
  p.hasServerMs = data.size() >= off + 4;
  p.serverMs = p.hasServerMs ? readU32() : 0;
  p.hasFlags = p.hasServerMs && off < data.size();
  p.flags = p.hasFlags ? data[off] : 0;
  return true;
}

inline std::vector<uint8_t> encodeNpcCombatEvent(const NpcCombatEventPayload& p) {
  std::vector<uint8_t> data;
  data.reserve(16);
  data.push_back(static_cast<uint8_t>(MovementMsgType::NpcCombatEvent));
  auto writeU32 = [&data](uint32_t v) {
    data.push_back(static_cast<uint8_t>(v & 0xFF));
    data.push_back(static_cast<uint8_t>((v >> 8) & 0xFF));
    data.push_back(static_cast<uint8_t>((v >> 16) & 0xFF));
    data.push_back(static_cast<uint8_t>((v >> 24) & 0xFF));
  };
  auto writeI32 = [&writeU32](int32_t v) { writeU32(static_cast<uint32_t>(v)); };
  writeU32(p.npcId);
  writeU32(p.sourcePlayerId);
  writeI32(p.delta);
  data.push_back(p.reason);
  data.push_back(p.isCrit);
  data.push_back(p.isDouble);
  data.push_back(p.animIndex);
  if (p.impactShakeTenths > 0 || p.hitStopMs > 0 || p.positionFlag > 0) {
    data.push_back(p.impactShakeTenths);
    data.push_back(p.hitStopMs);
    if (p.positionFlag > 0) data.push_back(p.positionFlag);
  }
  return data;
}

inline bool decodeNpcCombatEvent(const std::vector<uint8_t>& data, NpcCombatEventPayload& p) {
  if (data.size() < 15 || static_cast<MovementMsgType>(data[0]) != MovementMsgType::NpcCombatEvent) return false;
  size_t off = 1;
  auto readU32 = [&]() -> uint32_t {
    uint32_t v = static_cast<uint32_t>(data[off]) | (static_cast<uint32_t>(data[off + 1]) << 8)
      | (static_cast<uint32_t>(data[off + 2]) << 16) | (static_cast<uint32_t>(data[off + 3]) << 24);
    off += 4;
    return v;
  };
  p.npcId = readU32();
  p.sourcePlayerId = readU32();
  p.delta = static_cast<int32_t>(readU32());
  p.reason = data[off++];
  p.isCrit = data[off++];
  p.isDouble = (data.size() > off) ? data[off++] : 0;
  p.animIndex = (data.size() > off) ? data[off++] : 255;
  p.impactShakeTenths = 0;
  p.hitStopMs = 0;
  p.positionFlag = 0;
  if (off + 2 <= data.size()) {
    p.impactShakeTenths = data[off++];
    p.hitStopMs = data[off++];
    if (off < data.size()) p.positionFlag = data[off++];
  }
  return true;
}

inline std::vector<uint8_t> encodeCombatControlState(const CombatControlStatePayload& p) {
  std::vector<uint8_t> data;
  data.reserve(9);
  data.push_back(static_cast<uint8_t>(MovementMsgType::CombatControlState));
  data.push_back(static_cast<uint8_t>(p.targetId & 0xFF));
  data.push_back(static_cast<uint8_t>((p.targetId >> 8) & 0xFF));
  data.push_back(static_cast<uint8_t>((p.targetId >> 16) & 0xFF));
  data.push_back(static_cast<uint8_t>((p.targetId >> 24) & 0xFF));
  data.push_back(p.targetType);
  data.push_back(p.flags);
  data.push_back(static_cast<uint8_t>(p.movementSpeedPercent & 0xFF));
  data.push_back(static_cast<uint8_t>((p.movementSpeedPercent >> 8) & 0xFF));
  return data;
}

inline std::vector<uint8_t> encodeSkillBuffSync(const SkillBuffSyncPayload& p) {
  std::vector<uint8_t> data;
  data.reserve(96);
  data.push_back(static_cast<uint8_t>(MovementMsgType::SkillBuffSync));
  auto writeU32 = [&data](uint32_t v) {
    data.push_back(static_cast<uint8_t>(v & 0xFF));
    data.push_back(static_cast<uint8_t>((v >> 8) & 0xFF));
    data.push_back(static_cast<uint8_t>((v >> 16) & 0xFF));
    data.push_back(static_cast<uint8_t>((v >> 24) & 0xFF));
  };
  auto writeU64 = [&data](uint64_t v) {
    for (int i = 0; i < 8; ++i) {
      data.push_back(static_cast<uint8_t>((v >> (i * 8)) & 0xFF));
    }
  };
  auto writeI32 = [&writeU32](int32_t v) { writeU32(static_cast<uint32_t>(v)); };
  auto writeI16 = [&data](int16_t v) {
    data.push_back(static_cast<uint8_t>(v & 0xFF));
    data.push_back(static_cast<uint8_t>((v >> 8) & 0xFF));
  };
  data.push_back(p.action);
  writeU32(p.targetPlayerId);
  writeU64(p.buffId);
  writeU32(p.skillId);
  data.push_back(p.buffType);
  data.push_back(p.stacks);
  writeI32(p.valueFlat);
  writeI16(p.valuePercent);
  writeU64(static_cast<uint64_t>(p.expiresAtMs));
  writeU32(p.durationMs);
  appendStringField(data, p.targetStat, 32);
  appendStringField(data, p.skillName, 64);
  appendStringField(data, p.iconPath, 128);
  data.push_back(p.targetType);
  appendStringField(data, p.effectType, 16);
  appendStringField(data, p.buffVfxPath, 512);
  return data;
}

inline bool decodeSkillBuffSync(const std::vector<uint8_t>& data, SkillBuffSyncPayload& p) {
  if (data.size() < 30 || static_cast<MovementMsgType>(data[0]) != MovementMsgType::SkillBuffSync) {
    return false;
  }
  size_t off = 1;
  auto readU32 = [&]() -> uint32_t {
    uint32_t v = static_cast<uint32_t>(data[off]) | (static_cast<uint32_t>(data[off + 1]) << 8) |
                 (static_cast<uint32_t>(data[off + 2]) << 16) | (static_cast<uint32_t>(data[off + 3]) << 24);
    off += 4;
    return v;
  };
  auto readU64 = [&]() -> uint64_t {
    uint64_t v = 0;
    for (int i = 0; i < 8; ++i) {
      v |= static_cast<uint64_t>(data[off + i]) << (i * 8);
    }
    off += 8;
    return v;
  };
  auto readI16 = [&]() -> int16_t {
    int16_t v = static_cast<int16_t>(static_cast<uint16_t>(data[off]) |
                                       (static_cast<uint16_t>(data[off + 1]) << 8));
    off += 2;
    return v;
  };
  if (off >= data.size()) return false;
  p.action = data[off++];
  p.targetPlayerId = readU32();
  p.buffId = readU64();
  p.skillId = readU32();
  if (off + 1 >= data.size()) return false;
  p.buffType = data[off++];
  p.stacks = data[off++];
  p.valueFlat = static_cast<int32_t>(readU32());
  p.valuePercent = readI16();
  p.expiresAtMs = static_cast<int64_t>(readU64());
  p.durationMs = readU32();
  if (!readStringField(data, off, p.targetStat, 32)) return false;
  if (!readStringField(data, off, p.skillName, 64)) return false;
  if (!readStringField(data, off, p.iconPath, 128)) return false;
  p.targetType = (off < data.size()) ? data[off++] : 0;
  p.effectType.clear();
  p.buffVfxPath.clear();
  if (off < data.size()) {
    if (!readStringField(data, off, p.effectType, 16)) {
      p.effectType.clear();
    }
  }
  if (off < data.size()) {
    if (!readStringField(data, off, p.buffVfxPath, 512)) {
      p.buffVfxPath.clear();
    }
  }
  return true;
}

inline std::vector<uint8_t> encodeSkillCastRejected(const SkillCastRejectedPayload& p) {
  std::vector<uint8_t> data;
  data.reserve(32 + p.message.size());
  data.push_back(static_cast<uint8_t>(MovementMsgType::SkillCastRejected));
  auto writeU32 = [&data](uint32_t v) {
    data.push_back(static_cast<uint8_t>(v & 0xFF));
    data.push_back(static_cast<uint8_t>((v >> 8) & 0xFF));
    data.push_back(static_cast<uint8_t>((v >> 16) & 0xFF));
    data.push_back(static_cast<uint8_t>((v >> 24) & 0xFF));
  };
  writeU32(p.playerId);
  writeU32(p.skillId);
  data.push_back(p.reason);
  appendStringField(data, p.message, 128);
  return data;
}

inline bool decodeSkillCastRejected(const std::vector<uint8_t>& data, SkillCastRejectedPayload& p) {
  if (data.size() < 12 || static_cast<MovementMsgType>(data[0]) != MovementMsgType::SkillCastRejected) {
    return false;
  }
  size_t off = 1;
  auto readU32 = [&]() -> uint32_t {
    uint32_t v = static_cast<uint32_t>(data[off]) | (static_cast<uint32_t>(data[off + 1]) << 8) |
                 (static_cast<uint32_t>(data[off + 2]) << 16) | (static_cast<uint32_t>(data[off + 3]) << 24);
    off += 4;
    return v;
  };
  p.playerId = readU32();
  p.skillId = readU32();
  if (off >= data.size()) return false;
  p.reason = data[off++];
  if (!readStringField(data, off, p.message, 128)) return false;
  return true;
}

// Opcode 123: 21 bytes fixos. Só para o dono: o cliente ignora StateUpdate (2) do próprio
// player, então teleporte/blink do servidor precisa deste frame para mover o pawn local.
// Campo trailing [21] mode: 0 = teleporte direto; 1 = varrer o trajeto (blink/knockback),
// o cliente para antes de parede. Cliente antigo lê só os 21 primeiros bytes.
// Campo trailing [22] reason (M3): 0 = teleporte/skill/âncora; 1 = correção de dessincronia da zone
// (o cliente desliza em vez de pular quando a distância é pequena).
inline constexpr uint8_t kPositionCorrectionReasonTeleport = 0;
inline constexpr uint8_t kPositionCorrectionReasonDesync = 1;
inline std::vector<uint8_t> encodePlayerPositionCorrection(uint32_t playerId, float x, float y,
                                                           float z, float yaw, uint8_t mode = 0,
                                                           uint8_t reason = kPositionCorrectionReasonTeleport) {
  std::vector<uint8_t> data;
  data.reserve(23);
  data.push_back(static_cast<uint8_t>(MovementMsgType::PlayerPositionCorrection));
  auto writeU32 = [&data](uint32_t v) {
    for (int i = 0; i < 4; ++i) data.push_back(static_cast<uint8_t>((v >> (8 * i)) & 0xFF));
  };
  auto writeF32 = [&writeU32](float v) {
    uint32_t bits = 0;
    std::memcpy(&bits, &v, sizeof(float));
    writeU32(bits);
  };
  writeU32(playerId);
  writeF32(x);
  writeF32(y);
  writeF32(z);
  writeF32(yaw);
  data.push_back(mode);
  data.push_back(reason);
  return data;
}

// Opcode 122: 11 bytes fixos.
inline std::vector<uint8_t> encodeSkillCastInterrupted(const SkillCastInterruptedPayload& p) {
  std::vector<uint8_t> data;
  data.reserve(11);
  data.push_back(static_cast<uint8_t>(MovementMsgType::SkillCastInterrupted));
  data.push_back(p.sourceType);
  for (int i = 0; i < 4; ++i) data.push_back(static_cast<uint8_t>((p.sourceId >> (8 * i)) & 0xFF));
  for (int i = 0; i < 4; ++i) data.push_back(static_cast<uint8_t>((p.skillId >> (8 * i)) & 0xFF));
  data.push_back(p.reason);
  return data;
}

inline bool decodeSkillCastInterrupted(const std::vector<uint8_t>& data,
                                       SkillCastInterruptedPayload& p) {
  if (data.size() < 11 ||
      static_cast<MovementMsgType>(data[0]) != MovementMsgType::SkillCastInterrupted) {
    return false;
  }
  auto readU32 = [&data](size_t off) -> uint32_t {
    return static_cast<uint32_t>(data[off]) | (static_cast<uint32_t>(data[off + 1]) << 8) |
           (static_cast<uint32_t>(data[off + 2]) << 16) |
           (static_cast<uint32_t>(data[off + 3]) << 24);
  };
  p.sourceType = data[1];
  p.sourceId = readU32(2);
  p.skillId = readU32(6);
  p.reason = data[10];
  return true;
}

// Opcode 147: 33 bytes fixos.
inline std::vector<uint8_t> encodeActorDisplaced(const ActorDisplacedPayload& p) {
  std::vector<uint8_t> data;
  data.reserve(33);
  data.push_back(static_cast<uint8_t>(MovementMsgType::ActorDisplaced));
  data.push_back(p.targetType);
  for (int i = 0; i < 4; ++i) data.push_back(static_cast<uint8_t>((p.targetId >> (8 * i)) & 0xFF));
  data.push_back(p.kind);
  auto writeF32 = [&data](float f) {
    uint32_t u = 0;
    std::memcpy(&u, &f, sizeof(float));
    for (int i = 0; i < 4; ++i) data.push_back(static_cast<uint8_t>((u >> (8 * i)) & 0xFF));
  };
  writeF32(p.fromX);
  writeF32(p.fromY);
  writeF32(p.fromZ);
  writeF32(p.toX);
  writeF32(p.toY);
  writeF32(p.toZ);
  data.push_back(static_cast<uint8_t>(p.durationMs & 0xFF));
  data.push_back(static_cast<uint8_t>((p.durationMs >> 8) & 0xFF));
  return data;
}

inline bool decodeActorDisplaced(const std::vector<uint8_t>& data, ActorDisplacedPayload& p) {
  if (data.size() < 33 ||
      static_cast<MovementMsgType>(data[0]) != MovementMsgType::ActorDisplaced) {
    return false;
  }
  auto readU32 = [&data](size_t off) -> uint32_t {
    return static_cast<uint32_t>(data[off]) | (static_cast<uint32_t>(data[off + 1]) << 8) |
           (static_cast<uint32_t>(data[off + 2]) << 16) |
           (static_cast<uint32_t>(data[off + 3]) << 24);
  };
  auto readF32 = [&readU32](size_t off) -> float {
    const uint32_t u = readU32(off);
    float f = 0.f;
    std::memcpy(&f, &u, sizeof(float));
    return f;
  };
  p.targetType = data[1];
  p.targetId = readU32(2);
  p.kind = data[6];
  p.fromX = readF32(7);
  p.fromY = readF32(11);
  p.fromZ = readF32(15);
  p.toX = readF32(19);
  p.toY = readF32(23);
  p.toZ = readF32(27);
  p.durationMs = static_cast<uint16_t>(data[31] | (data[32] << 8));
  return true;
}

// Opcode 149: 5 bytes fixos.
inline std::vector<uint8_t> encodePlayerDashRequest(const PlayerDashRequestPayload& p) {
  std::vector<uint8_t> data;
  data.reserve(5);
  data.push_back(static_cast<uint8_t>(MovementMsgType::PlayerDashRequest));
  uint32_t u = 0;
  std::memcpy(&u, &p.yawDeg, sizeof(float));
  for (int i = 0; i < 4; ++i) data.push_back(static_cast<uint8_t>((u >> (8 * i)) & 0xFF));
  return data;
}

inline bool decodePlayerDashRequest(const std::vector<uint8_t>& data, PlayerDashRequestPayload& p) {
  if (data.size() < 5 ||
      static_cast<MovementMsgType>(data[0]) != MovementMsgType::PlayerDashRequest) {
    return false;
  }
  const uint32_t u = static_cast<uint32_t>(data[1]) | (static_cast<uint32_t>(data[2]) << 8) |
                     (static_cast<uint32_t>(data[3]) << 16) | (static_cast<uint32_t>(data[4]) << 24);
  std::memcpy(&p.yawDeg, &u, sizeof(float));
  return std::isfinite(p.yawDeg);
}

// Opcode 150: 10 bytes fixos.
inline std::vector<uint8_t> encodePlayerDashResult(const PlayerDashResultPayload& p) {
  std::vector<uint8_t> data;
  data.reserve(10);
  data.push_back(static_cast<uint8_t>(MovementMsgType::PlayerDashResult));
  data.push_back(p.status);
  for (int i = 0; i < 4; ++i) data.push_back(static_cast<uint8_t>((p.cooldownMs >> (8 * i)) & 0xFF));
  for (int i = 0; i < 4; ++i) {
    data.push_back(static_cast<uint8_t>((p.totalCooldownMs >> (8 * i)) & 0xFF));
  }
  return data;
}

inline bool decodePlayerDashResult(const std::vector<uint8_t>& data, PlayerDashResultPayload& p) {
  if (data.size() < 10 ||
      static_cast<MovementMsgType>(data[0]) != MovementMsgType::PlayerDashResult) {
    return false;
  }
  auto readU32 = [&data](size_t off) -> uint32_t {
    return static_cast<uint32_t>(data[off]) | (static_cast<uint32_t>(data[off + 1]) << 8) |
           (static_cast<uint32_t>(data[off + 2]) << 16) |
           (static_cast<uint32_t>(data[off + 3]) << 24);
  };
  p.status = data[1];
  p.cooldownMs = readU32(2);
  p.totalCooldownMs = readU32(6);
  return true;
}

inline std::vector<uint8_t> encodeExpGainNotify(const ExpGainNotifyPayload& p) {
  std::vector<uint8_t> data;
  data.reserve(26);
  data.push_back(static_cast<uint8_t>(MovementMsgType::ExpGainNotify));
  auto writeU32 = [&data](uint32_t v) {
    data.push_back(static_cast<uint8_t>(v & 0xFF));
    data.push_back(static_cast<uint8_t>((v >> 8) & 0xFF));
    data.push_back(static_cast<uint8_t>((v >> 16) & 0xFF));
    data.push_back(static_cast<uint8_t>((v >> 24) & 0xFF));
  };
  auto writeI64 = [&data](int64_t v) {
    for (int i = 0; i < 8; ++i) {
      data.push_back(static_cast<uint8_t>((static_cast<uint64_t>(v) >> (i * 8)) & 0xFF));
    }
  };
  writeU32(p.playerId);
  writeU32(static_cast<uint32_t>(p.expGained));
  writeI64(p.totalExp);
  writeU32(static_cast<uint32_t>(p.expForNext));
  data.push_back(p.progressPercent);
  writeU32(static_cast<uint32_t>(p.expInCurrentLevel));
  return data;
}

inline bool decodeExpGainNotify(const std::vector<uint8_t>& data, ExpGainNotifyPayload& p) {
  if (data.size() < 22 || static_cast<MovementMsgType>(data[0]) != MovementMsgType::ExpGainNotify) {
    return false;
  }
  size_t off = 1;
  auto readU32 = [&]() -> uint32_t {
    uint32_t v = static_cast<uint32_t>(data[off]) | (static_cast<uint32_t>(data[off + 1]) << 8) |
                 (static_cast<uint32_t>(data[off + 2]) << 16) | (static_cast<uint32_t>(data[off + 3]) << 24);
    off += 4;
    return v;
  };
  auto readI32 = [&]() -> int32_t { return static_cast<int32_t>(readU32()); };
  auto readI64 = [&]() -> int64_t {
    int64_t v = 0;
    for (int i = 0; i < 8; ++i) {
      v |= static_cast<int64_t>(data[off + i]) << (i * 8);
    }
    off += 8;
    return v;
  };
  p.playerId = readU32();
  p.expGained = readI32();
  p.totalExp = readI64();
  p.expForNext = readI32();
  if (off >= data.size()) return false;
  p.progressPercent = data[off++];
  p.expInCurrentLevel = 0;
  if (data.size() >= off + 4) {
    p.expInCurrentLevel = readI32();
  }
  return true;
}

inline std::vector<uint8_t> encodeLevelUpNotify(const LevelUpNotifyPayload& p) {
  std::vector<uint8_t> data;
  data.reserve(14);
  data.push_back(static_cast<uint8_t>(MovementMsgType::LevelUpNotify));
  auto writeU32 = [&data](uint32_t v) {
    data.push_back(static_cast<uint8_t>(v & 0xFF));
    data.push_back(static_cast<uint8_t>((v >> 8) & 0xFF));
    data.push_back(static_cast<uint8_t>((v >> 16) & 0xFF));
    data.push_back(static_cast<uint8_t>((v >> 24) & 0xFF));
  };
  auto writeU16 = [&data](uint16_t v) {
    data.push_back(static_cast<uint8_t>(v & 0xFF));
    data.push_back(static_cast<uint8_t>((v >> 8) & 0xFF));
  };
  writeU32(p.playerId);
  writeU32(p.newLevel);
  data.push_back(p.levelsGained);
  writeU16(p.statPointsGained);
  writeU16(p.skillPointsAvail);
  return data;
}

inline bool decodeLevelUpNotify(const std::vector<uint8_t>& data, LevelUpNotifyPayload& p) {
  if (data.size() < 14 || static_cast<MovementMsgType>(data[0]) != MovementMsgType::LevelUpNotify) {
    return false;
  }
  size_t off = 1;
  auto readU32 = [&]() -> uint32_t {
    uint32_t v = static_cast<uint32_t>(data[off]) | (static_cast<uint32_t>(data[off + 1]) << 8) |
                 (static_cast<uint32_t>(data[off + 2]) << 16) | (static_cast<uint32_t>(data[off + 3]) << 24);
    off += 4;
    return v;
  };
  auto readU16 = [&]() -> uint16_t {
    uint16_t v = static_cast<uint16_t>(data[off]) | (static_cast<uint16_t>(data[off + 1]) << 8);
    off += 2;
    return v;
  };
  p.playerId = readU32();
  p.newLevel = readU32();
  if (off >= data.size()) return false;
  p.levelsGained = data[off++];
  p.statPointsGained = readU16();
  p.skillPointsAvail = readU16();
  return true;
}

inline std::vector<uint8_t> encodeNpcBuffSnapshotRequest(uint32_t npcInstanceId) {
  std::vector<uint8_t> data;
  data.reserve(5);
  data.push_back(static_cast<uint8_t>(MovementMsgType::NpcBuffSnapshotRequest));
  data.push_back(static_cast<uint8_t>(npcInstanceId & 0xFF));
  data.push_back(static_cast<uint8_t>((npcInstanceId >> 8) & 0xFF));
  data.push_back(static_cast<uint8_t>((npcInstanceId >> 16) & 0xFF));
  data.push_back(static_cast<uint8_t>((npcInstanceId >> 24) & 0xFF));
  return data;
}

inline bool decodeNpcBuffSnapshotRequest(const std::vector<uint8_t>& data, uint32_t& npcInstanceId) {
  if (data.size() < 5 || static_cast<MovementMsgType>(data[0]) != MovementMsgType::NpcBuffSnapshotRequest) {
    return false;
  }
  npcInstanceId = static_cast<uint32_t>(data[1]) | (static_cast<uint32_t>(data[2]) << 8) |
                  (static_cast<uint32_t>(data[3]) << 16) | (static_cast<uint32_t>(data[4]) << 24);
  return npcInstanceId > 0;
}

inline std::vector<uint8_t> encodeSessionAuthNotify(const std::string& token) {
  std::vector<uint8_t> data;
  data.reserve(3 + token.size());
  data.push_back(static_cast<uint8_t>(MovementMsgType::SessionAuthNotify));
  const size_t capped = token.size() > 4096 ? 4096 : token.size();
  const uint16_t len = static_cast<uint16_t>(capped);
  data.push_back(static_cast<uint8_t>(len & 0xFF));
  data.push_back(static_cast<uint8_t>((len >> 8) & 0xFF));
  data.insert(data.end(), token.begin(), token.begin() + static_cast<std::ptrdiff_t>(capped));
  return data;
}

inline bool decodeSessionAuthNotify(const std::vector<uint8_t>& data, std::string& outToken) {
  if (data.size() < 3 || static_cast<MovementMsgType>(data[0]) != MovementMsgType::SessionAuthNotify) return false;
  const uint16_t len = static_cast<uint16_t>(data[1]) | (static_cast<uint16_t>(data[2]) << 8);
  if (data.size() < 3u + len) return false;
  outToken.assign(reinterpret_cast<const char*>(data.data() + 3), len);
  return !outToken.empty();
}

/** Tamanho do ticket de troca de canal: 32 bytes aleatórios em hex. */
constexpr size_t kTransferTicketHexLen = 64;

/**
 * 109 com o campo trailing da Fase 1: [type][u16 len][token][u16 len][ticket].
 * Frame antigo (sem ticket) devolve outTicket vazio = login normal. Ticket fora do formato
 * (tamanho diferente de 64 ou não-hex) também volta vazio: o servidor trata como login normal.
 */
inline bool decodeSessionAuthNotify(const std::vector<uint8_t>& data, std::string& outToken, std::string& outTicket) {
  outTicket.clear();
  if (!decodeSessionAuthNotify(data, outToken)) return false;
  size_t off = 3u + outToken.size();
  if (off + 2 > data.size()) return true;  // frame antigo
  std::string ticket;
  if (!readStringField(data, off, ticket, kTransferTicketHexLen)) return true;
  if (ticket.size() != kTransferTicketHexLen) return true;
  for (char c : ticket) {
    const bool hex = (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f');
    if (!hex) return true;
  }
  outTicket = std::move(ticket);
  return true;
}

inline std::vector<uint8_t> encodeSessionAuthNotify(const std::string& token, const std::string& ticket) {
  auto data = encodeSessionAuthNotify(token);
  appendStringField(data, ticket, kTransferTicketHexLen);
  return data;
}

// ---- Canais (141-144) ----

/** Faixa de lotação enviada ao cliente (sem CCU exato: não ajuda farmer a achar canal vazio). */
enum class ChannelLoad : uint8_t { Empty = 0, Normal = 1, Busy = 2, Full = 3 };

/** flags do 142 */
constexpr uint8_t kChannelFlagParty = 0x01;
constexpr uint8_t kChannelFlagGuild = 0x02;
constexpr uint8_t kChannelFlagFriend = 0x04;

struct ChannelListEntry {
  uint32_t serverId = 0;
  uint16_t channelNo = 0;
  uint8_t load = 0;
  uint8_t flags = 0;
  uint8_t isCurrent = 0;
};

/**
 * Motivo do 143 (o servidor confere; motivo falso conta como "lista").
 * Arena (4) é só do servidor: a viagem até o servidor de arena e a volta (etapa A da arena).
 * O decoder do 143 corta tudo acima de Friend, então o cliente nunca pede viagem entre mapas.
 */
enum class ChannelSwitchReason : uint8_t { List = 0, Party = 1, Guild = 2, Friend = 3, Arena = 4 };

/** Limite do levelPath do 144 (soft path /Game/...). */
constexpr size_t kLevelPathMaxLen = 256;

/** status do 144 */
enum class ChannelSwitchStatus : uint8_t {
  Ok = 0,
  InCombat = 1,
  Cooldown = 2,
  Full = 3,
  Busy = 4,          // instância, duelo, troca, loja, morto, CC, conjurando
  TargetOffline = 5,
  Error = 6
};

inline std::vector<uint8_t> encodeChannelList(const std::vector<ChannelListEntry>& entries) {
  std::vector<uint8_t> data;
  const size_t n = entries.size() > 64 ? 64 : entries.size();
  data.reserve(3 + n * 9);
  data.push_back(static_cast<uint8_t>(MovementMsgType::ChannelList));
  data.push_back(static_cast<uint8_t>(n & 0xFF));
  data.push_back(static_cast<uint8_t>((n >> 8) & 0xFF));
  for (size_t i = 0; i < n; ++i) {
    const auto& e = entries[i];
    for (int b = 0; b < 4; ++b) data.push_back(static_cast<uint8_t>((e.serverId >> (8 * b)) & 0xFF));
    data.push_back(static_cast<uint8_t>(e.channelNo & 0xFF));
    data.push_back(static_cast<uint8_t>((e.channelNo >> 8) & 0xFF));
    data.push_back(e.load);
    data.push_back(e.flags);
    data.push_back(e.isCurrent);
  }
  return data;
}

inline bool decodeChannelList(const std::vector<uint8_t>& data, std::vector<ChannelListEntry>& out) {
  out.clear();
  if (data.size() < 3 || static_cast<MovementMsgType>(data[0]) != MovementMsgType::ChannelList) return false;
  const uint16_t n = static_cast<uint16_t>(data[1]) | (static_cast<uint16_t>(data[2]) << 8);
  if (n > 64 || data.size() < 3u + static_cast<size_t>(n) * 9u) return false;
  size_t off = 3;
  for (uint16_t i = 0; i < n; ++i) {
    ChannelListEntry e;
    e.serverId = static_cast<uint32_t>(data[off]) | (static_cast<uint32_t>(data[off + 1]) << 8) |
                 (static_cast<uint32_t>(data[off + 2]) << 16) | (static_cast<uint32_t>(data[off + 3]) << 24);
    e.channelNo = static_cast<uint16_t>(data[off + 4]) | (static_cast<uint16_t>(data[off + 5]) << 8);
    e.load = data[off + 6];
    e.flags = data[off + 7];
    e.isCurrent = data[off + 8];
    off += 9;
    out.push_back(e);
  }
  return true;
}

inline std::vector<uint8_t> encodeChannelSwitchRequest(uint32_t targetServerId, uint8_t reason) {
  std::vector<uint8_t> data;
  data.push_back(static_cast<uint8_t>(MovementMsgType::ChannelSwitchRequest));
  for (int b = 0; b < 4; ++b) data.push_back(static_cast<uint8_t>((targetServerId >> (8 * b)) & 0xFF));
  data.push_back(reason);
  return data;
}

inline bool decodeChannelSwitchRequest(const std::vector<uint8_t>& data, uint32_t& outTargetServerId,
                                       uint8_t& outReason) {
  if (data.size() < 6 || static_cast<MovementMsgType>(data[0]) != MovementMsgType::ChannelSwitchRequest) {
    return false;
  }
  outTargetServerId = static_cast<uint32_t>(data[1]) | (static_cast<uint32_t>(data[2]) << 8) |
                      (static_cast<uint32_t>(data[3]) << 16) | (static_cast<uint32_t>(data[4]) << 24);
  outReason = data[5] <= static_cast<uint8_t>(ChannelSwitchReason::Friend) ? data[5] : 0;
  return outTargetServerId != 0;
}

/**
 * 144: [status][cooldown:u16][url][ticket] + trailing [levelPath] (arena etapa A).
 * levelPath só vai quando o destino é outro mapa: o cliente abre esse level e conecta com o ticket.
 * Sem levelPath o frame fica igual ao antigo (troca de canal no mesmo level).
 */
inline std::vector<uint8_t> encodeChannelSwitchResult(ChannelSwitchStatus status, uint16_t cooldownSeconds,
                                                      const std::string& url, const std::string& ticket,
                                                      const std::string& levelPath = std::string()) {
  std::vector<uint8_t> data;
  data.reserve(10 + url.size() + ticket.size() + levelPath.size());
  data.push_back(static_cast<uint8_t>(MovementMsgType::ChannelSwitchResult));
  data.push_back(static_cast<uint8_t>(status));
  data.push_back(static_cast<uint8_t>(cooldownSeconds & 0xFF));
  data.push_back(static_cast<uint8_t>((cooldownSeconds >> 8) & 0xFF));
  appendStringField(data, url, 256);
  appendStringField(data, ticket, kTransferTicketHexLen);
  if (!levelPath.empty()) appendStringField(data, levelPath, kLevelPathMaxLen);
  return data;
}

inline bool decodeChannelSwitchResult(const std::vector<uint8_t>& data, uint8_t& outStatus,
                                      uint16_t& outCooldownSeconds, std::string& outUrl, std::string& outTicket,
                                      std::string* outLevelPath = nullptr) {
  if (outLevelPath) outLevelPath->clear();
  if (data.size() < 8 || static_cast<MovementMsgType>(data[0]) != MovementMsgType::ChannelSwitchResult) return false;
  outStatus = data[1];
  outCooldownSeconds = static_cast<uint16_t>(data[2]) | (static_cast<uint16_t>(data[3]) << 8);
  size_t off = 4;
  if (!readStringField(data, off, outUrl, 256)) return false;
  if (!readStringField(data, off, outTicket, kTransferTicketHexLen)) return false;
  // Trailing opcional: frame antigo (ou troca no mesmo mapa) termina aqui.
  if (outLevelPath && off + 2 <= data.size() && !readStringField(data, off, *outLevelPath, kLevelPathMaxLen)) {
    outLevelPath->clear();
  }
  return true;
}

/** 145: fase da checagem de saída (lista de personagens / logout). */
enum class LeaveCheckPhase : uint8_t { Start = 0, Final = 1 };

inline bool decodeLeaveCheckRequest(const std::vector<uint8_t>& data, uint8_t& outPhase) {
  if (data.size() < 2 || static_cast<MovementMsgType>(data[0]) != MovementMsgType::LeaveCheckRequest) return false;
  if (data[1] > static_cast<uint8_t>(LeaveCheckPhase::Final)) return false;
  outPhase = data[1];
  return true;
}

/** 146: seconds = contagem a cumprir (fase Start Ok) ou espera do combate (InCombat). */
inline std::vector<uint8_t> encodeLeaveCheckResult(uint8_t phase, ChannelSwitchStatus status, uint16_t seconds) {
  std::vector<uint8_t> data;
  data.reserve(5);
  data.push_back(static_cast<uint8_t>(MovementMsgType::LeaveCheckResult));
  data.push_back(phase);
  data.push_back(static_cast<uint8_t>(status));
  data.push_back(static_cast<uint8_t>(seconds & 0xFF));
  data.push_back(static_cast<uint8_t>((seconds >> 8) & 0xFF));
  return data;
}

inline std::vector<uint8_t> encodeSessionRevokedNotify(SessionRevokeReason reason, const std::string& message) {
  std::vector<uint8_t> data;
  data.reserve(4 + message.size());
  data.push_back(static_cast<uint8_t>(MovementMsgType::SessionRevokedNotify));
  data.push_back(static_cast<uint8_t>(reason));
  const size_t capped = message.size() > 512 ? 512 : message.size();
  const uint16_t len = static_cast<uint16_t>(capped);
  data.push_back(static_cast<uint8_t>(len & 0xFF));
  data.push_back(static_cast<uint8_t>((len >> 8) & 0xFF));
  data.insert(data.end(), message.begin(), message.begin() + static_cast<std::ptrdiff_t>(capped));
  return data;
}

inline bool decodeSessionRevokedNotify(const std::vector<uint8_t>& data, uint8_t& outReason, std::string& outMessage) {
  if (data.size() < 4 || static_cast<MovementMsgType>(data[0]) != MovementMsgType::SessionRevokedNotify) return false;
  outReason = data[1];
  const uint16_t len = static_cast<uint16_t>(data[2]) | (static_cast<uint16_t>(data[3]) << 8);
  if (data.size() < 4u + len) return false;
  outMessage.assign(reinterpret_cast<const char*>(data.data() + 4), len);
  return true;
}

// ---- Loot window (111–115) ----
// 111: [type][corpseId:u64][npcTemplateId:u32][npcInstanceId:u32][count:u8]
//      repeating count× [slot:u8][kind:u8][itemId:u32][qty:u32]
// 112: [type][corpseId:u64][reason:u8]
// 113: [type][corpseId:u64][slot:u8]
// 114: [type][corpseId:u64]
// 115: [type][corpseId:u64][playerGold:i64][invChanged:u8][count:u8] + slots...

inline void appendLootU64(std::vector<uint8_t>& data, uint64_t v) {
  for (int i = 0; i < 8; ++i) {
    data.push_back(static_cast<uint8_t>((v >> (i * 8)) & 0xFF));
  }
}

inline void appendLootU32(std::vector<uint8_t>& data, uint32_t v) {
  data.push_back(static_cast<uint8_t>(v & 0xFF));
  data.push_back(static_cast<uint8_t>((v >> 8) & 0xFF));
  data.push_back(static_cast<uint8_t>((v >> 16) & 0xFF));
  data.push_back(static_cast<uint8_t>((v >> 24) & 0xFF));
}

inline void appendLootI64(std::vector<uint8_t>& data, int64_t v) {
  appendLootU64(data, static_cast<uint64_t>(v));
}

inline uint64_t readLootU64(const std::vector<uint8_t>& data, size_t& off) {
  uint64_t v = 0;
  for (int i = 0; i < 8; ++i) {
    v |= (static_cast<uint64_t>(data[off + static_cast<size_t>(i)]) << (i * 8));
  }
  off += 8;
  return v;
}

inline uint32_t readLootU32(const std::vector<uint8_t>& data, size_t& off) {
  uint32_t v = static_cast<uint32_t>(data[off]) | (static_cast<uint32_t>(data[off + 1]) << 8) |
               (static_cast<uint32_t>(data[off + 2]) << 16) | (static_cast<uint32_t>(data[off + 3]) << 24);
  off += 4;
  return v;
}

inline void appendLootSlots(std::vector<uint8_t>& data, const std::vector<LootSlotPayload>& slots) {
  const uint8_t count = static_cast<uint8_t>(slots.size() > 10 ? 10 : slots.size());
  data.push_back(count);
  for (uint8_t i = 0; i < count; ++i) {
    const auto& s = slots[i];
    data.push_back(s.slotIndex);
    data.push_back(s.kind);
    appendLootU32(data, s.itemTemplateId);
    appendLootU32(data, s.quantity);
  }
}

inline bool readLootSlots(const std::vector<uint8_t>& data, size_t& off, std::vector<LootSlotPayload>& slots) {
  if (off >= data.size()) return false;
  const uint8_t count = data[off++];
  slots.clear();
  slots.reserve(count);
  for (uint8_t i = 0; i < count; ++i) {
    if (off + 10 > data.size()) return false;
    LootSlotPayload s;
    s.slotIndex = data[off++];
    s.kind = data[off++];
    s.itemTemplateId = readLootU32(data, off);
    s.quantity = readLootU32(data, off);
    slots.push_back(s);
  }
  return true;
}

inline std::vector<uint8_t> encodeLootWindowOpen(const LootWindowOpenPayload& p) {
  std::vector<uint8_t> data;
  data.reserve(1 + 8 + 4 + 4 + 1 + p.slots.size() * 10);
  data.push_back(static_cast<uint8_t>(MovementMsgType::LootWindowOpen));
  appendLootU64(data, p.corpseId);
  appendLootU32(data, p.npcTemplateId);
  appendLootU32(data, p.npcInstanceId);
  appendLootSlots(data, p.slots);
  return data;
}

inline bool decodeLootWindowOpen(const std::vector<uint8_t>& data, LootWindowOpenPayload& p) {
  if (data.size() < 18 || static_cast<MovementMsgType>(data[0]) != MovementMsgType::LootWindowOpen) return false;
  size_t off = 1;
  p.corpseId = readLootU64(data, off);
  p.npcTemplateId = readLootU32(data, off);
  p.npcInstanceId = readLootU32(data, off);
  return readLootSlots(data, off, p.slots);
}

inline std::vector<uint8_t> encodeLootWindowClose(const LootWindowClosePayload& p) {
  std::vector<uint8_t> data;
  data.reserve(10);
  data.push_back(static_cast<uint8_t>(MovementMsgType::LootWindowClose));
  appendLootU64(data, p.corpseId);
  data.push_back(p.reason);
  return data;
}

inline bool decodeLootWindowClose(const std::vector<uint8_t>& data, LootWindowClosePayload& p) {
  if (data.size() < 10 || static_cast<MovementMsgType>(data[0]) != MovementMsgType::LootWindowClose) return false;
  size_t off = 1;
  p.corpseId = readLootU64(data, off);
  p.reason = data[off];
  return true;
}

inline std::vector<uint8_t> encodeLootTakeItem(const LootTakeItemPayload& p) {
  std::vector<uint8_t> data;
  data.reserve(10);
  data.push_back(static_cast<uint8_t>(MovementMsgType::LootTakeItem));
  appendLootU64(data, p.corpseId);
  data.push_back(p.slotIndex);
  return data;
}

inline bool decodeLootTakeItem(const std::vector<uint8_t>& data, LootTakeItemPayload& p) {
  if (data.size() < 10 || static_cast<MovementMsgType>(data[0]) != MovementMsgType::LootTakeItem) return false;
  size_t off = 1;
  p.corpseId = readLootU64(data, off);
  p.slotIndex = data[off];
  return true;
}

inline std::vector<uint8_t> encodeLootTakeAll(const LootTakeAllPayload& p) {
  std::vector<uint8_t> data;
  data.reserve(9);
  data.push_back(static_cast<uint8_t>(MovementMsgType::LootTakeAll));
  appendLootU64(data, p.corpseId);
  return data;
}

inline bool decodeLootTakeAll(const std::vector<uint8_t>& data, LootTakeAllPayload& p) {
  if (data.size() < 9 || static_cast<MovementMsgType>(data[0]) != MovementMsgType::LootTakeAll) return false;
  size_t off = 1;
  p.corpseId = readLootU64(data, off);
  return true;
}

inline std::vector<uint8_t> encodeLootWindowUpdate(const LootWindowUpdatePayload& p) {
  std::vector<uint8_t> data;
  data.reserve(1 + 8 + 8 + 1 + 1 + p.slots.size() * 10);
  data.push_back(static_cast<uint8_t>(MovementMsgType::LootWindowUpdate));
  appendLootU64(data, p.corpseId);
  appendLootI64(data, p.playerGold);
  data.push_back(p.inventoryChanged);
  appendLootSlots(data, p.slots);
  return data;
}

inline bool decodeLootWindowUpdate(const std::vector<uint8_t>& data, LootWindowUpdatePayload& p) {
  if (data.size() < 19 || static_cast<MovementMsgType>(data[0]) != MovementMsgType::LootWindowUpdate) return false;
  size_t off = 1;
  p.corpseId = readLootU64(data, off);
  p.playerGold = static_cast<int64_t>(readLootU64(data, off));
  p.inventoryChanged = data[off++];
  return readLootSlots(data, off, p.slots);
}

inline std::vector<uint8_t> encodeQuestProgressNotify(const QuestProgressNotifyPayload& p) {
  std::vector<uint8_t> data;
  data.reserve(11);
  data.push_back(static_cast<uint8_t>(MovementMsgType::QuestProgressNotify));
  auto writeU32 = [&data](uint32_t v) {
    data.push_back(static_cast<uint8_t>(v & 0xFF));
    data.push_back(static_cast<uint8_t>((v >> 8) & 0xFF));
    data.push_back(static_cast<uint8_t>((v >> 16) & 0xFF));
    data.push_back(static_cast<uint8_t>((v >> 24) & 0xFF));
  };
  writeU32(p.playerId);
  writeU32(p.questId);
  data.push_back(p.status);
  data.push_back(p.flags);
  return data;
}

// --- Companheiros (124-126) -------------------------------------------------------
// 124: [type][action:1][companionId:4][minRarity:1][flags:1]
//      action 0 = recolher, 1 = invocar, 2 = só atualizar o filtro; flags bit0 = coletar ouro.
// 125: [type][ownerId:4][slot:1][companionId:4][active:1][scale:f][followDist:f][hover:f]
//      [name][mesh][idleAnim][moveAnim][pickupVfx]  (strings u16 + UTF-8; nome até 64, paths até 255)
//      slot 0 = pet, 1 = elemental. active 0 = recolhido (cliente destrói o ator).
// 126: [type][ownerId:4][corpseId:8][x:f][y:f][z:f][playerGold:i64 (-1 = sem mudança)]
//      [goldCollected:4][invChanged:1][count:1] + count × [itemTemplateId:4][qty:4]

enum class CompanionAction : uint8_t { Dismiss = 0, Summon = 1, Settings = 2 };
constexpr uint8_t kCompanionFlagLootGold = 0x01;
constexpr size_t kCompanionLootMaxItems = 10;

struct CompanionRequestPayload {
  uint8_t action = 0;
  uint32_t companionId = 0;
  uint8_t minRarity = 0;
  uint8_t flags = kCompanionFlagLootGold;
};

struct CompanionStatePayload {
  uint32_t ownerId = 0;
  uint8_t slot = 0;
  uint32_t companionId = 0;
  uint8_t active = 0;
  float scale = 1.f;
  float followDistance = 150.f;
  float hoverHeight = 0.f;
  std::string name;
  std::string meshPath;
  std::string idleAnimPath;
  std::string moveAnimPath;
  std::string pickupVfxPath;
};

struct CompanionLootItem {
  uint32_t itemTemplateId = 0;
  uint32_t quantity = 0;
};

struct CompanionLootCollectedPayload {
  uint32_t ownerId = 0;
  uint64_t corpseId = 0;
  float x = 0.f;
  float y = 0.f;
  float z = 0.f;
  int64_t playerGold = -1;
  uint32_t goldCollected = 0;
  uint8_t inventoryChanged = 0;
  std::vector<CompanionLootItem> items;
};

inline void appendCompanionF32(std::vector<uint8_t>& data, float v) {
  uint32_t bits = 0;
  std::memcpy(&bits, &v, sizeof(float));
  appendLootU32(data, bits);
}

inline float readCompanionF32(const std::vector<uint8_t>& data, size_t& off) {
  const uint32_t bits = readLootU32(data, off);
  float v = 0.f;
  std::memcpy(&v, &bits, sizeof(float));
  return v;
}

inline std::vector<uint8_t> encodeCompanionRequest(const CompanionRequestPayload& p) {
  std::vector<uint8_t> data;
  data.reserve(8);
  data.push_back(static_cast<uint8_t>(MovementMsgType::CompanionRequest));
  data.push_back(p.action);
  appendLootU32(data, p.companionId);
  data.push_back(p.minRarity);
  data.push_back(p.flags);
  return data;
}

inline bool decodeCompanionRequest(const std::vector<uint8_t>& data, CompanionRequestPayload& p) {
  if (data.size() < 8 || data[0] != static_cast<uint8_t>(MovementMsgType::CompanionRequest)) return false;
  size_t off = 1;
  p.action = data[off++];
  p.companionId = readLootU32(data, off);
  p.minRarity = data[off++];
  p.flags = data[off++];
  return p.action <= static_cast<uint8_t>(CompanionAction::Settings);
}

inline std::vector<uint8_t> encodeCompanionState(const CompanionStatePayload& p) {
  std::vector<uint8_t> data;
  data.reserve(64 + p.meshPath.size() + p.idleAnimPath.size() + p.moveAnimPath.size() +
               p.pickupVfxPath.size() + p.name.size());
  data.push_back(static_cast<uint8_t>(MovementMsgType::CompanionState));
  appendLootU32(data, p.ownerId);
  data.push_back(p.slot);
  appendLootU32(data, p.companionId);
  data.push_back(p.active);
  appendCompanionF32(data, p.scale);
  appendCompanionF32(data, p.followDistance);
  appendCompanionF32(data, p.hoverHeight);
  appendStringField(data, p.name, 64);
  appendStringField(data, p.meshPath, 255);
  appendStringField(data, p.idleAnimPath, 255);
  appendStringField(data, p.moveAnimPath, 255);
  appendStringField(data, p.pickupVfxPath, 255);
  return data;
}

inline bool decodeCompanionState(const std::vector<uint8_t>& data, CompanionStatePayload& p) {
  if (data.size() < 23 || data[0] != static_cast<uint8_t>(MovementMsgType::CompanionState)) return false;
  size_t off = 1;
  p.ownerId = readLootU32(data, off);
  p.slot = data[off++];
  p.companionId = readLootU32(data, off);
  p.active = data[off++];
  p.scale = readCompanionF32(data, off);
  p.followDistance = readCompanionF32(data, off);
  p.hoverHeight = readCompanionF32(data, off);
  return readStringField(data, off, p.name, 64) && readStringField(data, off, p.meshPath, 255) &&
         readStringField(data, off, p.idleAnimPath, 255) &&
         readStringField(data, off, p.moveAnimPath, 255) &&
         readStringField(data, off, p.pickupVfxPath, 255);
}

inline std::vector<uint8_t> encodeCompanionLootCollected(const CompanionLootCollectedPayload& p) {
  std::vector<uint8_t> data;
  const size_t count = std::min(p.items.size(), kCompanionLootMaxItems);
  data.reserve(44 + count * 8);
  data.push_back(static_cast<uint8_t>(MovementMsgType::CompanionLootCollected));
  appendLootU32(data, p.ownerId);
  appendLootU64(data, p.corpseId);
  appendCompanionF32(data, p.x);
  appendCompanionF32(data, p.y);
  appendCompanionF32(data, p.z);
  appendLootI64(data, p.playerGold);
  appendLootU32(data, p.goldCollected);
  data.push_back(p.inventoryChanged);
  data.push_back(static_cast<uint8_t>(count));
  for (size_t i = 0; i < count; ++i) {
    appendLootU32(data, p.items[i].itemTemplateId);
    appendLootU32(data, p.items[i].quantity);
  }
  return data;
}

inline bool decodeCompanionLootCollected(const std::vector<uint8_t>& data, CompanionLootCollectedPayload& p) {
  if (data.size() < 39 || data[0] != static_cast<uint8_t>(MovementMsgType::CompanionLootCollected)) {
    return false;
  }
  size_t off = 1;
  p.ownerId = readLootU32(data, off);
  p.corpseId = readLootU64(data, off);
  p.x = readCompanionF32(data, off);
  p.y = readCompanionF32(data, off);
  p.z = readCompanionF32(data, off);
  p.playerGold = static_cast<int64_t>(readLootU64(data, off));
  p.goldCollected = readLootU32(data, off);
  p.inventoryChanged = data[off++];
  const uint8_t count = data[off++];
  if (count > kCompanionLootMaxItems || off + static_cast<size_t>(count) * 8 > data.size()) return false;
  p.items.clear();
  for (uint8_t i = 0; i < count; ++i) {
    CompanionLootItem it;
    it.itemTemplateId = readLootU32(data, off);
    it.quantity = readLootU32(data, off);
    p.items.push_back(it);
  }
  return true;
}

// --- Consumíveis pela zone + elemental (127-130) -------------------------------------
// 127: [type][inventoryId:4][itemTemplateId:4]   (inventoryId 0 = primeira pilha do template)
// 128: [type][status:1][source:1][itemTemplateId:4][inventoryId:4][qtyRemaining:4][cdExpiresAt:8]
//      [cdTotalMs:4][hpRestored:4][mpRestored:4][buffValue:4][buffDurationMs:4][buffExpiresAt:8]
//      [subtype][buffKey][message]   (strings u16 + UTF-8; subtype/buffKey até 64, message até 128)
// 129: [type][companionId:4][count:1] + count × [trigger:1][threshold:1][itemTemplateId:4]
// 130: [type][status:1][companionId:4][maxRules:1][count:1] + count × [trigger:1][threshold:1][itemTemplateId:4]

enum class ConsumableUseStatus : uint8_t {
  Ok = 0, Cooldown = 1, NotFound = 2, Dead = 3, Invalid = 4, Error = 5
};
enum class ConsumableSource : uint8_t { Player = 0, Elemental = 1 };
/** Gatilho da regra do elemental. threshold = % (1..99) para Hp/MpBelow; ignorado em BuffMissing. */
enum class ElementalTrigger : uint8_t { HpBelow = 1, MpBelow = 2, BuffMissing = 3 };
enum class ElementalRulesStatus : uint8_t { Ok = 0, Invalid = 1, NotOwned = 2, Error = 3 };
constexpr uint8_t kElementalMaxRulesCap = 4;

struct ConsumableUseRequestPayload {
  uint32_t inventoryId = 0;
  uint32_t itemTemplateId = 0;
};

struct ConsumableUseResultPayload {
  uint8_t status = 0;
  uint8_t source = 0;
  uint32_t itemTemplateId = 0;
  uint32_t inventoryId = 0;
  uint32_t quantityRemaining = 0;
  int64_t cooldownExpiresAtMs = 0;
  uint32_t cooldownTotalMs = 0;
  int32_t healthRestored = 0;
  int32_t manaRestored = 0;
  int32_t buffValue = 0;
  uint32_t buffDurationMs = 0;
  int64_t buffExpiresAtMs = 0;
  std::string subtype;
  std::string buffKey;
  std::string message;
};

struct ElementalRuleWire {
  uint8_t trigger = 0;
  uint8_t threshold = 0;
  uint32_t itemTemplateId = 0;
};

struct ElementalRulesSetPayload {
  uint32_t companionId = 0;
  std::vector<ElementalRuleWire> rules;
};

struct ElementalRulesStatePayload {
  uint8_t status = 0;
  uint32_t companionId = 0;
  uint8_t maxRules = 0;
  std::vector<ElementalRuleWire> rules;
};

inline std::vector<uint8_t> encodeConsumableUseRequest(const ConsumableUseRequestPayload& p) {
  std::vector<uint8_t> data;
  data.reserve(9);
  data.push_back(static_cast<uint8_t>(MovementMsgType::ConsumableUseRequest));
  appendLootU32(data, p.inventoryId);
  appendLootU32(data, p.itemTemplateId);
  return data;
}

inline bool decodeConsumableUseRequest(const std::vector<uint8_t>& data, ConsumableUseRequestPayload& p) {
  if (data.size() < 9 || data[0] != static_cast<uint8_t>(MovementMsgType::ConsumableUseRequest)) return false;
  size_t off = 1;
  p.inventoryId = readLootU32(data, off);
  p.itemTemplateId = readLootU32(data, off);
  return p.inventoryId != 0 || p.itemTemplateId != 0;
}

inline std::vector<uint8_t> encodeConsumableUseResult(const ConsumableUseResultPayload& p) {
  std::vector<uint8_t> data;
  data.reserve(64 + p.subtype.size() + p.buffKey.size() + p.message.size());
  data.push_back(static_cast<uint8_t>(MovementMsgType::ConsumableUseResult));
  data.push_back(p.status);
  data.push_back(p.source);
  appendLootU32(data, p.itemTemplateId);
  appendLootU32(data, p.inventoryId);
  appendLootU32(data, p.quantityRemaining);
  appendLootI64(data, p.cooldownExpiresAtMs);
  appendLootU32(data, p.cooldownTotalMs);
  appendLootU32(data, static_cast<uint32_t>(p.healthRestored));
  appendLootU32(data, static_cast<uint32_t>(p.manaRestored));
  appendLootU32(data, static_cast<uint32_t>(p.buffValue));
  appendLootU32(data, p.buffDurationMs);
  appendLootI64(data, p.buffExpiresAtMs);
  appendStringField(data, p.subtype, 64);
  appendStringField(data, p.buffKey, 64);
  appendStringField(data, p.message, 128);
  return data;
}

inline bool decodeConsumableUseResult(const std::vector<uint8_t>& data, ConsumableUseResultPayload& p) {
  if (data.size() < 53 || data[0] != static_cast<uint8_t>(MovementMsgType::ConsumableUseResult)) return false;
  size_t off = 1;
  p.status = data[off++];
  p.source = data[off++];
  p.itemTemplateId = readLootU32(data, off);
  p.inventoryId = readLootU32(data, off);
  p.quantityRemaining = readLootU32(data, off);
  p.cooldownExpiresAtMs = static_cast<int64_t>(readLootU64(data, off));
  p.cooldownTotalMs = readLootU32(data, off);
  p.healthRestored = static_cast<int32_t>(readLootU32(data, off));
  p.manaRestored = static_cast<int32_t>(readLootU32(data, off));
  p.buffValue = static_cast<int32_t>(readLootU32(data, off));
  p.buffDurationMs = readLootU32(data, off);
  p.buffExpiresAtMs = static_cast<int64_t>(readLootU64(data, off));
  return readStringField(data, off, p.subtype, 64) && readStringField(data, off, p.buffKey, 64) &&
         readStringField(data, off, p.message, 128);
}

inline void appendElementalRules(std::vector<uint8_t>& data, const std::vector<ElementalRuleWire>& rules) {
  const size_t count = std::min<size_t>(rules.size(), kElementalMaxRulesCap);
  data.push_back(static_cast<uint8_t>(count));
  for (size_t i = 0; i < count; ++i) {
    data.push_back(rules[i].trigger);
    data.push_back(rules[i].threshold);
    appendLootU32(data, rules[i].itemTemplateId);
  }
}

inline bool readElementalRules(const std::vector<uint8_t>& data, size_t& off, std::vector<ElementalRuleWire>& rules) {
  if (off >= data.size()) return false;
  const uint8_t count = data[off++];
  if (count > kElementalMaxRulesCap || off + static_cast<size_t>(count) * 6 > data.size()) return false;
  rules.clear();
  for (uint8_t i = 0; i < count; ++i) {
    ElementalRuleWire r;
    r.trigger = data[off++];
    r.threshold = data[off++];
    r.itemTemplateId = readLootU32(data, off);
    rules.push_back(r);
  }
  return true;
}

inline std::vector<uint8_t> encodeElementalRulesSet(const ElementalRulesSetPayload& p) {
  std::vector<uint8_t> data;
  data.push_back(static_cast<uint8_t>(MovementMsgType::ElementalRulesSet));
  appendLootU32(data, p.companionId);
  appendElementalRules(data, p.rules);
  return data;
}

inline bool decodeElementalRulesSet(const std::vector<uint8_t>& data, ElementalRulesSetPayload& p) {
  if (data.size() < 6 || data[0] != static_cast<uint8_t>(MovementMsgType::ElementalRulesSet)) return false;
  size_t off = 1;
  p.companionId = readLootU32(data, off);
  return readElementalRules(data, off, p.rules);
}

inline std::vector<uint8_t> encodeElementalRulesState(const ElementalRulesStatePayload& p) {
  std::vector<uint8_t> data;
  data.push_back(static_cast<uint8_t>(MovementMsgType::ElementalRulesState));
  data.push_back(p.status);
  appendLootU32(data, p.companionId);
  data.push_back(p.maxRules);
  appendElementalRules(data, p.rules);
  return data;
}

inline bool decodeElementalRulesState(const std::vector<uint8_t>& data, ElementalRulesStatePayload& p) {
  if (data.size() < 8 || data[0] != static_cast<uint8_t>(MovementMsgType::ElementalRulesState)) return false;
  size_t off = 1;
  p.status = data[off++];
  p.companionId = readLootU32(data, off);
  p.maxRules = data[off++];
  return readElementalRules(data, off, p.rules);
}

// --- Quests v2 (131-132) ------------------------------------------------------------
// 131: [type][questId:4]                    (questId 0 = recarregar tudo)
// 132: [type][questId:4][itemTemplateId:4]  (itemTemplateId 0 = o item do objetivo)
inline std::vector<uint8_t> encodeQuestStateChanged(uint32_t questId) {
  std::vector<uint8_t> data;
  data.reserve(5);
  data.push_back(static_cast<uint8_t>(MovementMsgType::QuestStateChanged));
  appendLootU32(data, questId);
  return data;
}

inline bool decodeQuestStateChanged(const std::vector<uint8_t>& data, uint32_t& questId) {
  if (data.size() < 5 || data[0] != static_cast<uint8_t>(MovementMsgType::QuestStateChanged)) return false;
  size_t off = 1;
  questId = readLootU32(data, off);
  return true;
}

inline std::vector<uint8_t> encodeQuestInteract(uint32_t questId, uint32_t itemTemplateId) {
  std::vector<uint8_t> data;
  data.reserve(9);
  data.push_back(static_cast<uint8_t>(MovementMsgType::QuestInteract));
  appendLootU32(data, questId);
  appendLootU32(data, itemTemplateId);
  return data;
}

inline bool decodeQuestInteract(const std::vector<uint8_t>& data, uint32_t& questId, uint32_t& itemTemplateId) {
  if (data.size() < 9 || data[0] != static_cast<uint8_t>(MovementMsgType::QuestInteract)) return false;
  size_t off = 1;
  questId = readLootU32(data, off);
  itemTemplateId = readLootU32(data, off);
  return questId != 0;
}

// --- Missões de guilda (133) ----------------------------------------------------------
// 133: [type][guildMissionId:4][progress:4][required:4][status:1]  status 0 = ativa, 1 = concluída
struct GuildMissionProgressPayload {
  uint32_t guildMissionId = 0;
  uint32_t progress = 0;
  uint32_t required = 0;
  uint8_t status = 0;
};

inline std::vector<uint8_t> encodeGuildMissionProgress(const GuildMissionProgressPayload& p) {
  std::vector<uint8_t> data;
  data.reserve(14);
  data.push_back(static_cast<uint8_t>(MovementMsgType::GuildMissionProgress));
  appendLootU32(data, p.guildMissionId);
  appendLootU32(data, p.progress);
  appendLootU32(data, p.required);
  data.push_back(p.status);
  return data;
}

inline bool decodeGuildMissionProgress(const std::vector<uint8_t>& data, GuildMissionProgressPayload& p) {
  if (data.size() < 14 || data[0] != static_cast<uint8_t>(MovementMsgType::GuildMissionProgress)) return false;
  size_t off = 1;
  p.guildMissionId = readLootU32(data, off);
  p.progress = readLootU32(data, off);
  p.required = readLootU32(data, off);
  p.status = data[off];
  return true;
}

inline bool decodeQuestProgressNotify(const std::vector<uint8_t>& data, QuestProgressNotifyPayload& p) {
  if (data.size() < 11 ||
      static_cast<MovementMsgType>(data[0]) != MovementMsgType::QuestProgressNotify) {
    return false;
  }
  p.playerId = static_cast<uint32_t>(data[1]) | (static_cast<uint32_t>(data[2]) << 8) |
               (static_cast<uint32_t>(data[3]) << 16) | (static_cast<uint32_t>(data[4]) << 24);
  p.questId = static_cast<uint32_t>(data[5]) | (static_cast<uint32_t>(data[6]) << 8) |
              (static_cast<uint32_t>(data[7]) << 16) | (static_cast<uint32_t>(data[8]) << 24);
  p.status = data[9];
  p.flags = data[10];
  return true;
}

// ===================== Instâncias (etapa 4, opcodes 134-136) =====================

/** 134: ação na sala da instância. */
enum class InstanceLobbyAction : uint8_t {
  Open = 1,     // abre a sala pelo NPC portal (portalNpcInstanceId obrigatório)
  Ready = 2,
  Unready = 3,
  Cancel = 4,   // desfaz a sala para todos
  SetDifficulty = 5,  // etapa 5: [value:1] = índice na lista de dificuldades do 137 (só quem abriu)
};

inline std::vector<uint8_t> encodeInstanceEnterRequest(uint32_t portalNpcInstanceId,
                                                       InstanceLobbyAction action = InstanceLobbyAction::Open,
                                                       uint8_t value = 0) {
  std::vector<uint8_t> data;
  data.reserve(7);
  data.push_back(static_cast<uint8_t>(MovementMsgType::InstanceEnterRequest));
  appendLootU32(data, portalNpcInstanceId);
  data.push_back(static_cast<uint8_t>(action));
  data.push_back(value);
  return data;
}

/** Sem o byte de ação (frame curto) = Open. Open exige o portal; as outras ações não. value trailing (0 se ausente). */
inline bool decodeInstanceEnterRequest(const std::vector<uint8_t>& data, uint32_t& portalNpcInstanceId,
                                       uint8_t& action, uint8_t& value) {
  if (data.size() < 5 || data[0] != static_cast<uint8_t>(MovementMsgType::InstanceEnterRequest)) return false;
  size_t off = 1;
  portalNpcInstanceId = readLootU32(data, off);
  action = data.size() >= 6 ? data[5] : static_cast<uint8_t>(InstanceLobbyAction::Open);
  value = data.size() >= 7 ? data[6] : 0;
  if (action < static_cast<uint8_t>(InstanceLobbyAction::Open) ||
      action > static_cast<uint8_t>(InstanceLobbyAction::SetDifficulty)) {
    return false;
  }
  if (action == static_cast<uint8_t>(InstanceLobbyAction::Open) && portalNpcInstanceId == 0) return false;
  return true;
}

/** 137: membro da sala. flags bit0 = nível abaixo do mínimo; bit1 = lockout (já recebeu a recompensa no período). */
struct InstanceLobbyMemberPayload {
  uint32_t playerId = 0;
  uint16_t level = 0;
  uint8_t ready = 0;
  uint8_t flags = 0;
  std::string name;
};

enum class InstanceLobbyStateKind : uint8_t {
  Open = 1,    // aberta ou atualizada
  Closed = 2,  // desfeita (reason) ou concluída (todos entraram)
};

struct InstanceLobbyStatePayload {
  uint8_t state = 0;
  uint32_t lobbyId = 0;
  uint32_t templateId = 0;
  uint16_t minLevel = 1;
  uint8_t maxPlayers = 5;
  uint8_t partyRequired = 0;
  uint16_t timeLimitMinutes = 0;
  /** Segundos até a sala expirar. */
  uint16_t expiresInSeconds = 0;
  /** 1 = o grupo já está numa cópia (quem confirmar entra direto). */
  uint8_t joinExisting = 0;
  std::string name;
  std::string description;
  std::string reason;
  std::vector<InstanceLobbyMemberPayload> members;
  // ---- trailing (etapa 5, dungeons) ----
  uint8_t isDungeon = 0;
  /** Índice da dificuldade escolhida em difficulties. */
  uint8_t selectedDifficulty = 0;
  /** Quem pode trocar a dificuldade (quem abriu a sala). */
  uint32_t leaderPlayerId = 0;
  struct Difficulty {
    std::string key;
    std::string name;
    uint16_t minLevel = 1;
  };
  std::vector<Difficulty> difficulties;
};

// [137][state:1][lobbyId:4][templateId:4][minLevel:2][maxPlayers:1][partyRequired:1][timeLimitMin:2]
// [expiresInSec:2][joinExisting:1][name:u16+utf8<=120][description:u16+utf8<=500][reason:u16+utf8<=200]
// [count:1]{playerId:4, level:2, ready:1, flags:1, name:u16+utf8<=64}
inline std::vector<uint8_t> encodeInstanceLobbyState(const InstanceLobbyStatePayload& p) {
  std::vector<uint8_t> data;
  data.reserve(64 + p.name.size() + p.description.size() + p.reason.size() + p.members.size() * 24);
  auto u16 = [&data](uint16_t v) {
    data.push_back(static_cast<uint8_t>(v & 0xFF));
    data.push_back(static_cast<uint8_t>((v >> 8) & 0xFF));
  };
  data.push_back(static_cast<uint8_t>(MovementMsgType::InstanceLobbyState));
  data.push_back(p.state);
  appendLootU32(data, p.lobbyId);
  appendLootU32(data, p.templateId);
  u16(p.minLevel);
  data.push_back(p.maxPlayers);
  data.push_back(p.partyRequired);
  u16(p.timeLimitMinutes);
  u16(p.expiresInSeconds);
  data.push_back(p.joinExisting);
  appendStringField(data, p.name, 120);
  appendStringField(data, p.description, 500);
  appendStringField(data, p.reason, 200);
  const size_t n = p.members.size() > 40 ? 40 : p.members.size();
  data.push_back(static_cast<uint8_t>(n));
  for (size_t i = 0; i < n; ++i) {
    const auto& m = p.members[i];
    appendLootU32(data, m.playerId);
    u16(m.level);
    data.push_back(m.ready);
    data.push_back(m.flags);
    appendStringField(data, m.name, 64);
  }
  // Trailing (etapa 5): [isDungeon:1][selected:1][leaderPlayerId:4][n:1]{key:u16+utf8<=32, name:u16+utf8<=64, minLevel:2}
  data.push_back(p.isDungeon);
  data.push_back(p.selectedDifficulty);
  appendLootU32(data, p.leaderPlayerId);
  const size_t nd = p.difficulties.size() > 8 ? 8 : p.difficulties.size();
  data.push_back(static_cast<uint8_t>(nd));
  for (size_t i = 0; i < nd; ++i) {
    appendStringField(data, p.difficulties[i].key, 32);
    appendStringField(data, p.difficulties[i].name, 64);
    u16(p.difficulties[i].minLevel);
  }
  return data;
}

inline bool decodeInstanceLobbyState(const std::vector<uint8_t>& data, InstanceLobbyStatePayload& p) {
  constexpr size_t kFixed = 1 + 1 + 4 + 4 + 2 + 1 + 1 + 2 + 2 + 1;
  if (data.size() < kFixed || data[0] != static_cast<uint8_t>(MovementMsgType::InstanceLobbyState)) return false;
  size_t off = 1;
  auto u16 = [&data, &off]() {
    const uint16_t v = static_cast<uint16_t>(data[off]) | static_cast<uint16_t>(data[off + 1] << 8);
    off += 2;
    return v;
  };
  p.state = data[off++];
  p.lobbyId = readLootU32(data, off);
  p.templateId = readLootU32(data, off);
  p.minLevel = u16();
  p.maxPlayers = data[off++];
  p.partyRequired = data[off++];
  p.timeLimitMinutes = u16();
  p.expiresInSeconds = u16();
  p.joinExisting = data[off++];
  if (!readStringField(data, off, p.name, 120)) return false;
  if (!readStringField(data, off, p.description, 500)) return false;
  if (!readStringField(data, off, p.reason, 200)) return false;
  if (off >= data.size()) return false;
  const uint8_t n = data[off++];
  p.members.clear();
  for (uint8_t i = 0; i < n; ++i) {
    if (off + 8 > data.size()) return false;
    InstanceLobbyMemberPayload m;
    m.playerId = readLootU32(data, off);
    m.level = u16();
    m.ready = data[off++];
    m.flags = data[off++];
    if (!readStringField(data, off, m.name, 64)) return false;
    p.members.push_back(std::move(m));
  }
  // Trailing (etapa 5): frame antigo termina aqui.
  p.difficulties.clear();
  if (off + 7 <= data.size()) {
    p.isDungeon = data[off++];
    p.selectedDifficulty = data[off++];
    p.leaderPlayerId = readLootU32(data, off);
    const uint8_t nd = data[off++];
    for (uint8_t i = 0; i < nd; ++i) {
      InstanceLobbyStatePayload::Difficulty d;
      if (!readStringField(data, off, d.key, 32)) return false;
      if (!readStringField(data, off, d.name, 64)) return false;
      if (off + 2 > data.size()) return false;
      d.minLevel = u16();
      p.difficulties.push_back(std::move(d));
    }
  }
  return true;
}

// ===================== Dungeons (etapa 5, opcodes 138-139) =====================

enum class DungeonRunState : uint8_t {
  Running = 0,
  Completed = 1,
  Failed = 2,
};

struct DungeonProgressPayload {
  uint32_t instanceId = 0;
  uint16_t bossesKilled = 0;
  uint16_t bossesTotal = 0;
  uint16_t enemiesKilled = 0;
  uint16_t enemiesTotal = 0;
  uint8_t state = 0;
  /** Segundos até a cópia fechar (concluída); 0 = não definido. */
  uint16_t closesInSeconds = 0;
  std::string difficultyName;
};

// [138][instanceId:4][bossesKilled:2][bossesTotal:2][enemiesKilled:2][enemiesTotal:2][state:1][closesIn:2]
// [difficultyName:u16+utf8<=64]
inline std::vector<uint8_t> encodeDungeonProgress(const DungeonProgressPayload& p) {
  std::vector<uint8_t> data;
  data.reserve(24 + p.difficultyName.size());
  auto u16 = [&data](uint16_t v) {
    data.push_back(static_cast<uint8_t>(v & 0xFF));
    data.push_back(static_cast<uint8_t>((v >> 8) & 0xFF));
  };
  data.push_back(static_cast<uint8_t>(MovementMsgType::DungeonProgress));
  appendLootU32(data, p.instanceId);
  u16(p.bossesKilled);
  u16(p.bossesTotal);
  u16(p.enemiesKilled);
  u16(p.enemiesTotal);
  data.push_back(p.state);
  u16(p.closesInSeconds);
  appendStringField(data, p.difficultyName, 64);
  return data;
}

inline bool decodeDungeonProgress(const std::vector<uint8_t>& data, DungeonProgressPayload& p) {
  constexpr size_t kFixed = 1 + 4 + 2 * 4 + 1 + 2;
  if (data.size() < kFixed || data[0] != static_cast<uint8_t>(MovementMsgType::DungeonProgress)) return false;
  size_t off = 1;
  auto u16 = [&data, &off]() {
    const uint16_t v = static_cast<uint16_t>(data[off]) | static_cast<uint16_t>(data[off + 1] << 8);
    off += 2;
    return v;
  };
  p.instanceId = readLootU32(data, off);
  p.bossesKilled = u16();
  p.bossesTotal = u16();
  p.enemiesKilled = u16();
  p.enemiesTotal = u16();
  p.state = data[off++];
  p.closesInSeconds = u16();
  if (off < data.size() && !readStringField(data, off, p.difficultyName, 64)) return false;
  return true;
}

struct DungeonRewardItemPayload {
  uint32_t itemTemplateId = 0;
  uint16_t quantity = 0;
  /** 1 = bolsa cheia, foi para o correio. */
  uint8_t mailed = 0;
  std::string name;
};

struct DungeonCompletedPayload {
  uint32_t templateId = 0;
  uint32_t durationSeconds = 0;
  /** 0 = em lockout (concluiu sem recompensa). */
  uint8_t rewarded = 0;
  uint32_t exp = 0;
  uint32_t gold = 0;
  /** Ouro total depois da recompensa (-1 = desconhecido). */
  int64_t playerGold = -1;
  uint8_t inventoryChanged = 0;
  std::string dungeonName;
  std::string difficultyName;
  std::vector<DungeonRewardItemPayload> items;
};

// [139][templateId:4][duration:4][rewarded:1][exp:4][gold:4][playerGold:8][invChanged:1]
// [dungeonName:u16+utf8<=120][difficultyName:u16+utf8<=64][n:1]{itemId:4, qty:2, mailed:1, name:u16+utf8<=64}
inline std::vector<uint8_t> encodeDungeonCompleted(const DungeonCompletedPayload& p) {
  std::vector<uint8_t> data;
  data.reserve(48 + p.dungeonName.size() + p.items.size() * 24);
  data.push_back(static_cast<uint8_t>(MovementMsgType::DungeonCompleted));
  appendLootU32(data, p.templateId);
  appendLootU32(data, p.durationSeconds);
  data.push_back(p.rewarded);
  appendLootU32(data, p.exp);
  appendLootU32(data, p.gold);
  const uint64_t g = static_cast<uint64_t>(p.playerGold);
  appendLootU32(data, static_cast<uint32_t>(g & 0xFFFFFFFFu));
  appendLootU32(data, static_cast<uint32_t>(g >> 32));
  data.push_back(p.inventoryChanged);
  appendStringField(data, p.dungeonName, 120);
  appendStringField(data, p.difficultyName, 64);
  const size_t n = p.items.size() > 32 ? 32 : p.items.size();
  data.push_back(static_cast<uint8_t>(n));
  for (size_t i = 0; i < n; ++i) {
    appendLootU32(data, p.items[i].itemTemplateId);
    data.push_back(static_cast<uint8_t>(p.items[i].quantity & 0xFF));
    data.push_back(static_cast<uint8_t>((p.items[i].quantity >> 8) & 0xFF));
    data.push_back(p.items[i].mailed);
    appendStringField(data, p.items[i].name, 64);
  }
  return data;
}

inline bool decodeDungeonCompleted(const std::vector<uint8_t>& data, DungeonCompletedPayload& p) {
  constexpr size_t kFixed = 1 + 4 + 4 + 1 + 4 + 4 + 8 + 1;
  if (data.size() < kFixed || data[0] != static_cast<uint8_t>(MovementMsgType::DungeonCompleted)) return false;
  size_t off = 1;
  p.templateId = readLootU32(data, off);
  p.durationSeconds = readLootU32(data, off);
  p.rewarded = data[off++];
  p.exp = readLootU32(data, off);
  p.gold = readLootU32(data, off);
  const uint64_t lo = readLootU32(data, off);
  const uint64_t hi = readLootU32(data, off);
  p.playerGold = static_cast<int64_t>(lo | (hi << 32));
  p.inventoryChanged = data[off++];
  if (!readStringField(data, off, p.dungeonName, 120)) return false;
  if (!readStringField(data, off, p.difficultyName, 64)) return false;
  if (off >= data.size()) return false;
  const uint8_t n = data[off++];
  p.items.clear();
  for (uint8_t i = 0; i < n; ++i) {
    if (off + 7 > data.size()) return false;
    DungeonRewardItemPayload it;
    it.itemTemplateId = readLootU32(data, off);
    it.quantity = static_cast<uint16_t>(data[off] | (data[off + 1] << 8));
    off += 2;
    it.mailed = data[off++];
    if (!readStringField(data, off, it.name, 64)) return false;
    p.items.push_back(std::move(it));
  }
  return true;
}

/** 135: estado da instância do jogador. */
enum class InstanceStateKind : uint8_t {
  Entered = 1,   // posição = ponto de entrada da cópia; origin = onde o cliente carrega o level
  Left = 2,      // posição = ponto de saída (mundo aberto); reason = motivo (vazio = saiu)
  Refused = 3,   // reason = motivo da recusa; sem teleporte
};

struct InstanceStatePayload {
  uint8_t state = 0;
  uint32_t instanceId = 0;
  uint32_t templateId = 0;
  float originX = 0.f;
  float originY = 0.f;
  float originZ = 0.f;
  float posX = 0.f;
  float posY = 0.f;
  float posZ = 0.f;
  float yaw = 0.f;
  /** Unix (s) em que a instância expira; 0 = sem limite. */
  uint32_t expiresAtUnix = 0;
  std::string mapPath;
  std::string name;
  std::string reason;
  /**
   * Céu da instância (add_instance_templates_sky.sql), trailing; só no Entered.
   * skyMeshPath vazio = céu do mundo acompanha a cópia; "none" = sem esfera; "/Game/..." = esfera própria.
   */
  std::string skyMeshPath;
  std::string skyMaterialPath;
  float skyScale = 0.f;
  float skyOffsetZ = 0.f;
};

// [msgType][state:1][instanceId:4][templateId:4][originX,Y,Z:f*3][posX,Y,Z,yaw:f*4][expiresAt:4]
// [mapPath:u16+utf8 (<=255)][name:u16+utf8 (<=120)][reason:u16+utf8 (<=200)]
// trailing (céu): [skyMeshPath:u16+utf8 (<=255)][skyMaterialPath:u16+utf8 (<=255)][skyScale:f32][skyOffsetZ:f32]
inline std::vector<uint8_t> encodeInstanceState(const InstanceStatePayload& p) {
  std::vector<uint8_t> data;
  data.reserve(64 + p.mapPath.size() + p.name.size() + p.reason.size());
  data.push_back(static_cast<uint8_t>(MovementMsgType::InstanceState));
  data.push_back(p.state);
  appendLootU32(data, p.instanceId);
  appendLootU32(data, p.templateId);
  appendCompanionF32(data, p.originX);
  appendCompanionF32(data, p.originY);
  appendCompanionF32(data, p.originZ);
  appendCompanionF32(data, p.posX);
  appendCompanionF32(data, p.posY);
  appendCompanionF32(data, p.posZ);
  appendCompanionF32(data, p.yaw);
  appendLootU32(data, p.expiresAtUnix);
  appendStringField(data, p.mapPath, 255);
  appendStringField(data, p.name, 120);
  appendStringField(data, p.reason, 200);
  appendStringField(data, p.skyMeshPath, 255);
  appendStringField(data, p.skyMaterialPath, 255);
  appendCompanionF32(data, p.skyScale);
  appendCompanionF32(data, p.skyOffsetZ);
  return data;
}

inline bool decodeInstanceState(const std::vector<uint8_t>& data, InstanceStatePayload& p) {
  constexpr size_t kFixed = 1 + 1 + 4 + 4 + 7 * 4 + 4;
  if (data.size() < kFixed || data[0] != static_cast<uint8_t>(MovementMsgType::InstanceState)) return false;
  size_t off = 1;
  p.state = data[off++];
  p.instanceId = readLootU32(data, off);
  p.templateId = readLootU32(data, off);
  p.originX = readCompanionF32(data, off);
  p.originY = readCompanionF32(data, off);
  p.originZ = readCompanionF32(data, off);
  p.posX = readCompanionF32(data, off);
  p.posY = readCompanionF32(data, off);
  p.posZ = readCompanionF32(data, off);
  p.yaw = readCompanionF32(data, off);
  p.expiresAtUnix = readLootU32(data, off);
  if (off < data.size() && !readStringField(data, off, p.mapPath, 255)) return false;
  if (off < data.size() && !readStringField(data, off, p.name, 120)) return false;
  if (off < data.size() && !readStringField(data, off, p.reason, 200)) return false;
  // Trailing do céu: frame antigo termina antes (fica vazio/0).
  if (off < data.size() && !readStringField(data, off, p.skyMeshPath, 255)) return false;
  if (off < data.size() && !readStringField(data, off, p.skyMaterialPath, 255)) return false;
  if (off + 8 <= data.size()) {
    p.skyScale = readCompanionF32(data, off);
    p.skyOffsetZ = readCompanionF32(data, off);
  }
  return true;
}

inline std::vector<uint8_t> encodeInstanceLeaveRequest() {
  return {static_cast<uint8_t>(MovementMsgType::InstanceLeaveRequest)};
}

// ===================== Chefes com fases (etapa 5b, opcode 140) =====================

/** flags do 140. */
constexpr uint8_t kBossFlagEnraged = 0x01;
constexpr uint8_t kBossFlagInvulnerable = 0x02;
constexpr uint8_t kBossFlagInCombat = 0x04;
constexpr uint8_t kBossFlagShowBar = 0x08;

struct BossStatePayload {
  uint32_t npcId = 0;
  /** 1-based (fase 1 = 1). */
  uint8_t phase = 1;
  uint8_t phaseCount = 1;
  uint8_t flags = 0;
  /** Segundos até o enrage (0 = sem enrage ou já enfurecido). */
  uint16_t enrageInSeconds = 0;
  uint16_t invulnerableMs = 0;
  std::string phaseName;
  /** Fala/aviso desta mudança (vazio = só atualização). */
  std::string announce;
  /** Soft path da animação de transição (vazio = nenhuma). */
  std::string animPath;
  std::string vfxPath;
  /** Limiares (% de vida) das fases 2..N, para as marcas da barra. */
  std::vector<uint8_t> thresholds;
};

// [140][npcId:4][phase:1][phaseCount:1][flags:1][enrageIn:2][invulnMs:2][phaseName:u16+utf8<=64]
// [announce:u16+utf8<=200][animPath:u16+utf8<=255][vfxPath:u16+utf8<=255][n:1]{pct:1}
inline std::vector<uint8_t> encodeBossState(const BossStatePayload& p) {
  std::vector<uint8_t> data;
  data.reserve(32 + p.phaseName.size() + p.announce.size() + p.animPath.size() + p.vfxPath.size());
  auto u16 = [&data](uint16_t v) {
    data.push_back(static_cast<uint8_t>(v & 0xFF));
    data.push_back(static_cast<uint8_t>((v >> 8) & 0xFF));
  };
  data.push_back(static_cast<uint8_t>(MovementMsgType::BossState));
  appendLootU32(data, p.npcId);
  data.push_back(p.phase);
  data.push_back(p.phaseCount);
  data.push_back(p.flags);
  u16(p.enrageInSeconds);
  u16(p.invulnerableMs);
  appendStringField(data, p.phaseName, 64);
  appendStringField(data, p.announce, 200);
  appendStringField(data, p.animPath, 255);
  appendStringField(data, p.vfxPath, 255);
  const size_t n = p.thresholds.size() > 16 ? 16 : p.thresholds.size();
  data.push_back(static_cast<uint8_t>(n));
  for (size_t i = 0; i < n; ++i) data.push_back(p.thresholds[i]);
  return data;
}

inline bool decodeBossState(const std::vector<uint8_t>& data, BossStatePayload& p) {
  constexpr size_t kFixed = 1 + 4 + 1 + 1 + 1 + 2 + 2;
  if (data.size() < kFixed || data[0] != static_cast<uint8_t>(MovementMsgType::BossState)) return false;
  size_t off = 1;
  auto u16 = [&data, &off]() {
    const uint16_t v = static_cast<uint16_t>(data[off]) | static_cast<uint16_t>(data[off + 1] << 8);
    off += 2;
    return v;
  };
  p.npcId = readLootU32(data, off);
  p.phase = data[off++];
  p.phaseCount = data[off++];
  p.flags = data[off++];
  p.enrageInSeconds = u16();
  p.invulnerableMs = u16();
  if (!readStringField(data, off, p.phaseName, 64)) return false;
  if (!readStringField(data, off, p.announce, 200)) return false;
  if (!readStringField(data, off, p.animPath, 255)) return false;
  if (!readStringField(data, off, p.vfxPath, 255)) return false;
  p.thresholds.clear();
  if (off < data.size()) {
    const uint8_t n = data[off++];
    for (uint8_t i = 0; i < n && off < data.size(); ++i) p.thresholds.push_back(data[off++]);
  }
  return true;
}


// ===================== Duelo (etapa 6, opcodes 50-54) =====================

enum class DuelResponseAction : uint8_t {
  Decline = 0,
  Accept = 1,
  Forfeit = 2,        // desiste do duelo em andamento (otherPlayerId ignorado)
  CancelRequest = 3,  // cancela o desafio que enviou
};

/** Motivo do 54. 1-6 = duelo encerrado; 10+ = resposta ao desafio (duelId 0). */
enum class DuelEndReason : uint8_t {
  Defeat = 1,
  Fled = 2,
  Timeout = 3,
  Forfeit = 4,
  Disconnect = 5,
  Interrupted = 6,
  RequestDeclined = 10,
  RequestExpired = 11,
  RequestBusy = 12,
  RequestTooFar = 13,
  RequestInvalid = 14,
  RequestNotHere = 15,
  RequestSent = 16,      // confirmação para quem desafiou
  RequestCanceled = 17,  // quem desafiou cancelou (vai para o desafiado)
};

inline std::vector<uint8_t> encodeDuelRequest(uint32_t targetPlayerId) {
  std::vector<uint8_t> data;
  data.reserve(5);
  data.push_back(static_cast<uint8_t>(MovementMsgType::DuelRequest));
  appendLootU32(data, targetPlayerId);
  return data;
}

inline bool decodeDuelRequest(const std::vector<uint8_t>& data, uint32_t& targetPlayerId) {
  if (data.size() < 5 || data[0] != static_cast<uint8_t>(MovementMsgType::DuelRequest)) return false;
  size_t off = 1;
  targetPlayerId = readLootU32(data, off);
  return targetPlayerId != 0;
}

struct DuelRequestReceivedPayload {
  uint32_t fromPlayerId = 0;
  uint8_t expiresSec = 30;
  std::string fromName;
};

inline std::vector<uint8_t> encodeDuelRequestReceived(const DuelRequestReceivedPayload& p) {
  std::vector<uint8_t> data;
  data.reserve(8 + p.fromName.size());
  data.push_back(static_cast<uint8_t>(MovementMsgType::DuelRequestReceived));
  appendLootU32(data, p.fromPlayerId);
  data.push_back(p.expiresSec);
  appendStringField(data, p.fromName, 64);
  return data;
}

inline bool decodeDuelRequestReceived(const std::vector<uint8_t>& data, DuelRequestReceivedPayload& p) {
  if (data.size() < 6 || data[0] != static_cast<uint8_t>(MovementMsgType::DuelRequestReceived)) return false;
  size_t off = 1;
  p.fromPlayerId = readLootU32(data, off);
  p.expiresSec = data[off++];
  p.fromName.clear();
  if (off < data.size() && !readStringField(data, off, p.fromName, 64)) return false;
  return true;
}

inline std::vector<uint8_t> encodeDuelRequestResponse(DuelResponseAction action, uint32_t otherPlayerId) {
  std::vector<uint8_t> data;
  data.reserve(6);
  data.push_back(static_cast<uint8_t>(MovementMsgType::DuelRequestResponse));
  data.push_back(static_cast<uint8_t>(action));
  appendLootU32(data, otherPlayerId);
  return data;
}

inline bool decodeDuelRequestResponse(const std::vector<uint8_t>& data, uint8_t& action, uint32_t& otherPlayerId) {
  if (data.size() < 6 || data[0] != static_cast<uint8_t>(MovementMsgType::DuelRequestResponse)) return false;
  action = data[1];
  size_t off = 2;
  otherPlayerId = readLootU32(data, off);
  return action <= static_cast<uint8_t>(DuelResponseAction::CancelRequest);
}

struct DuelStartedPayload {
  uint32_t duelId = 0;
  uint32_t player1Id = 0;
  uint32_t player2Id = 0;
  float flagX = 0.f;
  float flagY = 0.f;
  float flagZ = 0.f;
  float radius = 0.f;
  uint16_t countdownMs = 0;
  uint16_t maxDurationSec = 0;
  uint8_t outOfBoundsSec = 0;
  std::string opponentName;
  /** Soft paths da bandeira (vazio = visual padrão do cliente). */
  std::string flagMeshPath;
  std::string flagVfxPath;
};

// [53][duelId:4][p1:4][p2:4][x:f4][y:f4][z:f4][radius:f4][countdownMs:2][maxDurSec:2][oobSec:1]
// [opponentName:u16+utf8<=64][flagMesh:u16+utf8<=255][flagVfx:u16+utf8<=255]
inline std::vector<uint8_t> encodeDuelStarted(const DuelStartedPayload& p) {
  std::vector<uint8_t> data;
  data.reserve(48 + p.opponentName.size() + p.flagMeshPath.size() + p.flagVfxPath.size());
  auto u16 = [&data](uint16_t v) {
    data.push_back(static_cast<uint8_t>(v & 0xFF));
    data.push_back(static_cast<uint8_t>((v >> 8) & 0xFF));
  };
  data.push_back(static_cast<uint8_t>(MovementMsgType::DuelStarted));
  appendLootU32(data, p.duelId);
  appendLootU32(data, p.player1Id);
  appendLootU32(data, p.player2Id);
  appendCompanionF32(data, p.flagX);
  appendCompanionF32(data, p.flagY);
  appendCompanionF32(data, p.flagZ);
  appendCompanionF32(data, p.radius);
  u16(p.countdownMs);
  u16(p.maxDurationSec);
  data.push_back(p.outOfBoundsSec);
  appendStringField(data, p.opponentName, 64);
  appendStringField(data, p.flagMeshPath, 255);
  appendStringField(data, p.flagVfxPath, 255);
  return data;
}

inline bool decodeDuelStarted(const std::vector<uint8_t>& data, DuelStartedPayload& p) {
  constexpr size_t kFixed = 1 + 4 * 3 + 4 * 4 + 2 + 2 + 1;
  if (data.size() < kFixed || data[0] != static_cast<uint8_t>(MovementMsgType::DuelStarted)) return false;
  size_t off = 1;
  auto u16 = [&data, &off]() {
    const uint16_t v = static_cast<uint16_t>(data[off]) | static_cast<uint16_t>(data[off + 1] << 8);
    off += 2;
    return v;
  };
  p.duelId = readLootU32(data, off);
  p.player1Id = readLootU32(data, off);
  p.player2Id = readLootU32(data, off);
  p.flagX = readCompanionF32(data, off);
  p.flagY = readCompanionF32(data, off);
  p.flagZ = readCompanionF32(data, off);
  p.radius = readCompanionF32(data, off);
  p.countdownMs = u16();
  p.maxDurationSec = u16();
  p.outOfBoundsSec = data[off++];
  p.opponentName.clear();
  p.flagMeshPath.clear();
  p.flagVfxPath.clear();
  if (off < data.size() && !readStringField(data, off, p.opponentName, 64)) return false;
  if (off < data.size() && !readStringField(data, off, p.flagMeshPath, 255)) return false;
  if (off < data.size() && !readStringField(data, off, p.flagVfxPath, 255)) return false;
  return true;
}

struct DuelEndedPayload {
  uint32_t duelId = 0;
  uint32_t winnerId = 0;
  uint32_t loserId = 0;
  uint8_t reason = 0;
};

inline std::vector<uint8_t> encodeDuelEnded(const DuelEndedPayload& p) {
  std::vector<uint8_t> data;
  data.reserve(14);
  data.push_back(static_cast<uint8_t>(MovementMsgType::DuelEnded));
  appendLootU32(data, p.duelId);
  appendLootU32(data, p.winnerId);
  appendLootU32(data, p.loserId);
  data.push_back(p.reason);
  return data;
}

inline bool decodeDuelEnded(const std::vector<uint8_t>& data, DuelEndedPayload& p) {
  if (data.size() < 14 || data[0] != static_cast<uint8_t>(MovementMsgType::DuelEnded)) return false;
  size_t off = 1;
  p.duelId = readLootU32(data, off);
  p.winnerId = readLootU32(data, off);
  p.loserId = readLootU32(data, off);
  p.reason = data[off];
  return true;
}

// ---- Arena (etapa B, opcodes 153/154) ----

/** Uma linha do roster do 153. state = ArenaPlayerState (0 morto, 1 vivo, 2 saiu). */
struct ArenaRosterEntryWire {
  uint32_t playerId = 0;
  uint8_t team = 0;  // 1 = A, 2 = B
  uint8_t classId = 0;
  uint8_t isBot = 0;
  uint8_t state = 1;
  uint16_t kills = 0;
  uint16_t deaths = 0;
  uint16_t assists = 0;
  std::string name;  // até 64 bytes
};

/**
 * 153: [msgType][matchId:4][mode:1][winMode:1][phase:1][phaseMsLeft:u32][round:1][roundsToWin:1]
 *      [scoreA:u16][scoreB:u16][scoreToWin:u16][count:1] + por jogador
 *      [playerId:4][team:1][classId:1][isBot:1][state:1][kills:u16][deaths:u16][assists:u16][name:u16+utf8]
 *      + trailing [flags:1] (bit0 = recargas zeradas a cada rodada; ausente = 0)
 * scoreA/B = rodadas ganhas (Rodadas) ou pontos (Pontos). phase = ArenaPhase.
 */
struct ArenaMatchStatePayload {
  uint32_t matchId = 0;
  uint8_t mode = 1;
  uint8_t winMode = 0;
  uint8_t phase = 0;
  uint32_t phaseMsLeft = 0;
  uint8_t round = 0;
  uint8_t roundsToWin = 0;
  uint16_t scoreA = 0;
  uint16_t scoreB = 0;
  uint16_t scoreToWin = 0;
  std::vector<ArenaRosterEntryWire> roster;  // até 10
  /** Trailing. bit0 = reset_cooldowns_each_round (o cliente limpa os ícones de recarga no início da rodada). */
  uint8_t flags = 0;
  // Trailing da etapa E (aposta e espectadores); frame antigo = 0 / vazio.
  uint16_t spectators = 0;
  uint64_t ticketPot = 0;       // bilheteria vendida (antes da taxa)
  uint8_t youAreSpectator = 0;  // 1 = quem recebe está na arquibancada
  uint64_t wagerPerPlayer = 0;  // aposta por jogador (0 = sem aposta)
  std::vector<uint32_t> spectatorIds;  // até kArenaSpectatorIdsMax: o cliente deixa esses pawns sem seleção
};

constexpr size_t kArenaSpectatorIdsMax = 100;

constexpr uint8_t kArenaFlagResetCooldownsEachRound = 0x01;

constexpr size_t kArenaRosterMax = 10;
constexpr size_t kArenaNameMaxLen = 64;

inline void appendArenaU16(std::vector<uint8_t>& out, uint16_t v) {
  out.push_back(static_cast<uint8_t>(v & 0xFF));
  out.push_back(static_cast<uint8_t>((v >> 8) & 0xFF));
}

inline uint16_t readArenaU16(const std::vector<uint8_t>& data, size_t& off) {
  const uint16_t v = static_cast<uint16_t>(data[off]) | static_cast<uint16_t>(data[off + 1] << 8);
  off += 2;
  return v;
}

inline std::vector<uint8_t> encodeArenaMatchState(const ArenaMatchStatePayload& p) {
  std::vector<uint8_t> data;
  const size_t n = std::min(p.roster.size(), kArenaRosterMax);
  data.reserve(23 + n * 32);
  data.push_back(static_cast<uint8_t>(MovementMsgType::ArenaMatchState));
  appendLootU32(data, p.matchId);
  data.push_back(p.mode);
  data.push_back(p.winMode);
  data.push_back(p.phase);
  appendLootU32(data, p.phaseMsLeft);
  data.push_back(p.round);
  data.push_back(p.roundsToWin);
  appendArenaU16(data, p.scoreA);
  appendArenaU16(data, p.scoreB);
  appendArenaU16(data, p.scoreToWin);
  data.push_back(static_cast<uint8_t>(n));
  for (size_t i = 0; i < n; ++i) {
    const auto& e = p.roster[i];
    appendLootU32(data, e.playerId);
    data.push_back(e.team);
    data.push_back(e.classId);
    data.push_back(e.isBot);
    data.push_back(e.state);
    appendArenaU16(data, e.kills);
    appendArenaU16(data, e.deaths);
    appendArenaU16(data, e.assists);
    appendStringField(data, e.name, kArenaNameMaxLen);
  }
  data.push_back(p.flags);
  appendArenaU16(data, p.spectators);
  appendLootU32(data, static_cast<uint32_t>(p.ticketPot & 0xFFFFFFFFull));
  appendLootU32(data, static_cast<uint32_t>(p.ticketPot >> 32));
  data.push_back(p.youAreSpectator);
  appendLootU32(data, static_cast<uint32_t>(p.wagerPerPlayer & 0xFFFFFFFFull));
  appendLootU32(data, static_cast<uint32_t>(p.wagerPerPlayer >> 32));
  const size_t ns = std::min(p.spectatorIds.size(), kArenaSpectatorIdsMax);
  data.push_back(static_cast<uint8_t>(ns));
  for (size_t i = 0; i < ns; ++i) appendLootU32(data, p.spectatorIds[i]);
  return data;
}

inline bool decodeArenaMatchState(const std::vector<uint8_t>& data, ArenaMatchStatePayload& p) {
  constexpr size_t kFixed = 1 + 4 + 1 + 1 + 1 + 4 + 1 + 1 + 2 + 2 + 2 + 1;
  if (data.size() < kFixed || data[0] != static_cast<uint8_t>(MovementMsgType::ArenaMatchState)) return false;
  size_t off = 1;
  p.matchId = readLootU32(data, off);
  p.mode = data[off++];
  p.winMode = data[off++];
  p.phase = data[off++];
  p.phaseMsLeft = readLootU32(data, off);
  p.round = data[off++];
  p.roundsToWin = data[off++];
  p.scoreA = readArenaU16(data, off);
  p.scoreB = readArenaU16(data, off);
  p.scoreToWin = readArenaU16(data, off);
  const uint8_t n = data[off++];
  if (n > kArenaRosterMax) return false;
  p.roster.clear();
  for (uint8_t i = 0; i < n; ++i) {
    constexpr size_t kEntry = 4 + 1 + 1 + 1 + 1 + 2 + 2 + 2;
    if (off + kEntry > data.size()) return false;
    ArenaRosterEntryWire e;
    e.playerId = readLootU32(data, off);
    e.team = data[off++];
    e.classId = data[off++];
    e.isBot = data[off++];
    e.state = data[off++];
    e.kills = readArenaU16(data, off);
    e.deaths = readArenaU16(data, off);
    e.assists = readArenaU16(data, off);
    if (!readStringField(data, off, e.name, kArenaNameMaxLen)) return false;
    p.roster.push_back(std::move(e));
  }
  p.flags = off < data.size() ? data[off++] : 0;
  p.spectators = 0;
  p.ticketPot = 0;
  p.youAreSpectator = 0;
  p.wagerPerPlayer = 0;
  p.spectatorIds.clear();
  if (off + 2 + 8 + 1 + 8 + 1 <= data.size()) {
    p.spectators = readArenaU16(data, off);
    uint64_t lo = readLootU32(data, off);
    uint64_t hi = readLootU32(data, off);
    p.ticketPot = lo | (hi << 32);
    p.youAreSpectator = data[off++];
    lo = readLootU32(data, off);
    hi = readLootU32(data, off);
    p.wagerPerPlayer = lo | (hi << 32);
    const size_t ns = data[off++];
    if (ns > kArenaSpectatorIdsMax || off + ns * 4 > data.size()) return false;
    for (size_t i = 0; i < ns; ++i) p.spectatorIds.push_back(readLootU32(data, off));
  }
  return true;
}

/**
 * 154: [msgType][matchId:4][winnerTeam:1 (0 empate)][yourTeam:1][reason:1][ratingBefore:u16][ratingAfter:u16]
 *      [honor:i32][gold:i64][wager:1][kills:u16][deaths:u16][assists:u16]
 * reason = ArenaEndReason. gold (etapa E) = ouro líquido da partida: prêmio + parte da bilheteria - aposta
 * (0 = empate/cancelada, devolvido). wager = 1 se a partida tinha aposta.
 */
struct ArenaMatchResultPayload {
  uint32_t matchId = 0;
  uint8_t winnerTeam = 0;
  uint8_t yourTeam = 0;
  uint8_t reason = 0;
  uint16_t ratingBefore = 0;
  uint16_t ratingAfter = 0;
  int32_t honor = 0;
  int64_t gold = 0;
  uint8_t wager = 0;
  uint16_t kills = 0;
  uint16_t deaths = 0;
  uint16_t assists = 0;
};

inline std::vector<uint8_t> encodeArenaMatchResult(const ArenaMatchResultPayload& p) {
  std::vector<uint8_t> data;
  data.reserve(32);
  data.push_back(static_cast<uint8_t>(MovementMsgType::ArenaMatchResult));
  appendLootU32(data, p.matchId);
  data.push_back(p.winnerTeam);
  data.push_back(p.yourTeam);
  data.push_back(p.reason);
  appendArenaU16(data, p.ratingBefore);
  appendArenaU16(data, p.ratingAfter);
  appendLootU32(data, static_cast<uint32_t>(p.honor));
  const uint64_t g = static_cast<uint64_t>(p.gold);
  appendLootU32(data, static_cast<uint32_t>(g & 0xFFFFFFFFu));
  appendLootU32(data, static_cast<uint32_t>(g >> 32));
  data.push_back(p.wager);
  appendArenaU16(data, p.kills);
  appendArenaU16(data, p.deaths);
  appendArenaU16(data, p.assists);
  return data;
}

inline bool decodeArenaMatchResult(const std::vector<uint8_t>& data, ArenaMatchResultPayload& p) {
  constexpr size_t kFixed = 1 + 4 + 1 + 1 + 1 + 2 + 2 + 4 + 8 + 1;
  if (data.size() < kFixed || data[0] != static_cast<uint8_t>(MovementMsgType::ArenaMatchResult)) return false;
  size_t off = 1;
  p.matchId = readLootU32(data, off);
  p.winnerTeam = data[off++];
  p.yourTeam = data[off++];
  p.reason = data[off++];
  p.ratingBefore = readArenaU16(data, off);
  p.ratingAfter = readArenaU16(data, off);
  p.honor = static_cast<int32_t>(readLootU32(data, off));
  const uint64_t lo = readLootU32(data, off);
  const uint64_t hi = readLootU32(data, off);
  p.gold = static_cast<int64_t>(lo | (hi << 32));
  p.wager = data[off++];
  p.kills = p.deaths = p.assists = 0;
  if (off + 6 <= data.size()) {
    p.kills = readArenaU16(data, off);
    p.deaths = readArenaU16(data, off);
    p.assists = readArenaU16(data, off);
  }
  return true;
}

/**
 * 155: [msgType][matchId:4][victimId:4][killerId:4 (0 = sem autor inimigo)][victimTeam:1][points:u16]
 *      [assistCount:1][assistId:4 x n]
 * Uma mensagem por morte em fase de combate. Os nomes saem do roster do 153.
 */
constexpr size_t kArenaKillAssistMax = 9;

struct ArenaKillEventPayload {
  uint32_t matchId = 0;
  uint32_t victimId = 0;
  uint32_t killerId = 0;
  uint8_t victimTeam = 0;
  uint16_t points = 0;
  std::vector<uint32_t> assistIds;
};

inline std::vector<uint8_t> encodeArenaKillEvent(const ArenaKillEventPayload& p) {
  std::vector<uint8_t> data;
  data.reserve(18 + p.assistIds.size() * 4);
  data.push_back(static_cast<uint8_t>(MovementMsgType::ArenaKillEvent));
  appendLootU32(data, p.matchId);
  appendLootU32(data, p.victimId);
  appendLootU32(data, p.killerId);
  data.push_back(p.victimTeam);
  appendArenaU16(data, p.points);
  const size_t n = std::min(p.assistIds.size(), kArenaKillAssistMax);
  data.push_back(static_cast<uint8_t>(n));
  for (size_t i = 0; i < n; ++i) appendLootU32(data, p.assistIds[i]);
  return data;
}

inline bool decodeArenaKillEvent(const std::vector<uint8_t>& data, ArenaKillEventPayload& p) {
  constexpr size_t kFixed = 1 + 4 + 4 + 4 + 1 + 2 + 1;
  if (data.size() < kFixed || data[0] != static_cast<uint8_t>(MovementMsgType::ArenaKillEvent)) return false;
  size_t off = 1;
  p = ArenaKillEventPayload{};
  p.matchId = readLootU32(data, off);
  p.victimId = readLootU32(data, off);
  p.killerId = readLootU32(data, off);
  p.victimTeam = data[off++];
  p.points = readArenaU16(data, off);
  const uint8_t n = data[off++];
  if (n > kArenaKillAssistMax || off + static_cast<size_t>(n) * 4 > data.size()) return false;
  for (uint8_t i = 0; i < n; ++i) p.assistIds.push_back(readLootU32(data, off));
  return true;
}

// ---- Arena, etapa C: fila global e ready check (151/152) ----

/**
 * 151 action. 7 = treino contra bots (etapa D4; mesmo trailing do Join: npcInstanceId e mode).
 * Etapa E: 5 = desafio direto (name = alvo, mode, wager, ticketPrice; value 1 = valor alto confirmado),
 * 6 = resposta (refId = desafio, value 1 aceita / 0 recusa), 15 = lista ao vivo (158),
 * 16 = assistir (refId = partida), 17 = sair da arquibancada. Join com wager > 0 = fila com aposta.
 */
enum class ArenaQueueAction : uint8_t {
  Join = 1,
  Leave = 2,
  Accept = 3,
  Decline = 4,
  Challenge = 5,
  ChallengeReply = 6,
  Training = 7,
  // Salas personalizadas (create_arena_rooms.sql; guia GUIA_ARENA_SALAS_UE561.md).
  RoomCreate = 8,   // name = nome da sala, mode, botGroup, winMode, target, timeSeconds, botsFill, password
  RoomJoin = 9,     // roomId + password
  RoomLeave = 10,
  RoomStart = 11,   // só o dono
  RoomList = 12,    // responde com o 156
  RoomTeam = 13,    // value = time (1 ou 2)
  RoomKick = 14,    // só o dono; targetPlayerId
  // Etapa E2: bilheteria e espectadores.
  LiveList = 15,       // responde com o 158
  Spectate = 16,       // refId = partida; paga o ingresso e viaja até a arquibancada
  SpectateLeave = 17,  // sai da arquibancada (sem reembolso) e volta ao canal de origem
  // Fases F1-F3 (add_arena_spectate_maps.sql; guia GUIA_ARENA_MAPAS_ESPECTADOR_UE561.md).
  RoomEdit = 18,  // só o dono, sala aberta: mesmos campos do RoomCreate (+ wager, ticketPrice, mapId, flags)
  MapList = 19,   // responde com o 159
};
constexpr uint8_t kArenaQueueActionMax = 19;

/** 151 flags (trailing das fases F1-F3). */
constexpr uint8_t kArenaReqFlagCustomRules = 0x01;  // treino: usar winMode/target/timeSeconds do pedido
constexpr uint8_t kArenaReqFlagSpectate = 0x02;     // sala: permite espectadores

/** 152 state. */
enum class ArenaQueueStateKind : uint8_t {
  Idle = 0,          // fora da fila (text = motivo, se houver)
  Queued = 1,        // na fila
  MatchFound = 2,    // ready check
  Cancelled = 3,     // recusa / erro / partida cancelada (text = motivo); o cliente volta a Idle
  ChallengeIn = 4,   // desafio recebido (etapa E)
  Transferring = 5,  // todos aceitaram: viagem ao servidor de arena
  Notice = 6,        // só aviso (pedido recusado: longe do NPC, já na fila...); o estado do cliente não muda
  ConfirmWager = 7,  // etapa E: valor alto; o cliente confirma e reenvia o mesmo pedido com value = 1
  Spectating = 8,    // etapa E2: ingresso pago, indo para a arquibancada (refId = partida)
};

/** 152 flags (trailing). bit0 = aposta alta (o cliente pede confirmação antes de aceitar o desafio). */
constexpr uint8_t kArenaQueueFlagHighWager = 0x01;

/**
 * 151: [msgType][action:1] + trailing [npcInstanceId:4][mode:1][wagerPerPlayer:u64 (2x u32 LE)]
 *      [name:u16+utf8 ≤ 64][value:1][botGroup:1]
 *      + trailing das salas: [roomId:u32][targetPlayerId:u32][winMode:1][target:u16][timeSeconds:u16]
 *      [botsFill:1][password:u16+utf8 ≤ 16]
 *      + trailing da etapa E: [ticketPrice:u64][refId:u32] (refId = desafio na ação 6, partida na 16).
 *      Join precisa de npcInstanceId e mode; Leave/Accept/Decline
 *      só da action. botGroup (treino e sala): 0 = bots normais, 1 = elite (perfis com pool_tag 'elite');
 *      frame antigo sem os campos = 0 / vazio.
 */
constexpr uint8_t kArenaBotGroupNormal = 0;
constexpr uint8_t kArenaBotGroupElite = 1;
struct ArenaQueueRequestPayload {
  uint8_t action = 0;
  uint32_t npcInstanceId = 0;
  uint8_t mode = 0;
  uint64_t wager = 0;
  std::string name;
  uint8_t value = 0;
  uint8_t botGroup = 0;
  // Salas (ações 8-14).
  uint32_t roomId = 0;
  uint32_t targetPlayerId = 0;
  uint8_t winMode = 0;  // ArenaWinMode: 0 = Rodadas, 1 = Pontos
  uint16_t target = 0;
  uint16_t timeSeconds = 0;
  uint8_t botsFill = 0;
  std::string password;
  // Etapa E.
  uint64_t ticketPrice = 0;
  uint32_t refId = 0;
  // Fases F1-F3: mapa (instance_template_id; 0 = aleatório) e kArenaReqFlag*.
  uint32_t mapId = 0;
  uint8_t flags = 0;
};

constexpr size_t kArenaRoomPasswordMaxLen = 16;

inline std::vector<uint8_t> encodeArenaQueueRequest(const ArenaQueueRequestPayload& p) {
  std::vector<uint8_t> data;
  data.push_back(static_cast<uint8_t>(MovementMsgType::ArenaQueueRequest));
  data.push_back(p.action);
  appendLootU32(data, p.npcInstanceId);
  data.push_back(p.mode);
  appendLootU32(data, static_cast<uint32_t>(p.wager & 0xFFFFFFFFull));
  appendLootU32(data, static_cast<uint32_t>(p.wager >> 32));
  appendStringField(data, p.name, kArenaNameMaxLen);
  data.push_back(p.value);
  data.push_back(p.botGroup);
  appendLootU32(data, p.roomId);
  appendLootU32(data, p.targetPlayerId);
  data.push_back(p.winMode);
  appendArenaU16(data, p.target);
  appendArenaU16(data, p.timeSeconds);
  data.push_back(p.botsFill);
  appendStringField(data, p.password, kArenaRoomPasswordMaxLen);
  appendLootU32(data, static_cast<uint32_t>(p.ticketPrice & 0xFFFFFFFFull));
  appendLootU32(data, static_cast<uint32_t>(p.ticketPrice >> 32));
  appendLootU32(data, p.refId);
  appendLootU32(data, p.mapId);
  data.push_back(p.flags);
  return data;
}

inline bool decodeArenaQueueRequest(const std::vector<uint8_t>& data, ArenaQueueRequestPayload& p) {
  if (data.size() < 2 || data[0] != static_cast<uint8_t>(MovementMsgType::ArenaQueueRequest)) return false;
  size_t off = 1;
  p = ArenaQueueRequestPayload{};
  p.action = data[off++];
  if (off + 4 <= data.size()) p.npcInstanceId = readLootU32(data, off);
  if (off + 1 <= data.size()) p.mode = data[off++];
  if (off + 8 <= data.size()) {
    const uint64_t lo = readLootU32(data, off);
    const uint64_t hi = readLootU32(data, off);
    p.wager = lo | (hi << 32);
  }
  if (off + 2 <= data.size() && !readStringField(data, off, p.name, kArenaNameMaxLen)) return false;
  if (off < data.size()) p.value = data[off++];
  if (off < data.size()) p.botGroup = data[off++] == kArenaBotGroupElite ? kArenaBotGroupElite : kArenaBotGroupNormal;
  if (off + 4 <= data.size()) p.roomId = readLootU32(data, off);
  if (off + 4 <= data.size()) p.targetPlayerId = readLootU32(data, off);
  if (off < data.size()) p.winMode = data[off++] == 1 ? 1 : 0;
  if (off + 2 <= data.size()) p.target = readArenaU16(data, off);
  if (off + 2 <= data.size()) p.timeSeconds = readArenaU16(data, off);
  if (off < data.size()) p.botsFill = data[off++] != 0 ? 1 : 0;
  if (off + 2 <= data.size() && !readStringField(data, off, p.password, kArenaRoomPasswordMaxLen)) return false;
  if (off + 8 <= data.size()) {
    const uint64_t lo = readLootU32(data, off);
    const uint64_t hi = readLootU32(data, off);
    p.ticketPrice = lo | (hi << 32);
  }
  if (off + 4 <= data.size()) p.refId = readLootU32(data, off);
  if (off + 4 <= data.size()) p.mapId = readLootU32(data, off);
  if (off < data.size()) p.flags = data[off++];
  return p.action >= 1 && p.action <= kArenaQueueActionMax;
}

constexpr size_t kArenaQueueTextMaxLen = 128;

/**
 * 152: [msgType][state:1][mode:1][elapsedS:u16][readySecondsLeft:1][accepted:1][total:1][youAccepted:1]
 *      [wager:u64][pot:u64][text:u16+utf8 ≤ 128]
 *      + trailing da etapa E: [refId:u32 (desafio ou partida)][ticketPrice:u64][flags:1 (kArenaQueueFlag*)]
 */
struct ArenaQueueStatePayload {
  uint8_t state = 0;
  uint8_t mode = 0;
  uint16_t elapsedSeconds = 0;
  uint8_t readySecondsLeft = 0;
  uint8_t accepted = 0;
  uint8_t total = 0;
  uint8_t youAccepted = 0;
  uint64_t wager = 0;
  uint64_t pot = 0;
  std::string text;
  // Etapa E (trailing; frame antigo = 0).
  uint32_t refId = 0;
  uint64_t ticketPrice = 0;
  uint8_t flags = 0;
};

inline std::vector<uint8_t> encodeArenaQueueState(const ArenaQueueStatePayload& p) {
  std::vector<uint8_t> data;
  data.reserve(32 + p.text.size());
  data.push_back(static_cast<uint8_t>(MovementMsgType::ArenaQueueState));
  data.push_back(p.state);
  data.push_back(p.mode);
  appendArenaU16(data, p.elapsedSeconds);
  data.push_back(p.readySecondsLeft);
  data.push_back(p.accepted);
  data.push_back(p.total);
  data.push_back(p.youAccepted);
  appendLootU32(data, static_cast<uint32_t>(p.wager & 0xFFFFFFFFull));
  appendLootU32(data, static_cast<uint32_t>(p.wager >> 32));
  appendLootU32(data, static_cast<uint32_t>(p.pot & 0xFFFFFFFFull));
  appendLootU32(data, static_cast<uint32_t>(p.pot >> 32));
  appendStringField(data, p.text, kArenaQueueTextMaxLen);
  appendLootU32(data, p.refId);
  appendLootU32(data, static_cast<uint32_t>(p.ticketPrice & 0xFFFFFFFFull));
  appendLootU32(data, static_cast<uint32_t>(p.ticketPrice >> 32));
  data.push_back(p.flags);
  return data;
}

inline bool decodeArenaQueueState(const std::vector<uint8_t>& data, ArenaQueueStatePayload& p) {
  constexpr size_t kFixed = 1 + 1 + 1 + 2 + 1 + 1 + 1 + 1 + 8 + 8;
  if (data.size() < kFixed || data[0] != static_cast<uint8_t>(MovementMsgType::ArenaQueueState)) return false;
  size_t off = 1;
  p.state = data[off++];
  p.mode = data[off++];
  p.elapsedSeconds = readArenaU16(data, off);
  p.readySecondsLeft = data[off++];
  p.accepted = data[off++];
  p.total = data[off++];
  p.youAccepted = data[off++];
  uint64_t lo = readLootU32(data, off);
  uint64_t hi = readLootU32(data, off);
  p.wager = lo | (hi << 32);
  lo = readLootU32(data, off);
  hi = readLootU32(data, off);
  p.pot = lo | (hi << 32);
  p.text.clear();
  if (off + 2 <= data.size() && !readStringField(data, off, p.text, kArenaQueueTextMaxLen)) return false;
  p.refId = 0;
  p.ticketPrice = 0;
  p.flags = 0;
  if (off + 4 + 8 + 1 <= data.size()) {
    p.refId = readLootU32(data, off);
    lo = readLootU32(data, off);
    hi = readLootU32(data, off);
    p.ticketPrice = lo | (hi << 32);
    p.flags = data[off++];
  }
  return true;
}

// ---- Arena, etapa E2: lista ao vivo (158) ----

constexpr size_t kArenaLiveListMax = 20;

/** Uma partida com bilheteria aberta a espectadores. status: 0 = esperando, 1 = em andamento. */
struct ArenaLiveMatchWire {
  uint32_t matchId = 0;
  uint8_t mode = 1;
  uint8_t status = 0;
  uint16_t spectators = 0;
  uint16_t spectatorMax = 0;
  uint64_t ticketPrice = 0;
  uint64_t wager = 0;
  std::string nameA;  // ≤ 64 ("Fulano" ou "Fulano +2")
  std::string nameB;
  // Trailing das fases F1-F3.
  uint8_t kind = 0;     // ArenaLiveKind: 0 = fila, 1 = treino, 2 = sala, 3 = desafio/aposta
  std::string mapName;  // ≤ 64
};

/** 158: [msgType][count:1] + count x ([matchId:4][mode:1][status:1][spectators:u16][spectatorMax:u16]
 *       [ticketPrice:u64][wager:u64][nameA:u16+utf8][nameB:u16+utf8])
 *       + trailing F1-F3: count x ([kind:1][mapName:u16+utf8]). ticketPrice 0 = grátis. */
inline std::vector<uint8_t> encodeArenaLiveList(const std::vector<ArenaLiveMatchWire>& list) {
  std::vector<uint8_t> data;
  const size_t n = std::min(list.size(), kArenaLiveListMax);
  data.reserve(2 + n * 64);
  data.push_back(static_cast<uint8_t>(MovementMsgType::ArenaLiveList));
  data.push_back(static_cast<uint8_t>(n));
  for (size_t i = 0; i < n; ++i) {
    const auto& m = list[i];
    appendLootU32(data, m.matchId);
    data.push_back(m.mode);
    data.push_back(m.status);
    appendArenaU16(data, m.spectators);
    appendArenaU16(data, m.spectatorMax);
    appendLootU32(data, static_cast<uint32_t>(m.ticketPrice & 0xFFFFFFFFull));
    appendLootU32(data, static_cast<uint32_t>(m.ticketPrice >> 32));
    appendLootU32(data, static_cast<uint32_t>(m.wager & 0xFFFFFFFFull));
    appendLootU32(data, static_cast<uint32_t>(m.wager >> 32));
    appendStringField(data, m.nameA, kArenaNameMaxLen);
    appendStringField(data, m.nameB, kArenaNameMaxLen);
  }
  for (size_t i = 0; i < n; ++i) {
    data.push_back(list[i].kind);
    appendStringField(data, list[i].mapName, kArenaNameMaxLen);
  }
  return data;
}

inline bool decodeArenaLiveList(const std::vector<uint8_t>& data, std::vector<ArenaLiveMatchWire>& list) {
  if (data.size() < 2 || data[0] != static_cast<uint8_t>(MovementMsgType::ArenaLiveList)) return false;
  size_t off = 1;
  const size_t n = data[off++];
  if (n > kArenaLiveListMax) return false;
  list.clear();
  for (size_t i = 0; i < n; ++i) {
    constexpr size_t kFixed = 4 + 1 + 1 + 2 + 2 + 8 + 8;
    if (off + kFixed > data.size()) return false;
    ArenaLiveMatchWire m;
    m.matchId = readLootU32(data, off);
    m.mode = data[off++];
    m.status = data[off++];
    m.spectators = readArenaU16(data, off);
    m.spectatorMax = readArenaU16(data, off);
    uint64_t lo = readLootU32(data, off);
    uint64_t hi = readLootU32(data, off);
    m.ticketPrice = lo | (hi << 32);
    lo = readLootU32(data, off);
    hi = readLootU32(data, off);
    m.wager = lo | (hi << 32);
    if (!readStringField(data, off, m.nameA, kArenaNameMaxLen) ||
        !readStringField(data, off, m.nameB, kArenaNameMaxLen)) {
      return false;
    }
    list.push_back(std::move(m));
  }
  // Trailing F1-F3 (frame antigo: sem tipo nem mapa).
  for (auto& m : list) {
    if (off >= data.size()) break;
    m.kind = data[off++];
    if (!readStringField(data, off, m.mapName, kArenaNameMaxLen)) return false;
  }
  return true;
}

// ---- Salas personalizadas da arena (opcodes 156/157) ----

constexpr size_t kArenaRoomListMax = 40;
constexpr size_t kArenaRoomMembersMax = 10;

/** Estado da sala (arena_rooms.state). */
enum class ArenaRoomStateKind : uint8_t { Open = 0, Starting = 1, Playing = 2 };

/** Regras e cabeçalho comuns ao 156 e ao 157. */
struct ArenaRoomInfoWire {
  uint32_t roomId = 0;
  uint8_t state = 0;      // ArenaRoomStateKind
  uint8_t mode = 0;       // tamanho do time (1, 3, 5)
  uint8_t winMode = 0;    // 0 = Rodadas, 1 = Pontos
  uint16_t target = 0;    // rodadas ou pontos para vencer
  uint16_t timeSeconds = 0;
  uint8_t botsFill = 0;
  uint8_t botGroup = 0;
  uint8_t locked = 0;     // 1 = tem senha
  uint8_t humans = 0;     // jogadores na sala
  uint32_t ownerId = 0;
  std::string name;       // ≤ 64
  std::string ownerName;  // ≤ 64
  // Extensão F1-F3 (vai no fim do 156/157, ver appendArenaRoomExt).
  uint32_t mapId = 0;     // 0 = aleatório
  uint64_t wager = 0;     // aposta por jogador (0 = sem aposta)
  uint64_t ticketPrice = 0;
  uint8_t spectate = 0;   // 1 = permite espectadores
  std::string mapName;    // ≤ 64 ("Aleatório" quando mapId = 0)
};

/** Extensão F1-F3 da sala: [mapId:4][wager:u64][ticketPrice:u64][spectate:1][mapName:u16+utf8]. */
inline void appendArenaRoomExt(std::vector<uint8_t>& out, const ArenaRoomInfoWire& r) {
  appendLootU32(out, r.mapId);
  appendLootU32(out, static_cast<uint32_t>(r.wager & 0xFFFFFFFFull));
  appendLootU32(out, static_cast<uint32_t>(r.wager >> 32));
  appendLootU32(out, static_cast<uint32_t>(r.ticketPrice & 0xFFFFFFFFull));
  appendLootU32(out, static_cast<uint32_t>(r.ticketPrice >> 32));
  out.push_back(r.spectate);
  appendStringField(out, r.mapName, kArenaNameMaxLen);
}

inline bool readArenaRoomExt(const std::vector<uint8_t>& data, size_t& off, ArenaRoomInfoWire& r) {
  if (off + 4 + 8 + 8 + 1 > data.size()) return false;
  r.mapId = readLootU32(data, off);
  uint64_t lo = readLootU32(data, off);
  uint64_t hi = readLootU32(data, off);
  r.wager = lo | (hi << 32);
  lo = readLootU32(data, off);
  hi = readLootU32(data, off);
  r.ticketPrice = lo | (hi << 32);
  r.spectate = data[off++];
  return readStringField(data, off, r.mapName, kArenaNameMaxLen);
}

inline void appendArenaRoomInfo(std::vector<uint8_t>& out, const ArenaRoomInfoWire& r) {
  appendLootU32(out, r.roomId);
  out.push_back(r.state);
  out.push_back(r.mode);
  out.push_back(r.winMode);
  appendArenaU16(out, r.target);
  appendArenaU16(out, r.timeSeconds);
  out.push_back(r.botsFill);
  out.push_back(r.botGroup);
  out.push_back(r.locked);
  out.push_back(r.humans);
  appendLootU32(out, r.ownerId);
  appendStringField(out, r.name, kArenaNameMaxLen);
  appendStringField(out, r.ownerName, kArenaNameMaxLen);
}

inline bool readArenaRoomInfo(const std::vector<uint8_t>& data, size_t& off, ArenaRoomInfoWire& r) {
  constexpr size_t kFixed = 4 + 1 + 1 + 1 + 2 + 2 + 1 + 1 + 1 + 1 + 4;
  if (off + kFixed > data.size()) return false;
  r.roomId = readLootU32(data, off);
  r.state = data[off++];
  r.mode = data[off++];
  r.winMode = data[off++];
  r.target = readArenaU16(data, off);
  r.timeSeconds = readArenaU16(data, off);
  r.botsFill = data[off++];
  r.botGroup = data[off++];
  r.locked = data[off++];
  r.humans = data[off++];
  r.ownerId = readLootU32(data, off);
  return readStringField(data, off, r.name, kArenaNameMaxLen) &&
         readStringField(data, off, r.ownerName, kArenaNameMaxLen);
}

/** 156: [msgType][count:1] + count x ArenaRoomInfoWire + trailing F1-F3: count x appendArenaRoomExt. */
inline std::vector<uint8_t> encodeArenaRoomList(const std::vector<ArenaRoomInfoWire>& rooms) {
  std::vector<uint8_t> data;
  const size_t n = std::min(rooms.size(), kArenaRoomListMax);
  data.reserve(2 + n * 64);
  data.push_back(static_cast<uint8_t>(MovementMsgType::ArenaRoomList));
  data.push_back(static_cast<uint8_t>(n));
  for (size_t i = 0; i < n; ++i) appendArenaRoomInfo(data, rooms[i]);
  for (size_t i = 0; i < n; ++i) appendArenaRoomExt(data, rooms[i]);
  return data;
}

inline bool decodeArenaRoomList(const std::vector<uint8_t>& data, std::vector<ArenaRoomInfoWire>& rooms) {
  if (data.size() < 2 || data[0] != static_cast<uint8_t>(MovementMsgType::ArenaRoomList)) return false;
  size_t off = 1;
  const size_t n = data[off++];
  if (n > kArenaRoomListMax) return false;
  rooms.clear();
  for (size_t i = 0; i < n; ++i) {
    ArenaRoomInfoWire r;
    if (!readArenaRoomInfo(data, off, r)) return false;
    rooms.push_back(std::move(r));
  }
  // Trailing F1-F3 (frame antigo termina aqui).
  for (auto& r : rooms) {
    if (off >= data.size()) break;
    if (!readArenaRoomExt(data, off, r)) return false;
  }
  return true;
}

struct ArenaRoomMemberWire {
  uint32_t playerId = 0;
  uint8_t team = 1;
  uint16_t level = 0;
  uint8_t classId = 0;
  std::string name;  // ≤ 64
};

/**
 * 157: [msgType] + ArenaRoomInfoWire + [count:1] + count x ([playerId:4][team:1][level:u16][classId:1]
 *      [name:u16+utf8]) + [text:u16+utf8 ≤ 128]. roomId 0 = fora de sala (text = motivo: expulso, sala fechou...).
 */
struct ArenaRoomStatePayload {
  ArenaRoomInfoWire info;
  std::vector<ArenaRoomMemberWire> members;
  std::string text;
};

inline std::vector<uint8_t> encodeArenaRoomState(const ArenaRoomStatePayload& p) {
  std::vector<uint8_t> data;
  const size_t n = std::min(p.members.size(), kArenaRoomMembersMax);
  data.reserve(64 + n * 32 + p.text.size());
  data.push_back(static_cast<uint8_t>(MovementMsgType::ArenaRoomState));
  appendArenaRoomInfo(data, p.info);
  data.push_back(static_cast<uint8_t>(n));
  for (size_t i = 0; i < n; ++i) {
    const auto& m = p.members[i];
    appendLootU32(data, m.playerId);
    data.push_back(m.team);
    appendArenaU16(data, m.level);
    data.push_back(m.classId);
    appendStringField(data, m.name, kArenaNameMaxLen);
  }
  appendStringField(data, p.text, kArenaQueueTextMaxLen);
  appendArenaRoomExt(data, p.info);  // trailing F1-F3
  return data;
}

inline bool decodeArenaRoomState(const std::vector<uint8_t>& data, ArenaRoomStatePayload& p) {
  if (data.empty() || data[0] != static_cast<uint8_t>(MovementMsgType::ArenaRoomState)) return false;
  size_t off = 1;
  p = ArenaRoomStatePayload{};
  if (!readArenaRoomInfo(data, off, p.info) || off >= data.size()) return false;
  const size_t n = data[off++];
  if (n > kArenaRoomMembersMax) return false;
  for (size_t i = 0; i < n; ++i) {
    ArenaRoomMemberWire m;
    if (off + 8 > data.size()) return false;
    m.playerId = readLootU32(data, off);
    m.team = data[off++];
    m.level = readArenaU16(data, off);
    m.classId = data[off++];
    if (!readStringField(data, off, m.name, kArenaNameMaxLen)) return false;
    p.members.push_back(std::move(m));
  }
  if (off + 2 <= data.size() && !readStringField(data, off, p.text, kArenaQueueTextMaxLen)) return false;
  if (off < data.size() && !readArenaRoomExt(data, off, p.info)) return false;  // trailing F1-F3
  return true;
}

// ---- Arena, fase F3: catálogo de mapas (159) ----

constexpr size_t kArenaMapListMax = 32;
constexpr size_t kArenaMapPathMaxLen = 255;

/** Um mapa de arena ativo. modesMask: bit0 = 1x1, bit1 = 3x3, bit2 = 5x5. */
struct ArenaMapWire {
  uint32_t mapId = 0;  // instance_template_id
  uint8_t modesMask = 0;
  uint8_t inRotation = 0;
  uint8_t hasStands = 0;  // 1 = tem arquibancada (aceita espectadores)
  std::string name;       // ≤ 64
  std::string code;       // ≤ 64
  std::string thumbPath;  // ≤ 255 (/Game/...Asset.Asset; vazio = sem imagem)
};

/** 159: [msgType][count:1] + count x ([mapId:4][modesMask:1][inRotation:1][hasStands:1][name:u16+utf8]
 *       [code:u16+utf8][thumbPath:u16+utf8]). */
inline std::vector<uint8_t> encodeArenaMapList(const std::vector<ArenaMapWire>& maps) {
  std::vector<uint8_t> data;
  const size_t n = std::min(maps.size(), kArenaMapListMax);
  data.reserve(2 + n * 96);
  data.push_back(static_cast<uint8_t>(MovementMsgType::ArenaMapList));
  data.push_back(static_cast<uint8_t>(n));
  for (size_t i = 0; i < n; ++i) {
    const auto& m = maps[i];
    appendLootU32(data, m.mapId);
    data.push_back(m.modesMask);
    data.push_back(m.inRotation);
    data.push_back(m.hasStands);
    appendStringField(data, m.name, kArenaNameMaxLen);
    appendStringField(data, m.code, kArenaNameMaxLen);
    appendStringField(data, m.thumbPath, kArenaMapPathMaxLen);
  }
  return data;
}

inline bool decodeArenaMapList(const std::vector<uint8_t>& data, std::vector<ArenaMapWire>& maps) {
  if (data.size() < 2 || data[0] != static_cast<uint8_t>(MovementMsgType::ArenaMapList)) return false;
  size_t off = 1;
  const size_t n = data[off++];
  if (n > kArenaMapListMax) return false;
  maps.clear();
  for (size_t i = 0; i < n; ++i) {
    if (off + 7 > data.size()) return false;
    ArenaMapWire m;
    m.mapId = readLootU32(data, off);
    m.modesMask = data[off++];
    m.inRotation = data[off++];
    m.hasStands = data[off++];
    if (!readStringField(data, off, m.name, kArenaNameMaxLen) || !readStringField(data, off, m.code, kArenaNameMaxLen) ||
        !readStringField(data, off, m.thumbPath, kArenaMapPathMaxLen)) {
      return false;
    }
    maps.push_back(std::move(m));
  }
  return true;
}

// ---------------------------------------------------------------------------
// Opcode 161 (SetEffectTriggered): efeito de conjunto de equipamento ativou. Só visual — dano, cura,
// CC e buff seguem pelos opcodes de sempre (86/87/102/103/104/118).
//   [msgType][ownerId:u32][placement:u8][targetType:u8][targetId:u32][x:f32][y:f32][z:f32]
//   [radius:u16][durationMs:u16][scalePercent:u16][bonusId:u32][setName:str][vfxPath:str]
// placement: 0 = preso no dono, 1 = preso no alvo, 2 = no ponto x/y/z (área). radius em uu (0 = sem área).
// ---------------------------------------------------------------------------
enum class SetEffectPlacement : uint8_t { Owner = 0, Target = 1, Ground = 2 };

struct SetEffectTriggeredPayload {
  uint32_t ownerId = 0;
  uint8_t placement = 0;   // SetEffectPlacement
  uint8_t targetType = 1;  // CombatTargetType
  uint32_t targetId = 0;
  float x = 0.f, y = 0.f, z = 0.f;
  uint16_t radius = 0;
  uint16_t durationMs = 0;  // 0 = o cliente usa a duração padrão
  uint16_t scalePercent = 100;
  uint32_t bonusId = 0;
  std::string setName;
  std::string vfxPath;
};

inline std::vector<uint8_t> encodeSetEffectTriggered(const SetEffectTriggeredPayload& p) {
  std::vector<uint8_t> data;
  data.reserve(37 + p.setName.size() + p.vfxPath.size());
  auto u16 = [&data](uint16_t v) {
    data.push_back(static_cast<uint8_t>(v & 0xFF));
    data.push_back(static_cast<uint8_t>((v >> 8) & 0xFF));
  };
  auto f32 = [&data](float f) {
    uint32_t u = 0;
    std::memcpy(&u, &f, sizeof(float));
    appendLootU32(data, u);
  };
  data.push_back(static_cast<uint8_t>(MovementMsgType::SetEffectTriggered));
  appendLootU32(data, p.ownerId);
  data.push_back(p.placement);
  data.push_back(p.targetType);
  appendLootU32(data, p.targetId);
  f32(p.x);
  f32(p.y);
  f32(p.z);
  u16(p.radius);
  u16(p.durationMs);
  u16(p.scalePercent);
  appendLootU32(data, p.bonusId);
  appendStringField(data, p.setName, 64);
  appendStringField(data, p.vfxPath, 255);
  return data;
}

inline bool decodeSetEffectTriggered(const std::vector<uint8_t>& data, SetEffectTriggeredPayload& p) {
  constexpr size_t kFixed = 33;
  if (data.size() < kFixed || data[0] != static_cast<uint8_t>(MovementMsgType::SetEffectTriggered)) {
    return false;
  }
  size_t off = 1;
  auto u16 = [&data, &off]() {
    const uint16_t v = static_cast<uint16_t>(data[off] | (data[off + 1] << 8));
    off += 2;
    return v;
  };
  auto f32 = [&data, &off]() {
    const uint32_t u = readLootU32(data, off);
    float f = 0.f;
    std::memcpy(&f, &u, sizeof(float));
    return f;
  };
  p.ownerId = readLootU32(data, off);
  p.placement = data[off++];
  p.targetType = data[off++];
  p.targetId = readLootU32(data, off);
  p.x = f32();
  p.y = f32();
  p.z = f32();
  p.radius = u16();
  p.durationMs = u16();
  p.scalePercent = u16();
  p.bonusId = readLootU32(data, off);
  return readStringField(data, off, p.setName, 64) && readStringField(data, off, p.vfxPath, 255);
}

// ---------------------------------------------------------------------------
// Opcode 160 (NetTimeSync, M0 da movimentação): o cliente manda [seq][clientMs] a ~1 Hz e a zone
// devolve na hora com o próprio relógio. Dá RTT, jitter e a diferença de relógio.
//   Cliente -> Servidor: [msgType][seq:u32][clientMs:u32]                 = 9 bytes
//   Servidor -> Cliente: [msgType][seq:u32][clientMs:u32][serverMs:u32]   = 13 bytes
// serverMs = relógio monotônico da zone (ms) truncado em 32 bits.
// ---------------------------------------------------------------------------
struct NetTimeSyncPayload {
  uint32_t seq = 0;
  uint32_t clientMs = 0;
  uint32_t serverMs = 0;
};

constexpr size_t kNetTimeSyncRequestSize = 9;
constexpr size_t kNetTimeSyncReplySize = 13;

inline std::vector<uint8_t> encodeNetTimeSyncRequest(const NetTimeSyncPayload& p) {
  std::vector<uint8_t> data;
  data.reserve(kNetTimeSyncRequestSize);
  data.push_back(static_cast<uint8_t>(MovementMsgType::NetTimeSync));
  appendLootU32(data, p.seq);
  appendLootU32(data, p.clientMs);
  return data;
}

inline bool decodeNetTimeSyncRequest(const std::vector<uint8_t>& data, NetTimeSyncPayload& p) {
  if (data.size() < kNetTimeSyncRequestSize ||
      data[0] != static_cast<uint8_t>(MovementMsgType::NetTimeSync)) {
    return false;
  }
  size_t off = 1;
  p.seq = readLootU32(data, off);
  p.clientMs = readLootU32(data, off);
  p.serverMs = 0;
  return true;
}

inline std::vector<uint8_t> encodeNetTimeSyncReply(const NetTimeSyncPayload& p) {
  std::vector<uint8_t> data;
  data.reserve(kNetTimeSyncReplySize);
  data.push_back(static_cast<uint8_t>(MovementMsgType::NetTimeSync));
  appendLootU32(data, p.seq);
  appendLootU32(data, p.clientMs);
  appendLootU32(data, p.serverMs);
  return data;
}

inline bool decodeNetTimeSyncReply(const std::vector<uint8_t>& data, NetTimeSyncPayload& p) {
  if (data.size() < kNetTimeSyncReplySize ||
      data[0] != static_cast<uint8_t>(MovementMsgType::NetTimeSync)) {
    return false;
  }
  size_t off = 1;
  p.seq = readLootU32(data, off);
  p.clientMs = readLootU32(data, off);
  p.serverMs = readLootU32(data, off);
  return true;
}

// ---------------------------------------------------------------------------
// Opcode 162 (BossMechanic, E6b): uma onda de mecânica de chefe. Só aviso e visual; o acerto é da zone
// no fim do telegraph (dano/efeitos pelos opcodes de sempre).
//   [msgType][npcId:u32][runId:u16][wave:u8][waveCount:u8][telegraphMs:u16][announce:str][hitVfxPath:str]
//   [n:u8] n x {[kind:u8][safe:u8][x:f32][y:f32][z:f32][yaw:f32][a:f32][b:f32]}
// kind: 0 círculo (a = raio), 1 anel (a = raio externo, b = interno), 2 linha (a = comprimento,
// b = largura, sai de x/y no yaw), 3 cone (a = alcance, b = abertura em graus).
// safe = 1: zona segura (desenhar em outra cor; quem está nela não toma a onda).
// announce só vem na 1ª onda. Strings: u16 + UTF-8 (announce até 200 bytes, VFX até 255).
// ---------------------------------------------------------------------------
struct BossMechanicShapeWire {
  uint8_t kind = 0;
  uint8_t safe = 0;
  float x = 0.f, y = 0.f, z = 0.f;
  float yawDeg = 0.f;
  float a = 0.f;
  float b = 0.f;
};

struct BossMechanicPayload {
  uint32_t npcId = 0;
  uint16_t runId = 0;
  uint8_t wave = 0;
  uint8_t waveCount = 1;
  uint16_t telegraphMs = 0;
  std::string announce;
  std::string hitVfxPath;
  std::vector<BossMechanicShapeWire> shapes;
};

constexpr size_t kBossMechanicMaxShapes = 32;
constexpr size_t kBossMechanicShapeBytes = 26;

inline std::vector<uint8_t> encodeBossMechanic(const BossMechanicPayload& p) {
  const size_t n = std::min(p.shapes.size(), kBossMechanicMaxShapes);
  std::vector<uint8_t> data;
  data.reserve(16 + p.announce.size() + p.hitVfxPath.size() + n * kBossMechanicShapeBytes);
  auto u16 = [&data](uint16_t v) {
    data.push_back(static_cast<uint8_t>(v & 0xFF));
    data.push_back(static_cast<uint8_t>((v >> 8) & 0xFF));
  };
  auto f32 = [&data](float f) {
    uint32_t u = 0;
    std::memcpy(&u, &f, sizeof(float));
    appendLootU32(data, u);
  };
  data.push_back(static_cast<uint8_t>(MovementMsgType::BossMechanic));
  appendLootU32(data, p.npcId);
  u16(p.runId);
  data.push_back(p.wave);
  data.push_back(p.waveCount);
  u16(p.telegraphMs);
  appendStringField(data, p.announce, 200);
  appendStringField(data, p.hitVfxPath, 255);
  data.push_back(static_cast<uint8_t>(n));
  for (size_t i = 0; i < n; ++i) {
    const BossMechanicShapeWire& s = p.shapes[i];
    data.push_back(s.kind);
    data.push_back(s.safe ? 1 : 0);
    f32(s.x);
    f32(s.y);
    f32(s.z);
    f32(s.yawDeg);
    f32(s.a);
    f32(s.b);
  }
  return data;
}

inline bool decodeBossMechanic(const std::vector<uint8_t>& data, BossMechanicPayload& p) {
  constexpr size_t kFixed = 1 + 4 + 2 + 1 + 1 + 2;
  if (data.size() < kFixed || data[0] != static_cast<uint8_t>(MovementMsgType::BossMechanic)) {
    return false;
  }
  size_t off = 1;
  auto u16 = [&data, &off]() {
    const uint16_t v = static_cast<uint16_t>(data[off] | (data[off + 1] << 8));
    off += 2;
    return v;
  };
  auto f32 = [&data, &off]() {
    const uint32_t u = readLootU32(data, off);
    float f = 0.f;
    std::memcpy(&f, &u, sizeof(float));
    return f;
  };
  p.npcId = readLootU32(data, off);
  p.runId = u16();
  p.wave = data[off++];
  p.waveCount = data[off++];
  p.telegraphMs = u16();
  if (!readStringField(data, off, p.announce, 200) || !readStringField(data, off, p.hitVfxPath, 255)) return false;
  if (off >= data.size()) return false;
  const size_t n = data[off++];
  if (n > kBossMechanicMaxShapes || off + n * kBossMechanicShapeBytes > data.size()) return false;
  p.shapes.clear();
  p.shapes.reserve(n);
  for (size_t i = 0; i < n; ++i) {
    BossMechanicShapeWire s;
    s.kind = data[off++];
    s.safe = data[off++];
    s.x = f32();
    s.y = f32();
    s.z = f32();
    s.yawDeg = f32();
    s.a = f32();
    s.b = f32();
    p.shapes.push_back(s);
  }
  return true;
}

// ---------------------------------------------------------------------------
// Opcode 163 (CombatFeelSync, F1 do PLANO_FLUIDEZ_COMBATE_UE561): valores globais da sensação de combate
// (Manager → Fórmulas de combate). Enviado na autenticação da sessão e a todos no reload_combat_formulas.
//   [msgType][shakeScalePct:u16][nearbyRadius:u16][nearbyScalePct:u16][hitStopScalePct:u16]
//   [critBonusPct:u16][vfxIntensityPct:u16]  = 13 bytes
//   F2: [inputBufferMs:u16]                    = 15 bytes
//   F3: [comboResetMs:u16]                     = 17 bytes
// Campos novos entram no fim; o cliente aceita frame mais curto (falta = padrão).
// ---------------------------------------------------------------------------
struct CombatFeelSyncPayload {
  uint16_t shakeScalePct = 100;
  uint16_t nearbyRadius = 1500;
  uint16_t nearbyScalePct = 35;
  uint16_t hitStopScalePct = 100;
  uint16_t critBonusPct = 50;
  uint16_t vfxIntensityPct = 100;
  /** F2: fila de comando do cliente (ms): comando apertado antes da ligação do golpe espera até ela. */
  uint16_t inputBufferMs = 450;
  /** F3: sem atacar por mais que isso (ms desde o último básico), o combo volta ao golpe 1. */
  uint16_t comboResetMs = 1600;
};

constexpr size_t kCombatFeelSyncMinSize = 13;
constexpr size_t kCombatFeelSyncSize = 17;

inline std::vector<uint8_t> encodeCombatFeelSync(const CombatFeelSyncPayload& p) {
  std::vector<uint8_t> data;
  data.reserve(kCombatFeelSyncSize);
  auto u16 = [&data](uint16_t v) {
    data.push_back(static_cast<uint8_t>(v & 0xFF));
    data.push_back(static_cast<uint8_t>((v >> 8) & 0xFF));
  };
  data.push_back(static_cast<uint8_t>(MovementMsgType::CombatFeelSync));
  u16(p.shakeScalePct);
  u16(p.nearbyRadius);
  u16(p.nearbyScalePct);
  u16(p.hitStopScalePct);
  u16(p.critBonusPct);
  u16(p.vfxIntensityPct);
  u16(p.inputBufferMs);
  u16(p.comboResetMs);
  return data;
}

inline bool decodeCombatFeelSync(const std::vector<uint8_t>& data, CombatFeelSyncPayload& p) {
  if (data.size() < kCombatFeelSyncMinSize || data[0] != static_cast<uint8_t>(MovementMsgType::CombatFeelSync)) {
    return false;
  }
  size_t off = 1;
  auto u16 = [&data, &off]() {
    const uint16_t v = static_cast<uint16_t>(data[off] | (data[off + 1] << 8));
    off += 2;
    return v;
  };
  p.shakeScalePct = u16();
  p.nearbyRadius = u16();
  p.nearbyScalePct = u16();
  p.hitStopScalePct = u16();
  p.critBonusPct = u16();
  p.vfxIntensityPct = u16();
  p.inputBufferMs = (off + 2 <= data.size()) ? u16() : static_cast<uint16_t>(450);
  p.comboResetMs = (off + 2 <= data.size()) ? u16() : static_cast<uint16_t>(1600);
  return true;
}

// ---------------------------------------------------------------------------
// Opcodes 164-166 (combate action A2/A3, PLANO_COMBATE_ACTION_UE561): estamina, corrida e guarda.
//   164 Cliente -> Servidor: [msgType][kind:u8 0=corrida 1=guarda][active:u8]            = 3 bytes
//   165 Servidor -> dono, kind 0 (estado): [msgType][0][stamina10:u16][guard10:u16][flags:u8]  = 7 bytes
//       flags: bit0 correndo, bit1 guarda erguida, bit2 guarda quebrada. Valores × 10.
//   165 Servidor -> dono, kind 1 (ajustes do Manager, na entrada e no reload):
//       [msgType][1][staminaMax:u16][staminaRegen10:u16][staminaRegenDelayMs:u16][dashCost10:u16]
//       [dashMinIntervalMs:u16][sprintCost10:u16][sprintMin10:u16][sprintSpeedPct:u16][guardMax:u16]
//       [guardMin10:u16][guardDrain10:u16][guardRegen10:u16][guardRegenDelayMs:u16][guardMoveSpeedPct:u16]
//       [parryWindowMs:u16]                                                              = 32 bytes
//   166 Servidor -> AOI: [msgType][playerId:u32][event:u8][sourceType:u8][sourceId:u32]  = 11 bytes
//       A8 (trailing): [durationMs:u16] nos eventos 7 (guarda de skill) e 8 (esquiva perfeita) = 13 bytes
// Campos novos entram no fim; os decoders aceitam frame mais longo.
// ---------------------------------------------------------------------------
/** A10: Charge = golpe carregado (active 1 = começou a segurar o LMB, 0 = desistiu sem soltar o golpe). */
enum class ActionInputKind : uint8_t { Sprint = 0, Guard = 1, Charge = 2 };

struct ActionInputPayload {
  uint8_t kind = 0;
  bool active = false;
};

constexpr size_t kActionInputSize = 3;

inline std::vector<uint8_t> encodeActionInput(const ActionInputPayload& p) {
  return {static_cast<uint8_t>(MovementMsgType::ActionInput), p.kind, static_cast<uint8_t>(p.active ? 1 : 0)};
}

inline bool decodeActionInput(const std::vector<uint8_t>& data, ActionInputPayload& p) {
  if (data.size() < kActionInputSize || data[0] != static_cast<uint8_t>(MovementMsgType::ActionInput)) return false;
  if (data[1] > static_cast<uint8_t>(ActionInputKind::Charge)) return false;
  p.kind = data[1];
  p.active = data[2] != 0;
  return true;
}

constexpr uint8_t kActionVitalsKindState = 0;
constexpr uint8_t kActionVitalsKindConfig = 1;

struct ActionVitalsStatePayload {
  uint16_t stamina10 = 0;
  uint16_t guard10 = 0;
  uint8_t flags = 0;
  /** A10 (trailing): fúria atual ×10 e máximo da classe. furyMax 0 = classe sem fúria (frame de 7 = sem fúria). */
  uint16_t fury10 = 0;
  uint16_t furyMax = 0;
};

constexpr size_t kActionVitalsStateSize = 7;
/** A10: com a fúria no fim (11 bytes). */
constexpr size_t kActionVitalsStateSizeWithFury = 11;

struct ActionVitalsConfigPayload {
  uint16_t staminaMax = 100;
  uint16_t staminaRegen10 = 200;
  uint16_t staminaRegenDelayMs = 800;
  uint16_t dashCost10 = 250;
  uint16_t dashMinIntervalMs = 350;
  uint16_t sprintCost10 = 120;
  uint16_t sprintMin10 = 100;
  uint16_t sprintSpeedPct = 150;
  uint16_t guardMax = 100;
  uint16_t guardMin10 = 200;
  uint16_t guardDrain10 = 50;
  uint16_t guardRegen10 = 150;
  uint16_t guardRegenDelayMs = 1500;
  uint16_t guardMoveSpeedPct = 50;
  uint16_t parryWindowMs = 150;
};

constexpr size_t kActionVitalsConfigSize = 32;

namespace ActionWire {
inline void putU16(std::vector<uint8_t>& d, uint16_t v) {
  d.push_back(static_cast<uint8_t>(v & 0xFF));
  d.push_back(static_cast<uint8_t>((v >> 8) & 0xFF));
}
inline void putU32(std::vector<uint8_t>& d, uint32_t v) {
  for (int i = 0; i < 4; ++i) d.push_back(static_cast<uint8_t>((v >> (8 * i)) & 0xFF));
}
inline uint16_t getU16(const std::vector<uint8_t>& d, size_t off) {
  return static_cast<uint16_t>(d[off] | (d[off + 1] << 8));
}
inline uint32_t getU32(const std::vector<uint8_t>& d, size_t off) {
  return static_cast<uint32_t>(d[off]) | (static_cast<uint32_t>(d[off + 1]) << 8) |
         (static_cast<uint32_t>(d[off + 2]) << 16) | (static_cast<uint32_t>(d[off + 3]) << 24);
}
}  // namespace ActionWire

inline std::vector<uint8_t> encodeActionVitalsState(const ActionVitalsStatePayload& p) {
  std::vector<uint8_t> d;
  d.reserve(kActionVitalsStateSize);
  d.push_back(static_cast<uint8_t>(MovementMsgType::ActionVitals));
  d.push_back(kActionVitalsKindState);
  ActionWire::putU16(d, p.stamina10);
  ActionWire::putU16(d, p.guard10);
  d.push_back(p.flags);
  if (p.furyMax > 0) {
    ActionWire::putU16(d, p.fury10);
    ActionWire::putU16(d, p.furyMax);
  }
  return d;
}

inline bool decodeActionVitalsState(const std::vector<uint8_t>& data, ActionVitalsStatePayload& p) {
  if (data.size() < kActionVitalsStateSize || data[0] != static_cast<uint8_t>(MovementMsgType::ActionVitals) ||
      data[1] != kActionVitalsKindState) {
    return false;
  }
  p.stamina10 = ActionWire::getU16(data, 2);
  p.guard10 = ActionWire::getU16(data, 4);
  p.flags = data[6];
  p.fury10 = data.size() >= kActionVitalsStateSizeWithFury ? ActionWire::getU16(data, 7) : 0;
  p.furyMax = data.size() >= kActionVitalsStateSizeWithFury ? ActionWire::getU16(data, 9) : 0;
  return true;
}

inline std::vector<uint8_t> encodeActionVitalsConfig(const ActionVitalsConfigPayload& p) {
  std::vector<uint8_t> d;
  d.reserve(kActionVitalsConfigSize);
  d.push_back(static_cast<uint8_t>(MovementMsgType::ActionVitals));
  d.push_back(kActionVitalsKindConfig);
  for (const uint16_t v : {p.staminaMax, p.staminaRegen10, p.staminaRegenDelayMs, p.dashCost10, p.dashMinIntervalMs,
                           p.sprintCost10, p.sprintMin10, p.sprintSpeedPct, p.guardMax, p.guardMin10, p.guardDrain10,
                           p.guardRegen10, p.guardRegenDelayMs, p.guardMoveSpeedPct, p.parryWindowMs}) {
    ActionWire::putU16(d, v);
  }
  return d;
}

inline bool decodeActionVitalsConfig(const std::vector<uint8_t>& data, ActionVitalsConfigPayload& p) {
  if (data.size() < kActionVitalsConfigSize || data[0] != static_cast<uint8_t>(MovementMsgType::ActionVitals) ||
      data[1] != kActionVitalsKindConfig) {
    return false;
  }
  uint16_t* fields[] = {&p.staminaMax, &p.staminaRegen10, &p.staminaRegenDelayMs, &p.dashCost10,
                        &p.dashMinIntervalMs, &p.sprintCost10, &p.sprintMin10, &p.sprintSpeedPct, &p.guardMax,
                        &p.guardMin10, &p.guardDrain10, &p.guardRegen10, &p.guardRegenDelayMs,
                        &p.guardMoveSpeedPct, &p.parryWindowMs};
  size_t off = 2;
  for (uint16_t* f : fields) {
    *f = ActionWire::getU16(data, off);
    off += 2;
  }
  return true;
}

// 5/6: corrida começou/parou (os outros players trocam a animação de corrida).
enum class GuardEventKind : uint8_t {
  Lowered = 0,
  Raised = 1,
  Blocked = 2,
  Parried = 3,
  Broken = 4,
  SprintStarted = 5,
  SprintStopped = 6,
  // A8: guarda frontal de skill ligada (durationMs no fim do frame = quanto dura).
  SkillGuard = 7,
  // A8: esquiva perfeita (golpe caiu no começo do dash): estamina de volta + crítico no próximo golpe.
  PerfectDodge = 8,
  // A10: golpe carregado começou (durationMs = tempo até a carga máxima; sourceId = % de velocidade ao andar
  // carregando, sourceType 0) / terminou (soltou ou cancelou).
  ChargeStarted = 9,
  ChargeEnded = 10,
  // A10 (Templar/Martial): parry armou o contra-golpe da classe (durationMs = janela do crítico/pulo de combo).
  ParryCounter = 11
};

struct GuardEventPayload {
  uint32_t playerId = 0;
  uint8_t event = 0;
  uint8_t sourceType = 0;  // CombatTargetType (0 = sem origem)
  uint32_t sourceId = 0;
  /** A8 (trailing): duração em ms (SkillGuard; PerfectDodge = janela do crítico). 0 = não vai no frame. */
  uint16_t durationMs = 0;
};

constexpr size_t kGuardEventSize = 11;
/** A8: com durationMs > 0 o frame ganha [durationMs:u16] no fim (13 bytes). Frame de 11 = duração 0. */
constexpr size_t kGuardEventSizeWithDuration = 13;

inline std::vector<uint8_t> encodeGuardEvent(const GuardEventPayload& p) {
  std::vector<uint8_t> d;
  d.reserve(kGuardEventSize);
  d.push_back(static_cast<uint8_t>(MovementMsgType::GuardEvent));
  ActionWire::putU32(d, p.playerId);
  d.push_back(p.event);
  d.push_back(p.sourceType);
  ActionWire::putU32(d, p.sourceId);
  if (p.durationMs > 0) ActionWire::putU16(d, p.durationMs);
  return d;
}

inline bool decodeGuardEvent(const std::vector<uint8_t>& data, GuardEventPayload& p) {
  if (data.size() < kGuardEventSize || data[0] != static_cast<uint8_t>(MovementMsgType::GuardEvent)) return false;
  p.playerId = ActionWire::getU32(data, 1);
  p.event = data[5];
  p.sourceType = data[6];
  p.sourceId = ActionWire::getU32(data, 7);
  p.durationMs = data.size() >= kGuardEventSizeWithDuration ? ActionWire::getU16(data, 11) : 0;
  return true;
}

// =============================================================================
// Opcode 167 — aviso de golpe de NPC (A5 do PLANO_MIGRACAO_ACTION_UE561, NPCs legíveis)
// Servidor -> AOI do NPC: [167][npcId:u32][kind:u8][impactMs:u16][flags:u8] = 9 bytes.
// kind 0 = golpe básico, 1 = skill. impactMs = quanto falta até o impacto. flags = NpcStrike::StrikeFlags
// (bit0 imbloqueável, bit1 inaparável). O cliente mostra o aviso sobre a cabeça do NPC.
// =============================================================================
struct NpcStrikeWarningPayload {
  uint32_t npcId = 0;
  uint8_t kind = 0;
  uint16_t impactMs = 0;
  uint8_t flags = 0;
  /** Trailing (cone no chão): [reach:u16][arcDeg:u16][yawTenths:i16]. reach 0 = sem cone (skill à distância). */
  uint16_t reach = 0;
  uint16_t arcDeg = 0;
  float yawDeg = 0.f;
};

constexpr size_t kNpcStrikeWarningSize = 9;
constexpr size_t kNpcStrikeWarningFullSize = 15;

inline std::vector<uint8_t> encodeNpcStrikeWarning(const NpcStrikeWarningPayload& p) {
  std::vector<uint8_t> d;
  d.reserve(kNpcStrikeWarningSize);
  d.push_back(static_cast<uint8_t>(MovementMsgType::NpcStrikeWarning));
  ActionWire::putU32(d, p.npcId);
  d.push_back(p.kind);
  ActionWire::putU16(d, p.impactMs);
  d.push_back(p.flags);
  ActionWire::putU16(d, p.reach);
  ActionWire::putU16(d, p.arcDeg);
  float yaw = std::fmod(p.yawDeg, 360.f);
  if (yaw > 180.f) yaw -= 360.f;
  if (yaw < -180.f) yaw += 360.f;
  const auto yawT = static_cast<int16_t>(std::lround(yaw * 10.f));
  ActionWire::putU16(d, static_cast<uint16_t>(yawT));
  return d;
}

inline bool decodeNpcStrikeWarning(const std::vector<uint8_t>& data, NpcStrikeWarningPayload& p) {
  if (data.size() < kNpcStrikeWarningSize || data[0] != static_cast<uint8_t>(MovementMsgType::NpcStrikeWarning)) {
    return false;
  }
  p.npcId = ActionWire::getU32(data, 1);
  p.kind = data[5];
  p.impactMs = ActionWire::getU16(data, 6);
  p.flags = data[8];
  p.reach = 0;
  p.arcDeg = 0;
  p.yawDeg = 0.f;
  if (data.size() >= kNpcStrikeWarningFullSize) {
    p.reach = ActionWire::getU16(data, 9);
    p.arcDeg = ActionWire::getU16(data, 11);
    p.yawDeg = static_cast<float>(static_cast<int16_t>(ActionWire::getU16(data, 13))) / 10.f;
  }
  return true;
}

// =============================================================================
// 168 PoiseState (A7, HUD do equilíbrio): Servidor -> player alvo e player atacante.
// [168][targetType u8: 0 player, 1 npc][targetId u32][current u16][max u16][regenPerSec u16][regenDelayMs u16]
// Sai só quando o equilíbrio muda num golpe (ou quebra). O cliente extrapola a recuperação:
// parado por regenDelayMs a partir do recebimento, depois +regenPerSec por segundo até o máximo.
// =============================================================================
struct PoiseStatePayload {
  uint8_t targetType = 0;
  uint32_t targetId = 0;
  uint16_t current = 0;
  uint16_t max = 0;
  uint16_t regenPerSec = 0;
  uint16_t regenDelayMs = 0;
};

constexpr size_t kPoiseStateSize = 14;

inline std::vector<uint8_t> encodePoiseState(const PoiseStatePayload& p) {
  std::vector<uint8_t> d;
  d.reserve(kPoiseStateSize);
  d.push_back(static_cast<uint8_t>(MovementMsgType::PoiseState));
  d.push_back(p.targetType);
  ActionWire::putU32(d, p.targetId);
  ActionWire::putU16(d, p.current);
  ActionWire::putU16(d, p.max);
  ActionWire::putU16(d, p.regenPerSec);
  ActionWire::putU16(d, p.regenDelayMs);
  return d;
}

inline bool decodePoiseState(const std::vector<uint8_t>& data, PoiseStatePayload& p) {
  if (data.size() < kPoiseStateSize || data[0] != static_cast<uint8_t>(MovementMsgType::PoiseState)) {
    return false;
  }
  p.targetType = data[1];
  p.targetId = ActionWire::getU32(data, 2);
  p.current = ActionWire::getU16(data, 6);
  p.max = ActionWire::getU16(data, 8);
  p.regenPerSec = ActionWire::getU16(data, 10);
  p.regenDelayMs = ActionWire::getU16(data, 12);
  return true;
}

// =============================================================================
// 169 ChannelBeam (A10, feixe canalizado do DarkMage, skills.aim_mode 9).
// Cliente -> servidor (só quem canaliza):
//   kind 0 Aim:  [169][0][skillId u32][yawDeg f32]   direção da cruz (~10 Hz)
//   kind 1 Stop: [169][1][skillId u32]               soltou/apertou de novo
// Servidor -> clientes próximos:
//   kind 2 Start:  [169][2][sourceId u32][skillId u32][yawDeg f32][length u16][width u16][durationMs u32]
//                  [tickMs u16][movePct u8][vfxPath str u16+utf8][tipVfxPath str u16+utf8]
//                  vfxPath = feixe (Niagara com User.BeamStart/User.BeamEnd); tipVfxPath = pulso na ponta a cada tick
//   kind 3 Update: [169][3][sourceId u32][yawDeg f32]            direção autoritativa (giro limitado)
//   kind 4 End:    [169][4][sourceId u32][reason u8]             0 acabou, 1 parou, 2 interrompido
// =============================================================================
enum class ChannelBeamKind : uint8_t { Aim = 0, Stop = 1, Start = 2, Update = 3, End = 4 };
enum class ChannelEndReason : uint8_t { Finished = 0, Stopped = 1, Interrupted = 2 };

namespace ChannelWire {
inline void putF32(std::vector<uint8_t>& d, float f) {
  uint32_t u = 0;
  std::memcpy(&u, &f, sizeof(u));
  ActionWire::putU32(d, u);
}
inline float getF32(const std::vector<uint8_t>& d, size_t off) {
  const uint32_t u = ActionWire::getU32(d, off);
  float f = 0.f;
  std::memcpy(&f, &u, sizeof(f));
  return f;
}
}  // namespace ChannelWire

struct ChannelBeamClientPayload {
  uint8_t kind = 0;
  uint32_t skillId = 0;
  float yawDeg = 0.f;
};

inline std::vector<uint8_t> encodeChannelBeamClient(const ChannelBeamClientPayload& p) {
  std::vector<uint8_t> d;
  d.reserve(10);
  d.push_back(static_cast<uint8_t>(MovementMsgType::ChannelBeam));
  d.push_back(p.kind);
  ActionWire::putU32(d, p.skillId);
  if (p.kind == static_cast<uint8_t>(ChannelBeamKind::Aim)) ChannelWire::putF32(d, p.yawDeg);
  return d;
}

inline bool decodeChannelBeamClient(const std::vector<uint8_t>& data, ChannelBeamClientPayload& p) {
  if (data.size() < 6 || data[0] != static_cast<uint8_t>(MovementMsgType::ChannelBeam)) return false;
  p.kind = data[1];
  p.skillId = ActionWire::getU32(data, 2);
  if (p.kind == static_cast<uint8_t>(ChannelBeamKind::Aim)) {
    if (data.size() < 10) return false;
    p.yawDeg = ChannelWire::getF32(data, 6);
    return std::isfinite(p.yawDeg);
  }
  return p.kind == static_cast<uint8_t>(ChannelBeamKind::Stop);
}

struct ChannelBeamStartPayload {
  uint32_t sourceId = 0;
  uint32_t skillId = 0;
  float yawDeg = 0.f;
  uint16_t length = 0;
  uint16_t width = 0;
  uint32_t durationMs = 0;
  uint16_t tickMs = 0;
  uint8_t movePct = 0;
  std::string vfxPath;
  std::string tipVfxPath;
};

inline std::vector<uint8_t> encodeChannelBeamStart(const ChannelBeamStartPayload& p) {
  std::vector<uint8_t> d;
  d.reserve(32 + p.vfxPath.size());
  d.push_back(static_cast<uint8_t>(MovementMsgType::ChannelBeam));
  d.push_back(static_cast<uint8_t>(ChannelBeamKind::Start));
  ActionWire::putU32(d, p.sourceId);
  ActionWire::putU32(d, p.skillId);
  ChannelWire::putF32(d, p.yawDeg);
  ActionWire::putU16(d, p.length);
  ActionWire::putU16(d, p.width);
  ActionWire::putU32(d, p.durationMs);
  ActionWire::putU16(d, p.tickMs);
  d.push_back(p.movePct);
  appendStringField(d, p.vfxPath, 255);
  appendStringField(d, p.tipVfxPath, 255);
  return d;
}

inline bool decodeChannelBeamStart(const std::vector<uint8_t>& data, ChannelBeamStartPayload& p) {
  constexpr size_t kFixed = 25;
  if (data.size() < kFixed || data[0] != static_cast<uint8_t>(MovementMsgType::ChannelBeam) ||
      data[1] != static_cast<uint8_t>(ChannelBeamKind::Start)) {
    return false;
  }
  p.sourceId = ActionWire::getU32(data, 2);
  p.skillId = ActionWire::getU32(data, 6);
  p.yawDeg = ChannelWire::getF32(data, 10);
  p.length = ActionWire::getU16(data, 14);
  p.width = ActionWire::getU16(data, 16);
  p.durationMs = ActionWire::getU32(data, 18);
  p.tickMs = ActionWire::getU16(data, 22);
  p.movePct = data[24];
  size_t off = kFixed;
  p.vfxPath.clear();
  p.tipVfxPath.clear();
  if (off < data.size() && readStringField(data, off, p.vfxPath, 255) && off < data.size()) {
    readStringField(data, off, p.tipVfxPath, 255);
  }
  return true;
}

inline std::vector<uint8_t> encodeChannelBeamUpdate(uint32_t sourceId, float yawDeg) {
  std::vector<uint8_t> d;
  d.reserve(10);
  d.push_back(static_cast<uint8_t>(MovementMsgType::ChannelBeam));
  d.push_back(static_cast<uint8_t>(ChannelBeamKind::Update));
  ActionWire::putU32(d, sourceId);
  ChannelWire::putF32(d, yawDeg);
  return d;
}

inline std::vector<uint8_t> encodeChannelBeamEnd(uint32_t sourceId, ChannelEndReason reason) {
  std::vector<uint8_t> d;
  d.reserve(7);
  d.push_back(static_cast<uint8_t>(MovementMsgType::ChannelBeam));
  d.push_back(static_cast<uint8_t>(ChannelBeamKind::End));
  ActionWire::putU32(d, sourceId);
  d.push_back(static_cast<uint8_t>(reason));
  return d;
}

} // namespace Zone
} // namespace Umbra
