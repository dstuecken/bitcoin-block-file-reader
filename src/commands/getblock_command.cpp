#include "getblock_command.h"
#include "../bitcoin_lib/bitcoin_core_block_reader.h"
#include "../bitcoin_lib/index_manager.h"
#include "../bitcoin_lib/logging.h"
#include <iostream>

GetBlockCommand::GetBlockCommand(std::string dataDir)
    : m_dataDir(std::move(dataDir)) {}

void GetBlockCommand::Execute(const std::vector<std::string> &args) {
  if (args.empty()) {
    LogError("Usage: getblock <hash> [--transactions]\n");
    return;
  }

  std::string blockHash = args[0];
  bool includeTransactions = false;

  // Parse optional --transactions flag
  for (size_t i = 1; i < args.size(); ++i) {
    if (args[i] == "--transactions") {
      includeTransactions = true;
    }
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
    LogError("Block not found: %s\n", blockHash.c_str());
  }
}
