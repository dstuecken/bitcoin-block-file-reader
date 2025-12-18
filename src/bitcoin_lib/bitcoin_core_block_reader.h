#ifndef BITCOIN_CORE_BLOCK_READER_H
#define BITCOIN_CORE_BLOCK_READER_H

#include "bitcoin_chain.h"
#include <memory>
#include <string>
#include <unordered_map>

/**
 * Bitcoin Core compatible block reader that implements the same logic as
 * Bitcoin Core's getblock RPC
 */
class BitcoinCoreBlockReader {
public:
  BitcoinCoreBlockReader();
  ~BitcoinCoreBlockReader();

  // Initialize with Bitcoin data directory
  bool initialize(const std::string &dataDir);

  // Get block data exactly like Bitcoin Core's getblock RPC
  // includeTransactions: if true, includes full transaction ID array; if false, only tx_count
  bool getBlock(const std::string &blockHash, std::string &jsonResult, 
                bool includeTransactions = false);

  // Get block with full transaction details
  // includeFullTransactions: if true, includes complete transaction data for each tx
  bool getBlockWithTransactions(const std::string &blockHash, std::string &jsonResult,
                                bool includeFullTransactions = false);

  // Build block index from raw block files (Bitcoin Core style)
  bool buildBlockIndex(const std::string &blocksDir);

private:
  class Impl;
  std::unique_ptr<Impl> pImpl;
};

#endif // BITCOIN_CORE_BLOCK_READER_H