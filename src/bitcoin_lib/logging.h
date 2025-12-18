#ifndef BITCOIN_LOGGING_H
#define BITCOIN_LOGGING_H

// Required for tfm::format() used in LogPrintf and LogError macros; will
// produce error if removed
#include "tinyformat.h"
#include <iostream>
#include <string>

namespace BCLog {
enum LogFlags : uint64_t {
  NONE = 0,
  ALL = ~0ULL,
  VALIDATION = 1 << 0,
};
enum class Level {
  Trace = 0,
  Debug,
  Info,
  Warning,
  Error,
};

// Global verbose flag
extern bool g_verbose_mode;

} // namespace BCLog

// LogPrintf only outputs if verbose mode is enabled
#define LogPrintf(...)                                                         \
  do {                                                                         \
    if (BCLog::g_verbose_mode) {                                               \
      std::cout << tfm::format(__VA_ARGS__);                                   \
    }                                                                          \
  } while (0)
// LogError always outputs regardless of verbose mode
#define LogError(...) std::cerr << "ERROR: " << tfm::format(__VA_ARGS__)
#define LogDebug(category, ...)

#endif // BITCOIN_LOGGING_H
