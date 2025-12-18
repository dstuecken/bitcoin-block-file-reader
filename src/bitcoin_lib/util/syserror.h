#ifndef BITCOIN_UTIL_SYSERROR_H
#define BITCOIN_UTIL_SYSERROR_H

#include <cstring>
#include <string>

inline std::string SysErrorString(int err) { return std::strerror(err); }

#ifdef WIN32
inline std::string Win32ErrorString(int err) {
  return "Win32 Error " + std::to_string(err);
}
#endif

#endif // BITCOIN_UTIL_SYSERROR_H
