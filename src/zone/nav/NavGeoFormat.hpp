#pragma once
// NavGeoFormat.hpp — arquivo .navgeo: a navmesh do UE exportada como triângulos (Umbra.Nav.Export).
// Guia: docs_main/GUIA_NAVMESH_UE561.md (§2 explica cada campo).
//
// O UE 5 usa uma Detour modificada (coordenadas em double e structs próprias): os bytes da navmesh
// dele não carregam na Detour oficial. Por isso o editor exporta só a superfície andável (os triângulos
// de detalhe de cada polígono) e a zone remonta a navmesh com a Recast oficial (NavMeshBuilder).
//
// Layout (little-endian, sem padding). O exportador do UE (UmbraNavExport.cpp) grava exatamente isto:
//   char[8]  magic        "UNAVGEO1"
//   u32      version      1
//   u16+utf8 levelName    nome curto do level (Lvl_X), até 256 bytes
//   f32 x6   agent        radius, height, maxStep, maxSlopeDeg, cellSize, cellHeight (cm/graus, do RecastNavMesh)
//   u32      vertCount
//   u32      triCount
//   f32      verts[vertCount*3]   x, y, z em coordenadas do mundo do UE (cm, Z para cima)
//   u32      tris[triCount*3]     índices em verts
//   u8       areas[triCount]      área do UE (63 = padrão); a v1 trata todas como andáveis
#include <algorithm>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <string>
#include <vector>

