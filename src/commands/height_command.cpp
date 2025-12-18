#include "height_command.h"
#include "../bitcoin_lib/bitcoin_core_block_reader.h"
#include "../bitcoin_lib/index_manager.h"
#include "../bitcoin_lib/logging.h"
#include <iostream>

HeightCommand::HeightCommand(std::string dataDir)
    : m_dataDir(std::move(dataDir)) {}

void HeightCommand::Execute(const std::vector<std::string> &args) {
  if (args.empty()) {
    LogError("Usage: height <number> [--transactions]\n");
    return;
  }

  uint32_t height = 0;
  try {
    height = std::stoul(args[0]);
  } catch (const std::exception &e) {
    LogError("Invalid height: %s\n", args[0]);
    return;
  }

  bool includeTransactions = false;

  for (size_t i = 1; i < args.size(); ++i) {
    if (args[i] == "--transactions") {
      includeTransactions = true;
    }
  }

  auto &indexDB = IndexManager::getInstance().getBlockIndexDB();
  std::string blockHash;
  if (!indexDB.getBlockAtHeight(height, blockHash)) {
    LogError("Failed to read block at height: %d\n", height);
    return;
  }

  BitcoinCoreBlockReader reader;
  if (!reader.initialize(m_dataDir)) {
    LogError("Failed to initialize block reader\n");
    return;
  }

  std::string jsonResult;
  if (reader.getBlock(blockHash, jsonResult, includeTransactions)) {
    std::cout << jsonResult << std::endl;
  } else {
    LogError("Failed to read block data for hash: %s\n", blockHash.c_str());
  }
}
