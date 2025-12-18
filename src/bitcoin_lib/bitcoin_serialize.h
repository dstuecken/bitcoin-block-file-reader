#ifndef BITCOIN_SERIALIZE_H_COMPAT
#define BITCOIN_SERIALIZE_H_COMPAT

#include <cstdint>
#include <string>
#include <vector>

// Bitcoin Core varint modes
enum class BitcoinVarIntMode : uint8_t {
  DEFAULT = 0,
  NONNEGATIVE_SIGNED = 1,
};

// Simple stream wrapper for reading binary data
class DataStream {
public:
  std::vector<uint8_t> data;
  size_t pos = 0;
  static constexpr bool is_reading = true;

  explicit DataStream(const std::vector<uint8_t> &d) : data(d), pos(0) {}

  explicit DataStream(const uint8_t *ptr, size_t len)
      : data(ptr, ptr + len), pos(0) {}

  // Read operations
  template <typename T> DataStream &operator>>(T &val) {
    val.Unserialize(*this);
    return *this;
  }

  // VarInt reading (CVarInt)
  uint64_t ReadVarInt();
  int64_t ReadSignedVarInt();

  // CompactSize reading (for P2P/Tx)
  uint64_t ReadCompactSize();

  bool eof() const { return pos >= data.size(); }
  size_t remaining() const { return data.size() - pos; }
};

// Write stream for serializing
class WriteStream {
public:
  std::vector<uint8_t> data;
  static constexpr bool is_reading = false;

  template <typename T> WriteStream &operator<<(const T &val);

  void WriteVarInt(uint64_t val);
  void WriteSignedVarInt(int64_t val);

  void WriteCompactSize(uint64_t val);
};

// Varint helpers
inline uint64_t ReadVarInt(DataStream &stream) { return stream.ReadVarInt(); }

inline int64_t ReadSignedVarInt(DataStream &stream) {
  return stream.ReadSignedVarInt();
}

// Template specializations for basic types
template <> DataStream &DataStream::operator>>(uint8_t &val);

template <> DataStream &DataStream::operator>>(uint32_t &val);

template <> DataStream &DataStream::operator>>(int32_t &val);

template <> DataStream &DataStream::operator>>(int64_t &val);

template <> DataStream &DataStream::operator>>(uint64_t &val);

template <> WriteStream &WriteStream::operator<<(const uint64_t &val);

// Transaction type specializations
class COutPoint;
class CScript;
class CTxIn;
class CTxOut;
class CTransaction;

template <> WriteStream &WriteStream::operator<<(const COutPoint &val);
template <> WriteStream &WriteStream::operator<<(const CScript &val);
template <> WriteStream &WriteStream::operator<<(const CTxIn &val);
template <> WriteStream &WriteStream::operator<<(const CTxOut &val);
template <> WriteStream &WriteStream::operator<<(const CTransaction &val);

// Varint reading with mode
// Varint reading with mode
template <typename T>
void ReadVarIntMode(DataStream &s, T &val, BitcoinVarIntMode mode) {
  if (mode == BitcoinVarIntMode::NONNEGATIVE_SIGNED) {
    val = static_cast<T>(ReadSignedVarInt(s));
  } else {
    val = static_cast<T>(ReadVarInt(s));
  }
}

// Macro compatibility with Bitcoin Core
// Macro compatibility with Bitcoin Core
// #define READWRITE(obj) s >> obj
// #define VARINT(obj) obj
// #define VARINT_MODE(obj, mode) obj

#endif // BITCOIN_SERIALIZE_H_COMPAT