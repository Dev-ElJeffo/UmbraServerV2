// test_channels.cpp — canais (Fase 1): codec 141-144, ticket trailing no 109 e faixas de lotação.
#include <gtest/gtest.h>

#include "zone/ChannelDirectory.hpp"
#include "zone/MovementProtocol.hpp"

using namespace Umbra::Zone;

namespace {
const std::string kTicket(64, 'a');
}

TEST(ChannelProtocol, SessionAuthOldFrameHasNoTicket) {
  const auto frame = encodeSessionAuthNotify("jwt.token.aqui");
  std::string token, ticket;
  ASSERT_TRUE(decodeSessionAuthNotify(frame, token, ticket));
  EXPECT_EQ(token, "jwt.token.aqui");
  EXPECT_TRUE(ticket.empty());
}

TEST(ChannelProtocol, SessionAuthTrailingTicketRoundTrip) {
  const auto frame = encodeSessionAuthNotify("jwt", kTicket);
  std::string token, ticket;
  ASSERT_TRUE(decodeSessionAuthNotify(frame, token, ticket));
  EXPECT_EQ(token, "jwt");
  EXPECT_EQ(ticket, kTicket);
  // O decoder antigo (só token) continua aceitando o frame novo.
  std::string onlyToken;
  ASSERT_TRUE(decodeSessionAuthNotify(frame, onlyToken));
  EXPECT_EQ(onlyToken, "jwt");
}

TEST(ChannelProtocol, MalformedTicketBecomesNormalLogin) {
  std::string token, ticket;
  // Tamanho errado.
  ASSERT_TRUE(decodeSessionAuthNotify(encodeSessionAuthNotify("jwt", "abc"), token, ticket));
  EXPECT_TRUE(ticket.empty());
  // Não-hex (maiúscula/símbolo) com 64 caracteres.
  ASSERT_TRUE(decodeSessionAuthNotify(encodeSessionAuthNotify("jwt", std::string(64, 'Z')), token, ticket));
  EXPECT_TRUE(ticket.empty());
  // Campo trailing truncado no meio.
  auto frame = encodeSessionAuthNotify("jwt", kTicket);
  frame.resize(frame.size() - 10);
  ASSERT_TRUE(decodeSessionAuthNotify(frame, token, ticket));
  EXPECT_TRUE(ticket.empty());
}

TEST(ChannelProtocol, ChannelListRoundTrip) {
  std::vector<ChannelListEntry> in{{7, 1, 1, kChannelFlagParty, 1}, {8, 2, 3, 0, 0}};
  std::vector<ChannelListEntry> out;
  ASSERT_TRUE(decodeChannelList(encodeChannelList(in), out));
  ASSERT_EQ(out.size(), 2u);
  EXPECT_EQ(out[0].serverId, 7u);
  EXPECT_EQ(out[0].channelNo, 1);
  EXPECT_EQ(out[0].flags, kChannelFlagParty);
  EXPECT_EQ(out[0].isCurrent, 1);
  EXPECT_EQ(out[1].serverId, 8u);
  EXPECT_EQ(out[1].load, 3);
}

TEST(ChannelProtocol, ChannelListRejectsTruncatedFrame) {
  auto frame = encodeChannelList({{7, 1, 1, 0, 1}});
  frame.pop_back();
  std::vector<ChannelListEntry> out;
  EXPECT_FALSE(decodeChannelList(frame, out));
}

TEST(ChannelProtocol, SwitchRequestClampsUnknownReason) {
  uint32_t target = 0;
  uint8_t reason = 0;
  ASSERT_TRUE(decodeChannelSwitchRequest(encodeChannelSwitchRequest(42, 2), target, reason));
  EXPECT_EQ(target, 42u);
  EXPECT_EQ(reason, 2);
  ASSERT_TRUE(decodeChannelSwitchRequest(encodeChannelSwitchRequest(42, 200), target, reason));
  EXPECT_EQ(reason, 0);  // motivo desconhecido = lista
  EXPECT_FALSE(decodeChannelSwitchRequest(encodeChannelSwitchRequest(0, 0), target, reason));
}

