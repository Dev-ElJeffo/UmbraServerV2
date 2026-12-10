#include "ConfigManager.hpp"
#include "Logger.hpp"
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <utility>

namespace Umbra {
namespace Core {

namespace {
/** Lê variável de ambiente (vazia se não existe). */
std::string readEnv(const char* name) {
#ifdef _WIN32
  char* buf = nullptr;
  size_t len = 0;
  if (_dupenv_s(&buf, &len, name) != 0 || buf == nullptr) {
    return std::string();
  }
  std::string value(buf);
  free(buf);
  return value;
#else
  const char* v = std::getenv(name);
  return v ? std::string(v) : std::string();
#endif
}

/**
 * Segredos e conexão podem vir do ambiente (produção: systemd EnvironmentFile), com os
 * mesmos nomes que o PHP usa (config/secrets.php). O ambiente vence o arquivo.
 */
void applyEnvOverrides(nlohmann::json& config) {
  struct Override {
    const char* env;
    const char* section;
    const char* key;
    bool isInt;
  };
  static const Override kOverrides[] = {
    {"UMBRA_DB_HOST", "database", "host", false},
    {"UMBRA_DB_PORT", "database", "port", true},
    {"UMBRA_DB_NAME", "database", "name", false},
    {"UMBRA_DB_USER", "database", "user", false},
    {"UMBRA_DB_PASS", "database", "password", false},
    // Mesma prioridade do PHP: JWT_SECRET vence UMBRA_JWT_SECRET (aplicado por último).
    {"UMBRA_JWT_SECRET", "auth", "jwt_secret", false},
    {"JWT_SECRET", "auth", "jwt_secret", false},
    {"UMBRA_ADMIN_SECRET", "admin", "shared_secret", false},
  };
  for (const auto& o : kOverrides) {
    const std::string value = readEnv(o.env);
    if (value.empty()) continue;
    if (o.isInt) {
      try {
        config[o.section][o.key] = std::stoi(value);
      } catch (...) {
        Logger::getInstance().warn(std::string("Variável de ambiente inválida (não numérica): ") + o.env);
        continue;
      }
    } else {
      config[o.section][o.key] = value;
    }
    // Só o nome: nunca logar o valor.
    Logger::getInstance().info(std::string("Config: ") + o.section + "." + o.key + " definido por " + o.env);
  }
  const std::string env = readEnv("UMBRA_ENVIRONMENT");
  if (!env.empty()) {
    config["environment"] = env;
  }
}
}  // namespace

ConfigManager& ConfigManager::getInstance() {
  static ConfigManager instance;
  return instance;
}

bool ConfigManager::loadConfig(const std::string& filepath) {
  std::lock_guard<std::mutex> lock(mutex_);
  
  try {
    std::ifstream file(filepath);
    if (!file.is_open()) {
      Logger::getInstance().error("Failed to open config file: " + filepath);
      return false;
    }
    
    file >> config_;
    applyEnvOverrides(config_);
    filepath_ = filepath;
    
    Logger::getInstance().info("Config loaded successfully: " + filepath);
    return true;
  } catch (const nlohmann::json::exception& e) {
    Logger::getInstance().error("JSON parse error: " + std::string(e.what()));
    return false;
  }
}

bool ConfigManager::hasKey(const std::string& key) const {
  std::lock_guard<std::mutex> lock(mutex_);
  
  try {
    auto value = navigateToKey(key);
    return !value.is_null();
  } catch (const std::exception&) {
    return false;
  }
}

bool ConfigManager::reload() {
  if (filepath_.empty()) {
    Logger::getInstance().warn("Cannot reload: no config file loaded");
    return false;
  }
  
  return loadConfig(filepath_);
}

const nlohmann::json& ConfigManager::getJson() const {
  std::lock_guard<std::mutex> lock(mutex_);
  return config_;
}

bool ConfigManager::validate(const nlohmann::json& schema) const {
  std::lock_guard<std::mutex> lock(mutex_);
  
  // TODO: Implement JSON schema validation
  // For now, just check if config is not empty
  return !config_.empty();
}

nlohmann::json ConfigManager::navigateToKey(const std::string& key) const {
  nlohmann::json current = config_;
  std::istringstream ss(key);
  std::string token;
  
  while (std::getline(ss, token, '.')) {
    if (!current.contains(token)) {
      return nlohmann::json();
    }
    current = current[token];
  }
  
  return current;
}

}  // namespace Core
}  // namespace Umbra

