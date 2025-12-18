#ifndef GETBLOCK_COMMAND_H
#define GETBLOCK_COMMAND_H

#include "command.h"
#include <string>

class GetBlockCommand : public Command {
public:
  explicit GetBlockCommand(std::string dataDir);
  void Execute(const std::vector<std::string> &args) override;

private:
  std::string m_dataDir;
};

#endif // GETBLOCK_COMMAND_H
