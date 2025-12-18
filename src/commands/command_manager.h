#ifndef COMMAND_MANAGER_H
#define COMMAND_MANAGER_H

#include "command.h"
#include <string>

class CommandManager {
public:
  static CommandType parseCommandType(const std::string &command);
};

#endif
