#ifndef BITCOIN_TRANSACTION_H
#define BITCOIN_TRANSACTION_H

#include "bitcoin_chain.h"
#include "bitcoin_serialize.h"
#include "prevector.h"
#include <memory>
#include <string>
#include <vector>

// Forward declarations
class CTransaction;

// Previous output reference
class COutPoint {
public:
  uint256 hash;
  uint32_t n;

  COutPoint() : n((uint32_t)-1) { hash.SetNull(); }
  COutPoint(uint256 hashIn, uint32_t nIn) : hash(hashIn), n(nIn) {}

  template <typename Stream> void Serialize(Stream &s) const { s << hash << n; }

  template <typename Stream> void Unserialize(Stream &s) { s >> hash >> n; }

  bool IsNull() const { return hash.IsNull() && n == (uint32_t)-1; }

  bool operator<(const COutPoint &other) const {
    int cmp = memcmp(hash.data, other.hash.data, 32);
    return cmp < 0 || (cmp == 0 && n < other.n);
  }
};

// Script class (minimal implementation)
class CScript : public prevector<28, uint8_t> {
public:
  CScript() {}
  CScript(prevector<28, uint8_t>::const_iterator pbegin,
          prevector<28, uint8_t>::const_iterator pend)
      : prevector<28, uint8_t>(pbegin, pend) {}
  CScript(const unsigned char *pbegin, const unsigned char *pend)
      : prevector<28, uint8_t>(pbegin, pend) {}

  template <typename Stream> void Serialize(Stream &s) const {
    // Serialize as variable length string
    uint64_t len = size();
    s.WriteCompactSize(len);
    for (uint8_t b : *this) {
      s << b;
    }
  }

  template <typename Stream> void Unserialize(Stream &s) {
    uint64_t len = s.ReadCompactSize();
    resize(len);
    for (size_t i = 0; i < len; i++) {
      uint8_t b;
      s >> b;
      (*this)[i] = b;
    }
  }

  // Convert to ASM string (disassembly)
  std::string ToString() const;
};

// Witness data for a single input
class CScriptWitness {
public:
  std::vector<std::vector<uint8_t>> stack;

  bool IsNull() const { return stack.empty(); }

  template <typename Stream> void Serialize(Stream &s) const {
    s.WriteCompactSize(stack.size());
    for (const auto &item : stack) {
      s.WriteCompactSize(item.size());
      for (uint8_t b : item)
        s << b;
    }
  }

  template <typename Stream> void Unserialize(Stream &s) {
    uint64_t count = s.ReadCompactSize();
    stack.resize(count);
    for (size_t i = 0; i < count; i++) {
      uint64_t len = s.ReadCompactSize();
      stack[i].resize(len);
      for (size_t j = 0; j < len; j++) {
        uint8_t b;
        s >> b;
        stack[i][j] = b;
      }
    }
  }
};

// Transaction input
class CTxIn {
public:
  COutPoint prevout;
  CScript scriptSig;
  uint32_t nSequence;
  CScriptWitness scriptWitness; // Witness data

  CTxIn() : nSequence(0xFFFFFFFF) {}

  template <typename Stream> void Serialize(Stream &s) const {
    s << prevout << scriptSig << nSequence;
  }

  template <typename Stream> void Unserialize(Stream &s) {
    s >> prevout >> scriptSig >> nSequence;
  }
};

// Transaction output
class CTxOut {
public:
  int64_t nValue;
  CScript scriptPubKey;

  CTxOut() : nValue(-1) {}
  CTxOut(int64_t nValueIn, CScript scriptPubKeyIn)
      : nValue(nValueIn), scriptPubKey(scriptPubKeyIn) {}

  template <typename Stream> void Serialize(Stream &s) const {
    s << nValue << scriptPubKey;
  }

  template <typename Stream> void Unserialize(Stream &s) {
    s >> nValue >> scriptPubKey;
  }
};

// Full Transaction
class CTransaction {
public:
  static const int32_t CURRENT_VERSION = 2;

  // Transaction data
  int32_t nVersion;
  std::vector<CTxIn> vin;
  std::vector<CTxOut> vout;
  uint32_t nLockTime;

  // Cached hash
  mutable uint256 hash;
  mutable bool hashValid{false};

  // Witness hash
  mutable uint256 witnessHash;
  mutable bool witnessHashValid{false};

  CTransaction() : nVersion(CURRENT_VERSION), nLockTime(0) {}

  template <typename Stream> void Serialize(Stream &s) const {
    s << nVersion;
    // Logic for witness serialization would go here
    // For now, basic serialization
    s.WriteCompactSize(vin.size());
    for (const auto &txin : vin)
      s << txin;
    s.WriteCompactSize(vout.size());
    for (const auto &txout : vout)
      s << txout;
    s << nLockTime;
  }

  template <typename Stream> void Unserialize(Stream &s) {
    s >> nVersion;

    // Check for extended format (witness)
    // This is tricky because we need to peek or handle the flags
    // Simplified logic:
    // uint8_t dummy = 0;
    // In a real implementation we need to handle the witness flag 0x00 0x01
    // But DataStream doesn't support peeking easily.
    // We'll assume standard format for now or implement proper witness handling
    // in cpp

    uint64_t nVin = s.ReadCompactSize();
    // Handle witness marker
    bool hasWitness = false;
    if (nVin == 0) {
      uint8_t flags;
      s >> flags;
      if (flags != 0) {
        hasWitness = true;
        nVin = s.ReadCompactSize();
      }
    }

    vin.resize(nVin);
    for (size_t i = 0; i < nVin; i++)
      s >> vin[i];

    uint64_t nVout = s.ReadCompactSize();
    vout.resize(nVout);
    for (size_t i = 0; i < nVout; i++)
      s >> vout[i];

    if (hasWitness) {
      for (size_t i = 0; i < nVin; i++) {
        vin[i].scriptWitness.Unserialize(s);
      }
    }

    s >> nLockTime;

    hashValid = false;
  }

  uint256 GetHash() const;
  uint256 GetWitnessHash() const;

  // Calculate size/weight
  size_t GetTotalSize() const;
  size_t GetBaseSize() const;
  size_t GetWeight() const;
  size_t GetVirtualSize() const;

  bool IsCoinBase() const {
    return (vin.size() == 1 && vin[0].prevout.IsNull());
  }
};

// Position of a transaction in a block file
class CDiskTxPos {
public:
  int nFile;
  uint32_t nPos;
  uint32_t nTxOffset; // Offset of tx in the block

  CDiskTxPos() { SetNull(); }

  void SetNull() {
    nFile = -1;
    nPos = 0;
    nTxOffset = 0;
  }

  template <typename Stream> void Serialize(Stream &s) const {
    s.WriteVarInt(nFile);
    s.WriteVarInt(nPos);
    s.WriteVarInt(nTxOffset);
  }

  template <typename Stream> void Unserialize(Stream &s) {
    nFile = (int)s.ReadVarInt();
    nPos = (uint32_t)s.ReadVarInt();
    nTxOffset = (uint32_t)s.ReadVarInt();
  }
};

#endif // BITCOIN_TRANSACTION_H
