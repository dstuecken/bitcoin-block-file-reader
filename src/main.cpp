#include "bitcoin_lib/index_manager.h"
#include "bitcoin_lib/logging.h"
#include "commands/command_manager.h"
#include "commands/getblock_command.h"
#include "commands/getblockcount_command.h"
#include "commands/getindexinfo_command.h"
#include "commands/getrawtransaction_command.h"
#include "commands/height_command.h"
#include "commands/listblocks_command.h"
#include "commands/verifyindex_command.h"
#include "config.h"
#include <cstring>
#include <memory>
#include <string>
#include <vector>

namespace BCLog {
bool g_verbose_mode = false;
}

void printUsage(const char *programName) {
  std::cout << R"(Bitcoin Block Parser
)"
            << "Usage: " << programName << R"( <command> [options]

Commands:
  getblock <hash> [--transactions]
                       Get block by hash
  getblockcount        Get the height of the fully-validated chain
  getindexinfo         Get transaction index info
  getrawtransaction <txid> [verbose] [blockhash]
                       Get raw transaction
  height <number> [--transactions]
                       Get block at specific height
  listblocks [start end] [--count N] [--full-transactions]
                       List blocks (default: last 50)

Options:
  --data-dir <path>  Bitcoin data directory (overrides config file)
  --verbose          Enable verbose logging output
  --help             Show this help message

Configuration:
  The program will look for bitcoin-parser.conf in the current directory.
  See bitcoin-parser.conf.example for configuration format.
  Command line options override configuration file settings.

Important:
  Bitcoin Core must be stopped (bitcoin-cli stop) before using this tool.
  The LevelDB database requires exclusive access.

Output format: JSON
)";
}

int main(int argc, char *argv[]) {
  if (argc < 2) {
    printUsage(argv[0]);
    return 1;
  }

  std::string commandStr = argv[1];

  if (strcmp(argv[1], "--help") == 0 || strcmp(argv[1], "-h") == 0) {
    printUsage(argv[0]);
    return 0;
  }

  Config config;
  bool configLoaded = config.loadFromFile(R"(bitcoin-parser.conf)");
  std::string dataDir = configLoaded ? config.getDataDir() : R"(.)";

  bool helpRequested = false;
  for (int i = 2; i < argc; ++i) {
    if (strcmp(argv[i], "--help") == 0 || strcmp(argv[i], "-h") == 0) {
      helpRequested = true;
    } else if (strcmp(argv[i], "--verbose") == 0 ||
               strcmp(argv[i], "-v") == 0) {
      BCLog::g_verbose_mode = true;
    } else if (strcmp(argv[i], "--data-dir") == 0 && i + 1 < argc) {
      dataDir = argv[++i];
      LogPrintf("Using command line data directory: %s\n", dataDir);
    }
  }

  while (!dataDir.empty() && dataDir.back() == '/') {
    dataDir.pop_back();
  }

  if (helpRequested) {
    printUsage(argv[0]);
    return 0;
  }

  std::unique_ptr<Command> cmd;
  std::vector<std::string> args;

  switch (CommandManager::parseCommandType(commandStr)) {
  case CommandType::Height:
    cmd = std::make_unique<HeightCommand>(dataDir);
    break;
  case CommandType::GetBlock:
    cmd = std::make_unique<GetBlockCommand>(dataDir);
    break;
  case CommandType::GetBlockCount:
    cmd = std::make_unique<GetBlockCountCommand>(dataDir);
    break;
  case CommandType::GetIndexInfo:
    cmd = std::make_unique<GetIndexInfoCommand>(dataDir);
    break;
  case CommandType::GetRawTransaction:
    cmd = std::make_unique<GetRawTransactionCommand>(dataDir);
    break;
  case CommandType::ListBlocks:
    cmd = std::make_unique<ListBlocksCommand>(dataDir);
    break;
  case CommandType::VerifyIndex:
    cmd = std::make_unique<VerifyIndexCommand>(dataDir);
    break;
  default:
    printUsage(argv[0]);
    return 1;
  }

  // Build args list, skipping flags that were already processed
  for (int i = 2; i < argc; ++i) {
    if (strcmp(argv[i], "--verbose") == 0 || strcmp(argv[i], "-v") == 0) {
      continue; // Already processed
    } else if (strcmp(argv[i], "--data-dir") == 0 && i + 1 < argc) {
      i++; // Skip the next argument (data dir value) as it was already processed
      continue;
    } else if (strcmp(argv[i], "--help") == 0 || strcmp(argv[i], "-h") == 0) {
      continue; // Already processed
    } else {
      args.push_back(argv[i]);
    }
  }

  if (!IndexManager::getInstance().initialize(dataDir)) {
    return 1;
  }

  cmd->Execute(args);

  IndexManager::getInstance().shutdown();

  return 0;
}
