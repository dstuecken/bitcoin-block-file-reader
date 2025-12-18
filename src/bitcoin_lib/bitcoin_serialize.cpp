#include "bitcoin_serialize.h"
#include "bitcoin_transaction.h"
#include <cstring>
#include <ios>
#include <stdexcept>

// Implementation of stream methods

uint64_t DataStream::ReadVarInt() {
  uint64_t n = 0;
  while (true) {
    if (pos >= data.size())
      throw std::ios_base::failure("DataStream::ReadVarInt(): end of data");
    uint8_t chData = data[pos++];
    n = (n << 7) | (chData & 0x7F);
    if (chData & 0x80)
      n++;
    else
      return n;
  }
}

int64_t DataStream::ReadSignedVarInt() {
  uint64_t n = ReadVarInt();
  if (n & 1)
    return ~(n >> 1);
  else
    return n >> 1;
}

uint64_t DataStream::ReadCompactSize() {
  if (pos >= data.size())
    throw std::ios_base::failure("DataStream::ReadCompactSize(): end of data");
  uint8_t first = data[pos++];
  if (first < 0xFD) {
    return first;
  } else if (first == 0xFD) {
    if (pos + 2 > data.size())
      throw std::ios_base::failure(
          "DataStream::ReadCompactSize(): end of data");
    uint16_t val;
    memcpy(&val, &data[pos], 2);
    pos += 2;
    return val;
  } else if (first == 0xFE) {
    if (pos + 4 > data.size())
      throw std::ios_base::failure(
          "DataStream::ReadCompactSize(): end of data");
    uint32_t val;
    memcpy(&val, &data[pos], 4);
    pos += 4;
    return val;
  } else { // first == 0xFF
    if (pos + 8 > data.size())
      throw std::ios_base::failure(
          "DataStream::ReadCompactSize(): end of data");
    uint64_t val;
    memcpy(&val, &data[pos], 8);
    pos += 8;
    return val;
  }
}

template <typename T> WriteStream &WriteStream::operator<<(const T &val) {
  val.Serialize(*this);
  return *this;
}

void WriteStream::WriteVarInt(uint64_t n) {
  uint8_t tmp[(sizeof(n) * 8 + 6) / 7];
  int len = 0;
  while (true) {
    tmp[len] = (n & 0x7F) | (len ? 0x80 : 0x00);
    if (n <= 0x7F)
      break;
    n = (n >> 7) - 1;
    len++;
  }
  do {
    data.push_back(tmp[len]);
  } while (len--);
}

void WriteStream::WriteSignedVarInt(int64_t n) {
  WriteVarInt((n << 1) ^ (n >> 63));
}

void WriteStream::WriteCompactSize(uint64_t n) {
  if (n < 0xFD) {
    data.push_back((uint8_t)n);
  } else if (n <= 0xFFFF) {
    data.push_back(0xFD);
    uint16_t val = (uint16_t)n;
    uint8_t bytes[2];
    memcpy(bytes, &val, 2);
    data.insert(data.end(), bytes, bytes + 2);
  } else if (n <= 0xFFFFFFFF) {
    data.push_back(0xFE);
    uint32_t val = (uint32_t)n;
    uint8_t bytes[4];
    memcpy(bytes, &val, 4);
    data.insert(data.end(), bytes, bytes + 4);
  } else {
    data.push_back(0xFF);
    uint8_t bytes[8];
    memcpy(bytes, &n, 8);
    data.insert(data.end(), bytes, bytes + 8);
  }
}

// Template specializations
template <> DataStream &DataStream::operator>>(uint8_t &val) {
  if (pos < data.size())
    val = data[pos++];
  else
    throw std::ios_base::failure("DataStream::operator>>: end of data");
  return *this;
}

template <> DataStream &DataStream::operator>>(uint32_t &val) {
  if (pos + 4 <= data.size()) {
    memcpy(&val, &data[pos], 4);
    pos += 4;
  } else {
    throw std::ios_base::failure("DataStream::operator>>: end of data");
  }
  return *this;
}

template <> DataStream &DataStream::operator>>(int32_t &val) {
  if (pos + 4 <= data.size()) {
    memcpy(&val, &data[pos], 4);
    pos += 4;
  } else {
    throw std::ios_base::failure("DataStream::operator>>: end of data");
  }
  return *this;
}

template <> DataStream &DataStream::operator>>(int64_t &val) {
  if (pos + 8 <= data.size()) {
    memcpy(&val, &data[pos], 8);
    pos += 8;
  } else {
    throw std::ios_base::failure("DataStream::operator>>: end of data");
  }
  return *this;
}

template <> DataStream &DataStream::operator>>(uint64_t &val) {
  if (pos + 8 <= data.size()) {
    memcpy(&val, &data[pos], 8);
    pos += 8;
  } else {
    throw std::ios_base::failure("DataStream::operator>>: end of data");
  }
  return *this;
}

// Write stream specializations
template <> WriteStream &WriteStream::operator<<(const uint8_t &val) {
  data.push_back(val);
  return *this;
}

template <> WriteStream &WriteStream::operator<<(const uint32_t &val) {
  uint8_t bytes[4];
  memcpy(bytes, &val, 4);
  data.insert(data.end(), bytes, bytes + 4);
  return *this;
}

template <> WriteStream &WriteStream::operator<<(const int32_t &val) {
  uint8_t bytes[4];
  memcpy(bytes, &val, 4);
  data.insert(data.end(), bytes, bytes + 4);
  return *this;
}

template <> WriteStream &WriteStream::operator<<(const int64_t &val) {
  uint8_t bytes[8];
  memcpy(bytes, &val, 8);
  data.insert(data.end(), bytes, bytes + 8);
  return *this;
}

template <> WriteStream &WriteStream::operator<<(const uint64_t &val) {
  uint8_t bytes[8];
  memcpy(bytes, &val, 8);
  data.insert(data.end(), bytes, bytes + 8);
  return *this;
}

// Transaction type specializations
template <> WriteStream &WriteStream::operator<<(const COutPoint &val) {
  val.Serialize(*this);
  return *this;
}

template <> WriteStream &WriteStream::operator<<(const CScript &val) {
  val.Serialize(*this);
  return *this;
}

template <> WriteStream &WriteStream::operator<<(const CTxIn &val) {
  val.Serialize(*this);
  return *this;
}

template <> WriteStream &WriteStream::operator<<(const CTxOut &val) {
  val.Serialize(*this);
  return *this;
}

template <> WriteStream &WriteStream::operator<<(const CTransaction &val) {
  val.Serialize(*this);
  return *this;
}