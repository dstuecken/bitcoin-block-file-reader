#ifndef BLOCK_INDEX_DB_H
#define BLOCK_INDEX_DB_H

#include "bitcoin_chain.h"
#include <leveldb/db.h>
#include <memory>
#include <string>
#include <unordered_map>

class BlockIndexDB {
public:
  BlockIndexDB();
  ~BlockIndexDB();

  // Open Bitcoin Core's block index database (READ-ONLY)
  bool open(const std::string &dataDir, leveldb::Env *env = nullptr);

  // Check if database is open
  bool isOpen() const { return db != nullptr; }

  // Explicitly close the database (called automatically by destructor)
  void close();

  // Look up block height by hash
  bool getBlockHeight(const std::string &blockHashHex, int &height);

  // Get full block index entry
  bool getBlockIndex(const std::string &blockHashHex, CDiskBlockIndex &index);

  // Load all block indices (for debugging/analysis)
  bool loadAllBlockIndices(
      std::unordered_map<std::string, CDiskBlockIndex> &indices);

  // Get the highest block height in the index
  bool getHighestBlock(int &height);

  // Get the next block in the chain (if it exists)
  bool getNextBlock(const std::string &blockHashHex,
                    std::string &nextBlockHash);

  // Get the current chain tip
  bool getChainTip(int &height, std::string &blockHash);

  // Get block hash at specific height (by walking back from tip)
  bool getBlockAtHeight(int height, std::string &blockHash);

  // Calculate median time past for a given block (median of last 11 blocks)
  bool getMedianTimePast(const std::string &blockHashHex, uint32_t &medianTime);

  // Get the latest block (wrapper around getChainTip)
  bool getLatestBlock(std::string &blockHash, uint32_t &height);

  // DELETE: Prevent accidental write operations
  // These methods are explicitly deleted to prevent any write operations
  bool put(const std::string &key, const std::string &value) = delete;
  bool write(leveldb::WriteBatch &batch) = delete;

private:
  std::unique_ptr<leveldb::DB> db;

  // Convert hex string to uint256
  bool hexToUint256(const std::string &hex, uint256 &result);

  // Convert uint256 to hex string
  std::string uint256ToHex(const uint256 &hash);

  // Create database key for block index lookup
  std::string makeBlockIndexKey(const uint256 &blockHash);

  // Create standard read-only options
  leveldb::ReadOptions getReadOptions() const;
};

#endif // BLOCK_INDEX_DB_H