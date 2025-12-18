#ifndef LISTBLOCKS_COMMAND_H
#define LISTBLOCKS_COMMAND_H

#include "command.h"
#include <string>

class ListBlocksCommand : public Command {
public:
  explicit ListBlocksCommand(std::string dataDir);
  void Execute(const std::vector<std::string> &args) override;

private:
  std::string m_dataDir;
};

#endif // LISTBLOCKS_COMMAND_H
