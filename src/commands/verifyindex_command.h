#ifndef VERIFYINDEX_COMMAND_H
#define VERIFYINDEX_COMMAND_H

#include "command.h"
#include <string>
#include <vector>

class VerifyIndexCommand : public Command {
public:
  explicit VerifyIndexCommand(std::string dataDir);
  void Execute(const std::vector<std::string> &args) override;

private:
  std::string m_dataDir;
};

#endif // VERIFYINDEX_COMMAND_H