TEST(ChannelProtocol, SwitchResultRoundTrip) {
  const auto frame = encodeChannelSwitchResult(ChannelSwitchStatus::Ok, 0, "wss://jogo/z/8", kTicket);
  uint8_t status = 99;
  uint16_t cooldown = 99;
  std::string url, ticket;
  ASSERT_TRUE(decodeChannelSwitchResult(frame, status, cooldown, url, ticket));
  EXPECT_EQ(status, static_cast<uint8_t>(ChannelSwitchStatus::Ok));
  EXPECT_EQ(cooldown, 0);
  EXPECT_EQ(url, "wss://jogo/z/8");
  EXPECT_EQ(ticket, kTicket);

  const auto denied = encodeChannelSwitchResult(ChannelSwitchStatus::Cooldown, 45, "", "");
  ASSERT_TRUE(decodeChannelSwitchResult(denied, status, cooldown, url, ticket));
  EXPECT_EQ(status, static_cast<uint8_t>(ChannelSwitchStatus::Cooldown));
  EXPECT_EQ(cooldown, 45);
  EXPECT_TRUE(url.empty());
  EXPECT_TRUE(ticket.empty());
}

// Arena etapa A: levelPath trailing no 144 (viagem entre mapas).
TEST(ChannelProtocol, SwitchResultLevelPathTrailing) {
  const std::string level = "/Game/Maps/Arena/Lvl_Arena_Hub.Lvl_Arena_Hub";
  const auto withLevel = encodeChannelSwitchResult(ChannelSwitchStatus::Ok, 0, "wss://jogo/z/9", kTicket, level);
  const auto sameMap = encodeChannelSwitchResult(ChannelSwitchStatus::Ok, 0, "wss://jogo/z/9", kTicket);
  // Sem level o frame é idêntico ao antigo (cliente antigo segue igual na troca de canal).
  EXPECT_EQ(withLevel.size(), sameMap.size() + 2 + level.size());

  uint8_t status = 0;
  uint16_t cooldown = 0;
  std::string url, ticket, levelOut = "lixo";
  ASSERT_TRUE(decodeChannelSwitchResult(withLevel, status, cooldown, url, ticket, &levelOut));
  EXPECT_EQ(url, "wss://jogo/z/9");
  EXPECT_EQ(ticket, kTicket);
  EXPECT_EQ(levelOut, level);

  ASSERT_TRUE(decodeChannelSwitchResult(sameMap, status, cooldown, url, ticket, &levelOut));
  EXPECT_TRUE(levelOut.empty());

  // Decoder antigo (sem o ponteiro) continua aceitando o frame novo.
  ASSERT_TRUE(decodeChannelSwitchResult(withLevel, status, cooldown, url, ticket));
  EXPECT_EQ(ticket, kTicket);
}

TEST(ChannelProtocol, ArenaReasonIsServerOnly) {
  // O 143 do cliente nunca carrega o motivo Arena (4): o decoder corta para "lista".
  uint32_t target = 0;
  uint8_t reason = 0;
  ASSERT_TRUE(decodeChannelSwitchRequest(
      encodeChannelSwitchRequest(42, static_cast<uint8_t>(ChannelSwitchReason::Arena)), target, reason));
  EXPECT_EQ(reason, 0);
}

TEST(ChannelDirectoryRules, LoadBands) {
  EXPECT_EQ(ChannelDirectory::loadBand(0, 60, 80), 0);
  EXPECT_EQ(ChannelDirectory::loadBand(10, 60, 80), 1);
  EXPECT_EQ(ChannelDirectory::loadBand(60, 60, 80), 2);
  EXPECT_EQ(ChannelDirectory::loadBand(79, 60, 80), 2);
  EXPECT_EQ(ChannelDirectory::loadBand(80, 60, 80), 3);
  EXPECT_EQ(ChannelDirectory::loadBand(500, 60, 80), 3);
}
