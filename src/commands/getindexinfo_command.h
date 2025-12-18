#ifndef GETINDEXINFO_COMMAND_H
#define GETINDEXINFO_COMMAND_H

#include "command.h"
#include <string>

class GetIndexInfoCommand : public Command {
public:
  explicit GetIndexInfoCommand(std::string dataDir);
  void Execute(const std::vector<std::string> &args) override;

private:
  std::string m_dataDir;
};

#endif // GETINDEXINFO_COMMAND_H
