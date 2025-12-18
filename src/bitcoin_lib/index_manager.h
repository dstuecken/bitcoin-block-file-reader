#ifndef INDEX_MANAGER_H
#define INDEX_MANAGER_H

#include "block_index_db.h"
#include "cached_env.h"
#include "tx_index_db.h"
#include <memory>
#include <string>

class IndexManager {
public:
  static IndexManager &getInstance();
  bool initialize(const std::string &dataDir);

  BlockIndexDB &getBlockIndexDB();
  TxIndexDB &getTxIndexDB();

  void shutdown();
  bool isInitialized() const { return initialized_; }

  IndexManager(const IndexManager &) = delete;
  IndexManager &operator=(const IndexManager &) = delete;
  IndexManager(IndexManager &&) = delete;
  IndexManager &operator=(IndexManager &&) = delete;

private:
  IndexManager() = default;
  ~IndexManager();

  BlockIndexDB blockIndexDB_;
  TxIndexDB txIndexDB_;
  std::unique_ptr<CachedEnv> cachedEnv_;
  bool initialized_ = false;
  std::string dataDir_;
};

#endif // INDEX_MANAGER_H
