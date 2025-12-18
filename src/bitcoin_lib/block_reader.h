#ifndef BLOCK_READER_H
#define BLOCK_READER_H

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

class BlockReader {
public:
  BlockReader();
  ~BlockReader();

  // Initialize with Bitcoin data directory
  bool initialize(const std::string &dataDir);

  // Read raw block from file given file position
  bool readBlock(int fileNum, unsigned int dataPos,
                 std::vector<uint8_t> &blockData);

  // Extract transaction IDs from block data
  bool getTransactionIds(const std::vector<uint8_t> &blockData,
                         std::vector<std::string> &txIds);

  // Calculate block sizes (size, strippedsize, weight)
  void calculateBlockSizes(const std::vector<uint8_t> &blockData,
                           uint64_t &size, uint64_t &strippedSize,
                           uint64_t &weight);

private:
  class Impl;
  std::unique_ptr<Impl> pImpl;
};

#endif // BLOCK_READER_H
