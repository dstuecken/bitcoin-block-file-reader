#include "command_manager.h"

#include <unordered_map>

CommandType CommandManager::parseCommandType(const std::string &command) {
  static const std::unordered_map<std::string, CommandType> commandMap = {
      {"height", CommandType::Height},
      {"getblock", CommandType::GetBlock},
      {"getblockcount", CommandType::GetBlockCount},
      {"getindexinfo", CommandType::GetIndexInfo},
      {"getrawtransaction", CommandType::GetRawTransaction},
      {"listblocks", CommandType::ListBlocks},
      {"verifyindex", CommandType::VerifyIndex}};

  auto it = commandMap.find(command);
  if (it != commandMap.end()) {
    return it->second;
  }
  return CommandType::Unknown;
}
