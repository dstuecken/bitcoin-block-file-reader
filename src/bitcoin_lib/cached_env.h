#ifndef BITCOIN_INDEX_PARSER_CACHED_ENV_H
#define BITCOIN_INDEX_PARSER_CACHED_ENV_H

#include <leveldb/env.h>
#include <map>
#include <mutex>
#include <set>
#include <string>
#include <vector>

class CachedEnv : public leveldb::EnvWrapper {
public:
  CachedEnv(leveldb::Env *base_env, const std::string &cache_file_path);
  ~CachedEnv();

  // Override GetChildren to use cache
  leveldb::Status GetChildren(const std::string &dir,
                              std::vector<std::string> *result) override;

  // Save cache to disk
  void SaveCache();

  // Load cache from disk
  void LoadCache();

private:
  std::string cache_file_path_;

  // Map directory path -> list of files
  std::map<std::string, std::vector<std::string>> cache_;

  // Set of directories that we have already listed in this session or loaded
  // from valid cache
  std::set<std::string> cached_dirs_;

  std::mutex mutex_;
  bool dirty_ = false;
};

#endif // BITCOIN_INDEX_PARSER_CACHED_ENV_H
