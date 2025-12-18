#include "index_manager.h"
#include "logging.h"
#include <chrono>
#include <stdexcept>

IndexManager &IndexManager::getInstance() {
  static IndexManager instance;
  return instance;
}

bool IndexManager::initialize(const std::string &dataDir) {
  if (initialized_) {
    LogError("IndexManager already initialized\n");
    return false;
  }

  dataDir_ = dataDir;

  // Initialize persistent metadata cache
  // We use a local file "bitcoin-parser-cache.json" in the current directory
  std::string cachePath = "bitcoin-parser-cache.json";
  cachedEnv_ = std::make_unique<CachedEnv>(leveldb::Env::Default(), cachePath);

  initialized_ = true;
  LogPrintf("IndexManager initialized (lazy loading enabled, persistent cache "
            "active)\n");
  return true;
}

BlockIndexDB &IndexManager::getBlockIndexDB() {
  if (!initialized_) {
    throw std::runtime_error("IndexManager not initialized");
  }

  if (!blockIndexDB_.isOpen()) {
    auto start = std::chrono::high_resolution_clock::now();
    LogPrintf("Lazy loading BlockIndexDB...\n");
    if (!blockIndexDB_.open(dataDir_, cachedEnv_.get())) {
      throw std::runtime_error("Failed to open block index database. "
                               "Note: Bitcoin Core must be stopped "
                               "(bitcoin-cli stop) before using this tool.");
    }
    auto end = std::chrono::high_resolution_clock::now();
    LogPrintf("BlockIndexDB open took %ld ms\n",
              std::chrono::duration_cast<std::chrono::milliseconds>(end - start)
                  .count());
  }

  return blockIndexDB_;
}

TxIndexDB &IndexManager::getTxIndexDB() {
  if (!initialized_) {
    throw std::runtime_error("IndexManager not initialized");
  }

  if (!txIndexDB_.isOpen()) {
    auto start = std::chrono::high_resolution_clock::now();
    LogPrintf("Lazy loading TxIndexDB...\n");
    if (!txIndexDB_.open(dataDir_, cachedEnv_.get())) {
      throw std::runtime_error("Failed to open transaction index database");
    }
    auto end = std::chrono::high_resolution_clock::now();
    LogPrintf("TxIndexDB open took %ld ms\n",
              std::chrono::duration_cast<std::chrono::milliseconds>(end - start)
                  .count());
  }

  return txIndexDB_;
}

void IndexManager::shutdown() {
  if (initialized_) {
    blockIndexDB_.close();
    txIndexDB_.close();

    initialized_ = false;
    LogPrintf("IndexManager shutdown complete\n");
  }
}

IndexManager::~IndexManager() { shutdown(); }
