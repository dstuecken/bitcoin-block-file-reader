#include "getblockcount_command.h"
#include "../bitcoin_lib/index_manager.h"
#include "../bitcoin_lib/logging.h"
#include <iostream>

GetBlockCountCommand::GetBlockCountCommand(std::string dataDir)
    : m_dataDir(std::move(dataDir)) {}

void GetBlockCountCommand::Execute(const std::vector<std::string> &args) {
  (void)args;
  auto &indexDB = IndexManager::getInstance().getBlockIndexDB();

  int highestBlock = 0;
  if (!indexDB.getHighestBlock(highestBlock)) {
    LogError("Failed to get highest block\n");
    return;
  }

  std::cout << highestBlock << std::endl;
}
