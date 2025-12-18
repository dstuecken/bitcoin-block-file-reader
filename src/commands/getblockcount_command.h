#ifndef GETBLOCKCOUNT_COMMAND_H
#define GETBLOCKCOUNT_COMMAND_H

#include "command.h"
#include <string>

class GetBlockCountCommand : public Command {
public:
  explicit GetBlockCountCommand(std::string dataDir);
  void Execute(const std::vector<std::string> &args) override;

private:
  std::string m_dataDir;
};

#endif // GETBLOCKCOUNT_COMMAND_H
