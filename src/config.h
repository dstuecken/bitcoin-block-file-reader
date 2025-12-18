#ifndef CONFIG_H
#define CONFIG_H

#include <string>

class Config {
public:
  Config();

  bool loadFromFile(const std::string &configPath);

  std::string getDataDir() const { return dataDir; }

  void setDataDir(const std::string &dir) { dataDir = dir; }

  bool isLoaded() const { return loaded; }

private:
  std::string dataDir;
  bool loaded = false;

  std::string trim(const std::string &str) const;
  std::string expandPath(const std::string &path) const;
  bool parseLine(const std::string &line);
};

#endif // CONFIG_H