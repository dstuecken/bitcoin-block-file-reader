#include "difficulty.h"
#include <iomanip>
#include <sstream>

// Implementation based on Bitcoin Core's GetDifficulty function
// Reference: bitcoin-src/src/rpc/blockchain.cpp lines 96-114
double GetDifficulty(uint32_t nBits) {
  int nShift = (nBits >> 24) & 0xff;
  double dDiff = (double)0x0000ffff / (double)(nBits & 0x00ffffff);

  while (nShift < 29) {
    dDiff *= 256.0;
    nShift++;
  }
  while (nShift > 29) {
    dDiff /= 256.0;
    nShift--;
  }

  return dDiff;
}

std::string BitsToHex(uint32_t nBits) {
  std::stringstream ss;
  ss << std::hex << std::setfill('0') << std::setw(8) << nBits;
  return ss.str();
}

std::string VersionToHex(int32_t nVersion) {
  std::stringstream ss;
  ss << std::hex << std::setfill('0') << std::setw(8)
     << static_cast<uint32_t>(nVersion);
  return ss.str();
}
