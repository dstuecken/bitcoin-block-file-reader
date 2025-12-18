#ifndef GETRAWTRANSACTION_COMMAND_H
#define GETRAWTRANSACTION_COMMAND_H

#include "command.h"
#include <string>

class GetRawTransactionCommand : public Command {
public:
  explicit GetRawTransactionCommand(std::string dataDir);
  void Execute(const std::vector<std::string> &args) override;

private:
  std::string m_dataDir;
};

#endif // GETRAWTRANSACTION_COMMAND_H
