#ifndef HEIGHT_COMMAND_H
#define HEIGHT_COMMAND_H

#include "command.h"
#include <string>

class HeightCommand : public Command {
public:
  explicit HeightCommand(std::string dataDir);
  void Execute(const std::vector<std::string> &args) override;

private:
  std::string m_dataDir;
};

#endif // HEIGHT_COMMAND_H
