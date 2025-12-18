#ifndef DIFFICULTY_H
#define DIFFICULTY_H

#include <cstdint>
#include <string>

// Calculate difficulty from nBits (compact target representation)
// Matches Bitcoin Core's GetDifficulty function
double GetDifficulty(uint32_t nBits);

// Format nBits as 8-digit hex string
std::string BitsToHex(uint32_t nBits);

// Format version as 8-digit hex string
std::string VersionToHex(int32_t nVersion);

#endif // DIFFICULTY_H
