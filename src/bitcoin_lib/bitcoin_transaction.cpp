#include "bitcoin_transaction.h"
#include "sha256.h"
#include "util/string.h"
#include <iomanip>
#include <sstream>

// Helper to reverse byte order (for hashes)
[[maybe_unused]] static std::string reverseHex(const std::string &hex) {
  std::string result;
  for (int i = hex.length() - 2; i >= 0; i -= 2) {
    result += hex.substr(i, 2);
  }
  return result;
}

uint256 CTransaction::GetHash() const {
  if (hashValid)
    return hash;

  // Serialize non-witness data
  WriteStream s;
  s << nVersion;
  s.WriteCompactSize(vin.size());
  for (const auto &txin : vin) {
    s << txin.prevout << txin.scriptSig << txin.nSequence;
  }
  s.WriteCompactSize(vout.size());
  for (const auto &txout : vout) {
    s << txout;
  }
  s << nLockTime;

  std::vector<uint8_t> dHash = SHA256::doubleHash(s.data.data(), s.data.size());
  memcpy(hash.data, dHash.data(), 32);
  hashValid = true;
  return hash;
}

uint256 CTransaction::GetWitnessHash() const {
  if (witnessHashValid)
    return witnessHash;

  WriteStream s;
  s << nVersion;

  // Witness serialization
  // Marker & Flag
  s.data.push_back(0x00);
  s.data.push_back(0x01);

  s.WriteCompactSize(vin.size());
  for (const auto &txin : vin) {
    s << txin.prevout << txin.scriptSig << txin.nSequence;
  }
  s.WriteCompactSize(vout.size());
  for (const auto &txout : vout) {
    s << txout;
  }

  // Witness data
  for (const auto &txin : vin) {
    txin.scriptWitness.Serialize(s);
  }

  s << nLockTime;

  std::vector<uint8_t> dHash = SHA256::doubleHash(s.data.data(), s.data.size());
  memcpy(witnessHash.data, dHash.data(), 32);
  witnessHashValid = true;
  return witnessHash;
}

size_t CTransaction::GetTotalSize() const {
  WriteStream s;
  // Full serialization including witness
  // Note: This is simplified, ideally we'd use a size-counting stream

  // If no witness, just base size
  bool hasWitness = false;
  for (const auto &txin : vin) {
    if (!txin.scriptWitness.IsNull()) {
      hasWitness = true;
      break;
    }
  }

  if (!hasWitness)
    return GetBaseSize();

  s << nVersion;
  s.data.push_back(0x00);
  s.data.push_back(0x01);
  s.WriteCompactSize(vin.size());
  for (const auto &txin : vin)
    s << txin;
  s.WriteCompactSize(vout.size());
  for (const auto &txout : vout)
    s << txout;
  for (const auto &txin : vin)
    txin.scriptWitness.Serialize(s);
  s << nLockTime;

  return s.data.size();
}

size_t CTransaction::GetBaseSize() const {
  WriteStream s;
  s << nVersion;
  s.WriteCompactSize(vin.size());
  for (const auto &txin : vin)
    s << txin;
  s.WriteCompactSize(vout.size());
  for (const auto &txout : vout)
    s << txout;
  s << nLockTime;
  return s.data.size();
}

size_t CTransaction::GetWeight() const {
  return GetBaseSize() * 3 + GetTotalSize();
}

size_t CTransaction::GetVirtualSize() const { return (GetWeight() + 3) / 4; }

// Minimal script disassembly
std::string CScript::ToString() const {
  std::string ret;
  const_iterator it = begin();
  while (it != end()) {
    if (!ret.empty())
      ret += " ";

    // Read opcode
    uint8_t opcode = *it;

    if (opcode >= 0x01 && opcode <= 0x4b) {
      // Push data
      int len = opcode;
      it++;
      if (it + len > end())
        break;

      std::stringstream ss;
      ss << std::hex << std::setfill('0');
      for (int i = 0; i < len; i++) {
        ss << std::setw(2) << (int)*(it++);
      }
      ret += ss.str();
    } else {
      // Just print opcode number for now (simplified)
      // In a real implementation we'd map opcodes to names
      std::stringstream ss;
      ss << "OP_" << (int)opcode;
      ret += ss.str();
      it++;
    }
  }
  return ret;
}
