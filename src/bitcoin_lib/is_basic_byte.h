#include <cstddef>
#include <type_traits>

// Helper trait for BasicByte
template <typename T> struct IsBasicByte : std::false_type {};
template <> struct IsBasicByte<char> : std::true_type {};
template <> struct IsBasicByte<signed char> : std::true_type {};
template <> struct IsBasicByte<unsigned char> : std::true_type {};
template <> struct IsBasicByte<std::byte> : std::true_type {};
