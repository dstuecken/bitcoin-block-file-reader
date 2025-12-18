#ifndef BITCOIN_CHAIN_H_COMPAT
#define BITCOIN_CHAIN_H_COMPAT

#include <cstdint>
#include <string>

// Simplified Bitcoin Core compatibility structures
typedef std::basic_string<unsigned char> ustring;

// From Bitcoin Core arith_uint256.h
class arith_uint256 {
public:
  arith_uint256() = default;
  // Simplified implementation

  // Convert to hex string (for chainwork display)
  std::string GetHex() const;
};

// From Bitcoin Core uint256.h
class uint256 {
public:
  static constexpr size_t size() { return 32; }
  uint8_t data[32];

  uint256() { memset(data, 0, 32); }

  std::string ToString() const;
  void SetNull() { memset(data, 0, 32); }
  bool IsNull() const;

  bool operator==(const uint256 &other) const {
    return memcmp(data, other.data, 32) == 0;
  }

  bool operator!=(const uint256 &other) const { return !(*this == other); }

  template <typename Stream> void Serialize(Stream &s) const {
    for (uint8_t b : data)
      s << b;
  }

  template <typename Stream> void Unserialize(Stream &s) {
    for (int i = 0; i < 32; i++)
      s >> data[i];
  }
};

// Block status flags from Bitcoin Core
enum BlockStatus : uint32_t {
  BLOCK_VALID_UNKNOWN = 0,
  BLOCK_VALID_RESERVED = 1,
  BLOCK_VALID_TREE = 2,
  BLOCK_VALID_TRANSACTIONS = 3,
  BLOCK_VALID_CHAIN = 4,
  BLOCK_VALID_SCRIPTS = 5,
  BLOCK_HAVE_DATA = 8,
  BLOCK_HAVE_UNDO = 16,
  BLOCK_FAILED_VALID = 32,
  BLOCK_FAILED_CHILD = 64,
  BLOCK_OPT_WITNESS = 128,
  BLOCK_STATUS_RESERVED = 256,
};

// From Bitcoin Core chain.h - Block index entry
class CBlockIndex {
public:
  const uint256 *phashBlock{nullptr};
  CBlockIndex *pprev{nullptr};
  CBlockIndex *pskip{nullptr};

  int nHeight{0};
  int nFile{0};
  unsigned int nDataPos{0};
  unsigned int nUndoPos{0};

  arith_uint256 nChainWork{};
  unsigned int nTx{0};
  uint64_t m_chain_tx_count{0};
  uint32_t nStatus{0};

  // Block header fields
  int32_t nVersion{0};
  uint256 hashMerkleRoot{};
  uint32_t nTime{0};
  uint32_t nBits{0};
  uint32_t nNonce{0};

  int32_t nSequenceId{1};
  unsigned int nTimeMax{0};

  CBlockIndex() = default;
  explicit CBlockIndex(const class CBlockHeader &block);

  uint256 GetBlockHash() const;
  int64_t GetBlockTime() const { return (int64_t)nTime; }
};

// From Bitcoin Core chain.h - Disk storage format for block index
class CDiskBlockIndex : public CBlockIndex {
public:
  uint256 hashPrev;

  CDiskBlockIndex() { hashPrev.SetNull(); }

  explicit CDiskBlockIndex(const CBlockIndex *pindex);

  // Bitcoin Core serialization
  template <typename Stream> void Serialize(Stream &) const {
    // Not implemented - read-only usage
  }

  template <typename Stream> void Unserialize(Stream &s);

  uint256 ConstructBlockHash() const;
};

#endif // BITCOIN_CHAIN_H_COMPAT