#include "config.h"
#include "bitcoin_lib/logging.h"
#include <cstdlib>
#include <fstream>

Config::Config() : dataDir("."), loaded(false) {}

bool Config::loadFromFile(const std::string &configPath) {
  std::ifstream file(configPath);
  if (!file.is_open()) {
    return false;
  }

  std::string line;
  bool foundDataDir = false;

  while (std::getline(file, line)) {
    if (parseLine(line)) {
      foundDataDir = true;
    }
  }

  if (foundDataDir) {
    loaded = true;
    LogPrintf("Configuration loaded from: %s\n", configPath);
    LogPrintf("Data directory set to: %s\n", dataDir);
  }

  return foundDataDir;
}

std::string Config::trim(const std::string &str) const {
  size_t start = str.find_first_not_of(R"( 	)");
  if (start == std::string::npos)
    return R"()";

  size_t end = str.find_last_not_of(R"( 	)");
  return str.substr(start, end - start + 1);
}

bool Config::parseLine(const std::string &line) {
  std::string trimmedLine = trim(line);

  if (trimmedLine.empty() || trimmedLine[0] == '#') {
    return false;
  }

  if (trimmedLine.find(R"(datadir=)") == 0) {
    std::string value = trimmedLine.substr(8);
    value = trim(value);

    if (!value.empty()) {
      dataDir = expandPath(value);
      return true;
    }
  }

  return false;
}

std::string Config::expandPath(const std::string &path) const {
  if (path.empty() || path[0] != '~') {
    return path;
  }

  const char *home = std::getenv("HOME");
  if (!home) {
    return path;
  }

  if (path.length() == 1 || path[1] == '/') {
    return std::string(home) + path.substr(1);
  }

  return path;
}