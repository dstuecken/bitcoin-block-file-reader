#ifndef BITCOIN_UTIL_STRING_H
#define BITCOIN_UTIL_STRING_H

#include <sstream>
#include <string>
#include <vector>

namespace util {
template <unsigned num_params> struct ConstevalFormatString {
  const char *fmt;
  constexpr ConstevalFormatString(const char *str) : fmt(str) {}
};

template <typename T>
std::string Join(const std::vector<T> &list, const std::string &separator,
                 std::function<std::string(const T &)> formatter) {
  std::stringstream ss;
  for (size_t i = 0; i < list.size(); ++i) {
    if (i > 0)
      ss << separator;
    ss << formatter(list[i]);
  }
  return ss.str();
}
} // namespace util

#endif // BITCOIN_UTIL_STRING_H
