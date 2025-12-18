#ifndef COMMAND_H
#define COMMAND_H

#include <string>
#include <vector>

enum class CommandType {
  Height,
  GetBlock,
  GetBlockCount,
  GetIndexInfo,
  GetRawTransaction,
  ListBlocks,
  VerifyIndex,
  Unknown
};

class Command {
public:
  virtual ~Command() = default;
  virtual void Execute(const std::vector<std::string> &args) = 0;
};

#endif
