#include "bitcoin_chain.h"
#include "sha256.h"
#include <cstring>
#include <iomanip>
#include <sstream>

std::string uint256::ToString() const {
  std::stringstream ss;
  ss << std::hex << std::setfill('0');
  for (int i = 31; i >= 0; i--) {
    ss << std::setw(2) << static_cast<int>(data[i]);
  }
  return ss.str();
}

bool uint256::IsNull() const {
  for (int i = 0; i < 32; i++) {
    if (data[i] != 0)
      return false;
  }
  return true;
}

uint256 CBlockIndex::GetBlockHash() const {
  if (phashBlock)
    return *phashBlock;
  // If no hash stored, construct from header
  return uint256{}; // Simplified
}

CDiskBlockIndex::CDiskBlockIndex(const CBlockIndex *pindex)
    : CBlockIndex(*pindex) {
  hashPrev = (pprev ? pprev->GetBlockHash() : uint256());
}

uint256 CDiskBlockIndex::ConstructBlockHash() const {
  // Create block header and hash it
  struct BlockHeader {
    int32_t nVersion;
    uint256 hashPrevBlock;
    uint256 hashMerkleRoot;
    uint32_t nTime;
    uint32_t nBits;
    uint32_t nNonce;
  } header;

  header.nVersion = nVersion;
  header.hashPrevBlock = hashPrev;
  header.hashMerkleRoot = hashMerkleRoot;
  header.nTime = nTime;
  header.nBits = nBits;
  header.nNonce = nNonce;

  // Double SHA256 hash
  std::vector<uint8_t> hash = SHA256::doubleHash(
      reinterpret_cast<const uint8_t *>(&header), sizeof(header));

  uint256 result;
  std::reverse(hash.begin(), hash.end()); // Bitcoin byte order
  std::memcpy(result.data, hash.data(), 32);
  return result;
}

std::string arith_uint256::GetHex() const {
  // For now, return a placeholder zero string
  // In a full implementation, this would convert the internal representation to
  // hex
  return "0000000000000000000000000000000000000000000000000000000000000000";
}