namespace Umbra {
namespace Zone {
namespace Nav {

/** Parâmetros do agente (RecastNavMesh do editor). Usados para remontar a navmesh do mesmo jeito. */
struct NavAgentParams {
  float radius = 35.f;
  float height = 144.f;
  float maxStep = 35.f;
  float maxSlopeDeg = 44.f;
  float cellSize = 25.f;
  float cellHeight = 10.f;
};

/** Superfície andável de um level (conteúdo do .navgeo). */
struct NavGeo {
  std::string levelName;
  NavAgentParams agent;
  std::vector<float> verts;     // x, y, z (UE, cm)
  std::vector<uint32_t> tris;   // 3 índices por triângulo
  std::vector<uint8_t> areas;   // 1 por triângulo
};

namespace NavGeoFile {

inline constexpr char kMagic[8] = {'U', 'N', 'A', 'V', 'G', 'E', 'O', '1'};
inline constexpr uint32_t kVersion = 1;
// Teto de sanidade (arquivo corrompido não pode pedir 4 GB de memória).
inline constexpr uint32_t kMaxVerts = 20u * 1000u * 1000u;
inline constexpr uint32_t kMaxTris = 20u * 1000u * 1000u;
inline constexpr uint16_t kMaxNameBytes = 256;

namespace detail {
template <typename T>
inline void put(std::vector<uint8_t>& out, const T& v) {
  const auto* p = reinterpret_cast<const uint8_t*>(&v);
  out.insert(out.end(), p, p + sizeof(T));
}
struct Reader {
  const uint8_t* data;
  size_t size;
  size_t pos = 0;
  template <typename T>
  bool get(T& v) {
    if (pos + sizeof(T) > size) return false;
    std::memcpy(&v, data + pos, sizeof(T));
    pos += sizeof(T);
    return true;
  }
  bool bytes(void* dst, size_t n) {
    if (n > size - pos || pos > size) return false;
    std::memcpy(dst, data + pos, n);
    pos += n;
    return true;
  }
};
}  // namespace detail

/** Serializa (usado pelos testes; o UE grava o mesmo layout). */
inline std::vector<uint8_t> encode(const NavGeo& g) {
  std::vector<uint8_t> out;
  out.insert(out.end(), kMagic, kMagic + 8);
  detail::put(out, kVersion);
  const uint16_t nameLen = static_cast<uint16_t>(std::min<size_t>(g.levelName.size(), kMaxNameBytes));
  detail::put(out, nameLen);
  out.insert(out.end(), g.levelName.begin(), g.levelName.begin() + nameLen);
  const float agent[6] = {g.agent.radius,      g.agent.height,   g.agent.maxStep,
                          g.agent.maxSlopeDeg, g.agent.cellSize, g.agent.cellHeight};
  for (float f : agent) detail::put(out, f);
  const uint32_t vertCount = static_cast<uint32_t>(g.verts.size() / 3);
  const uint32_t triCount = static_cast<uint32_t>(g.tris.size() / 3);
  detail::put(out, vertCount);
  detail::put(out, triCount);
  for (uint32_t i = 0; i < vertCount * 3; ++i) detail::put(out, g.verts[i]);
  for (uint32_t i = 0; i < triCount * 3; ++i) detail::put(out, g.tris[i]);
  for (uint32_t i = 0; i < triCount; ++i) out.push_back(i < g.areas.size() ? g.areas[i] : 63);
  return out;
}

/** Lê e valida (índices dentro de verts, tetos de tamanho). false = erro em `err`. */
inline bool decode(const uint8_t* data, size_t size, NavGeo& g, std::string& err) {
  detail::Reader r{data, size};
  char magic[8];
  uint32_t version = 0;
  if (!r.bytes(magic, 8) || std::memcmp(magic, kMagic, 8) != 0) {
    err = "não é um .navgeo (magic inválido)";
    return false;
  }
  if (!r.get(version) || version != kVersion) {
    err = "versão do .navgeo não suportada";
    return false;
  }
  uint16_t nameLen = 0;
  if (!r.get(nameLen) || nameLen > kMaxNameBytes) {
    err = "nome do level inválido";
    return false;
  }
  g.levelName.assign(nameLen, '\0');
  if (nameLen > 0 && !r.bytes(&g.levelName[0], nameLen)) {
    err = "arquivo truncado (nome)";
    return false;
  }
  float agent[6];
  for (float& f : agent) {
    if (!r.get(f)) {
      err = "arquivo truncado (agente)";
      return false;
    }
  }
  g.agent = NavAgentParams{agent[0], agent[1], agent[2], agent[3], agent[4], agent[5]};
  if (!(g.agent.cellSize > 0.5f) || !(g.agent.cellHeight > 0.5f) || !(g.agent.height > 1.f) ||
      g.agent.radius < 0.f || g.agent.maxStep < 0.f) {
    err = "parâmetros do agente inválidos";
    return false;
  }
  uint32_t vertCount = 0;
  uint32_t triCount = 0;
  if (!r.get(vertCount) || !r.get(triCount) || vertCount > kMaxVerts || triCount > kMaxTris) {
    err = "contagem de vértices/triângulos inválida";
    return false;
  }
  g.verts.resize(static_cast<size_t>(vertCount) * 3);
  g.tris.resize(static_cast<size_t>(triCount) * 3);
  g.areas.resize(triCount);
  if ((vertCount > 0 && !r.bytes(g.verts.data(), g.verts.size() * sizeof(float))) ||
      (triCount > 0 && !r.bytes(g.tris.data(), g.tris.size() * sizeof(uint32_t))) ||
      (triCount > 0 && !r.bytes(g.areas.data(), g.areas.size()))) {
    err = "arquivo truncado (geometria)";
    return false;
  }
  for (uint32_t idx : g.tris) {
    if (idx >= vertCount) {
      err = "triângulo aponta para vértice inexistente";
      return false;
    }
  }
  return true;
}

inline bool readFile(const std::string& path, std::vector<uint8_t>& bytes) {
  std::ifstream in(path, std::ios::binary);
  if (!in) return false;
  in.seekg(0, std::ios::end);
  const std::streamoff len = in.tellg();
  if (len < 0) return false;
  in.seekg(0, std::ios::beg);
  bytes.resize(static_cast<size_t>(len));
  return len == 0 || static_cast<bool>(in.read(reinterpret_cast<char*>(bytes.data()), len));
}

inline bool writeFile(const std::string& path, const std::vector<uint8_t>& bytes) {
  std::ofstream out(path, std::ios::binary | std::ios::trunc);
  if (!out) return false;
  out.write(reinterpret_cast<const char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
  return static_cast<bool>(out);
}

}  // namespace NavGeoFile
}  // namespace Nav
}  // namespace Zone
}  // namespace Umbra
