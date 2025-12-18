// Copyright (c) 2018-present The Bitcoin Core developers
// Distributed under the MIT software license, see the accompanying
// file COPYING or http://www.opensource.org/licenses/mit-license.php.

#ifndef BITCOIN_SPAN_H
#define BITCOIN_SPAN_H

#include <array>
#include <cassert>
#include <cstddef>
#include <type_traits>
#include <vector>

/** A Span is an object that can refer to a contiguous sequence of objects.
 *
 * This is a minimal C++17 implementation of std::span (C++20).
 */
template <typename T> class Span {
  T *m_data;
  std::size_t m_size;

public:
  constexpr Span() noexcept : m_data(nullptr), m_size(0) {}
  constexpr Span(T *data, std::size_t size) noexcept
      : m_data(data), m_size(size) {}
  constexpr Span(T *begin, T *end) noexcept
      : m_data(begin), m_size(end - begin) {}

  // Implicit conversion from vector
  template <typename V>
  constexpr Span(std::vector<V> &v) noexcept
      : m_data(v.data()), m_size(v.size()) {}

  template <typename V>
  constexpr Span(const std::vector<V> &v) noexcept
      : m_data(v.data()), m_size(v.size()) {}

  // Implicit conversion from array
  template <typename V, std::size_t N>
  constexpr Span(std::array<V, N> &v) noexcept : m_data(v.data()), m_size(N) {}

  template <typename V, std::size_t N>
  constexpr Span(const std::array<V, N> &v) noexcept
      : m_data(v.data()), m_size(N) {}

  // Implicit conversion from C array
  template <typename V, std::size_t N>
  constexpr Span(V (&v)[N]) noexcept : m_data(v), m_size(N) {}

  constexpr T *data() const noexcept { return m_data; }
  constexpr T *begin() const noexcept { return m_data; }
  constexpr T *end() const noexcept { return m_data + m_size; }
  constexpr std::size_t size() const noexcept { return m_size; }
  constexpr bool empty() const noexcept { return m_size == 0; }

  constexpr T &operator[](std::size_t index) const noexcept {
    assert(index < m_size);
    return m_data[index];
  }

  constexpr T &front() const noexcept {
    assert(m_size > 0);
    return m_data[0];
  }

  constexpr T &back() const noexcept {
    assert(m_size > 0);
    return m_data[m_size - 1];
  }

  constexpr Span<T> first(std::size_t count) const noexcept {
    assert(count <= m_size);
    return {m_data, count};
  }

  constexpr Span<T> last(std::size_t count) const noexcept {
    assert(count <= m_size);
    return {m_data + m_size - count, count};
  }

  constexpr Span<T> subspan(std::size_t offset,
                            std::size_t count = -1) const noexcept {
    assert(offset <= m_size);
    if (count == std::size_t(-1))
      return {m_data + offset, m_size - offset};
    assert(offset + count <= m_size);
    return {m_data + offset, count};
  }
};

/** Pop the last element off a span, and return a reference to that element. */
template <typename T> T &SpanPopBack(Span<T> &span) {
  size_t size = span.size();
  T &back = span.back();
  span = span.first(size - 1);
  return back;
}

// Helper functions to safely cast basic byte pointers to unsigned char
// pointers.
inline unsigned char *UCharCast(char *c) {
  return reinterpret_cast<unsigned char *>(c);
}
inline unsigned char *UCharCast(unsigned char *c) { return c; }
inline unsigned char *UCharCast(signed char *c) {
  return reinterpret_cast<unsigned char *>(c);
}
inline const unsigned char *UCharCast(const char *c) {
  return reinterpret_cast<const unsigned char *>(c);
}
inline const unsigned char *UCharCast(const unsigned char *c) { return c; }
inline const unsigned char *UCharCast(const signed char *c) {
  return reinterpret_cast<const unsigned char *>(c);
}

/** Like the std::span constructor, but for (const) unsigned char member types
 * only. Only works for (un)signed char containers. */
template <typename V>
constexpr auto MakeUCharSpan(V &&v)
    -> Span<std::remove_pointer_t<decltype(UCharCast(v.data()))>> {
  return {UCharCast(v.data()), v.size()};
}

template <typename V>
constexpr auto MakeByteSpan(V &&v) -> Span<const unsigned char> {
  return MakeUCharSpan(v);
}

template <typename V>
constexpr auto MakeWritableByteSpan(V &&v) -> Span<unsigned char> {
  return {UCharCast(v.data()), v.size()};
}

#endif // BITCOIN_SPAN_H
