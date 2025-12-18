#include "listblocks_command.h"
#include "../bitcoin_lib/bitcoin_core_block_reader.h"
#include "../bitcoin_lib/index_manager.h"
#include "../bitcoin_lib/logging.h"
#include <iostream>
#include <nlohmann/json.hpp>

using json = nlohmann::json;

ListBlocksCommand::ListBlocksCommand(std::string dataDir)
    : m_dataDir(std::move(dataDir)) {}

void ListBlocksCommand::Execute(const std::vector<std::string> &args) {
  auto &indexDB = IndexManager::getInstance().getBlockIndexDB();

  uint32_t startHeight = 0;
  uint32_t endHeight = 0;
  uint32_t count = 50;
  bool fullTransactions = false;

  // Parse arguments
  std::vector<std::string> positionalArgs;
  for (size_t i = 0; i < args.size(); ++i) {
    if (args[i] == "--full-transactions") {
      fullTransactions = true;
    } else if (args[i] == "--count" && i + 1 < args.size()) {
      try {
        count = std::stoul(args[i + 1]);
        ++i; // Skip the next argument
      } catch (const std::exception &e) {
        LogError("Invalid count argument\n");
        return;
      }
    } else {
      positionalArgs.push_back(args[i]);
    }
  }

  // Handle positional arguments
  if (positionalArgs.size() == 0) {
    // Use default count
  } else if (positionalArgs.size() == 1) {
    LogError("Usage: listblocks [start_height end_height] [--count N] [--full-transactions]\n");
    return;
  } else if (positionalArgs.size() == 2) {
    try {
      startHeight = std::stoul(positionalArgs[0]);
      endHeight = std::stoul(positionalArgs[1]);
      if (startHeight > endHeight) {
        LogError("Start height must be less than or equal to end height\n");
        return;
      }
    } catch (const std::exception &e) {
      LogError("Invalid height arguments\n");
      return;
    }
  } else {
    LogError("Usage: listblocks [start_height end_height] [--count N] [--full-transactions]\n");
    return;
  }

  uint32_t latestHeight = 0;
  std::string latestHash;
  if (!indexDB.getLatestBlock(latestHash, latestHeight)) {
    LogError("Failed to get latest block height\n");
    return;
  }

  if (positionalArgs.empty()) {
    if (latestHeight < count - 1) {
      startHeight = 0;
    } else {
      startHeight = latestHeight - count + 1;
    }
    endHeight = latestHeight;
  }

  std::vector<std::pair<uint32_t, std::string>> blocks;
  for (uint32_t height = startHeight; height <= endHeight; ++height) {
    std::string blockHash;
    if (!indexDB.getBlockAtHeight(height, blockHash)) {
      LogError("Failed to get block at height %d\n", height);
      continue;
    }
    blocks.push_back({height, blockHash});
  }

  BitcoinCoreBlockReader reader;
  if (!reader.initialize(m_dataDir)) {
    LogError("Failed to initialize block reader\n");
    return;
  }

  json blocksArray = json::array();

  for (const auto &[height, blockHash] : blocks) {
    std::string jsonResult;
    bool success = false;
    
    if (fullTransactions) {
      success = reader.getBlockWithTransactions(blockHash, jsonResult, true);
    } else {
      success = reader.getBlock(blockHash, jsonResult, false);
    }
    
    if (success) {
      json blockJson = json::parse(jsonResult);
      blocksArray.push_back(blockJson);
    }
  }

  std::cout << blocksArray.dump(2) << std::endl;
}
