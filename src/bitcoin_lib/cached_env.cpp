#include "cached_env.h"
#include "logging.h"
#include <fstream>
#include <iostream>
#include <nlohmann/json.hpp>

using json = nlohmann::json;

CachedEnv::CachedEnv(leveldb::Env *base_env, const std::string &cache_file_path)
    : leveldb::EnvWrapper(base_env), cache_file_path_(cache_file_path) {
  LoadCache();
}

CachedEnv::~CachedEnv() { SaveCache(); }

leveldb::Status CachedEnv::GetChildren(const std::string &dir,
                                       std::vector<std::string> *result) {
  std::lock_guard<std::mutex> lock(mutex_);

  // Check if we have a cached result for this directory
  if (cached_dirs_.count(dir)) {
    *result = cache_[dir];
    // LogPrintf("Cache HIT for %s\n", dir.c_str());
    return leveldb::Status::OK();
  }

  // Cache miss, call base env
  // LogPrintf("Cache MISS for %s\n", dir.c_str());
  leveldb::Status status = target()->GetChildren(dir, result);

  if (status.ok()) {
    cache_[dir] = *result;
    cached_dirs_.insert(dir);
    dirty_ = true;
  }

  return status;
}

void CachedEnv::SaveCache() {
  std::lock_guard<std::mutex> lock(mutex_);
  if (!dirty_)
    return;

  try {
    json j;
    j["cache"] = cache_;

    std::ofstream file(cache_file_path_);
    if (file.is_open()) {
      file << j.dump(2);
      LogPrintf("Saved directory cache to %s\n", cache_file_path_.c_str());
      dirty_ = false;
    } else {
      LogError("Failed to save cache to %s\n", cache_file_path_.c_str());
    }
  } catch (const std::exception &e) {
    LogError("Error saving cache: %s\n", e.what());
  }
}

void CachedEnv::LoadCache() {
  std::lock_guard<std::mutex> lock(mutex_);

  try {
    std::ifstream file(cache_file_path_);
    if (file.is_open()) {
      json j;
      file >> j;

      if (j.contains("cache")) {
        cache_ =
            j["cache"].get<std::map<std::string, std::vector<std::string>>>();

        // Mark all loaded directories as cached
        for (const auto &pair : cache_) {
          cached_dirs_.insert(pair.first);
        }

        LogPrintf("Loaded directory cache from %s (%zu directories)\n",
                  cache_file_path_.c_str(), cache_.size());
      }
    }
  } catch (const std::exception &e) {
    LogPrintf("Could not load cache (starting fresh): %s\n", e.what());
  }
}
