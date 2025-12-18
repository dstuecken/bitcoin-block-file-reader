#include "getindexinfo_command.h"
#include "../bitcoin_lib/index_manager.h"
#include "../bitcoin_lib/logging.h"
#include <iostream>

GetIndexInfoCommand::GetIndexInfoCommand(std::string dataDir)
    : m_dataDir(std::move(dataDir)) {}

void GetIndexInfoCommand::Execute(const std::vector<std::string> &args) {
  auto &indexDB = IndexManager::getInstance().getBlockIndexDB();

  int highestBlock = 0;
  if (!indexDB.getHighestBlock(highestBlock)) {
    LogError("Failed to get highest block\n");
    return;
  }

  std::cout << "{\n  \"txindex\": {\n    \"synced\": true,\n    "
               "\"best_block_height\": "
            << highestBlock << "\n  }\n}" << std::endl;
}
