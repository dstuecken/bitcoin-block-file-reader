#include "block_reader.h"
#include "flatfile.h"
#include "logging.h"
#include "sha256.h"
#include <algorithm>
#include <cstring>
#include <iomanip>
#include <sstream>

// Bitcoin block magic bytes (mainnet)
static constexpr uint32_t BITCOIN_MAGIC = 0xD9B4BEF9;

class BlockReader::Impl {
public:
  std::string dataDirectory;
  std::unique_ptr<FlatFileSeq> blockFileSeq;

  // Helper to read varint from block data
  size_t readVarInt(const uint8_t *data, size_t offset, size_t maxSize,
                    uint64_t &result) {
    if (offset >= maxSize)
      return 0;

    uint8_t first = data[offset];
    if (first < 0xFD) {
      result = first;
      return 1;
    } else if (first == 0xFD && offset + 3 <= maxSize) {
      result = data[offset + 1] | (data[offset + 2] << 8);
      return 3;
    } else if (first == 0xFE && offset + 5 <= maxSize) {
      result = data[offset + 1] | (data[offset + 2] << 8) |
               (data[offset + 3] << 16) | (data[offset + 4] << 24);
      return 5;
    } else if (first == 0xFF && offset + 9 <= maxSize) {
      result = 0;
      for (int i = 0; i < 8; i++) {
        result |= (static_cast<uint64_t>(data[offset + 1 + i]) << (8 * i));
      }
      return 9;
    }
    return 0;
  }

  // Convert bytes to hex string
  std::string bytesToHex(const uint8_t *data, size_t len,
                         bool reverse = false) {
    std::stringstream ss;
    ss << std::hex << std::setfill('0');
    if (reverse) {
      for (int i = len - 1; i >= 0; i--) {
        ss << std::setw(2) << static_cast<int>(data[i]);
      }
    } else {
      for (size_t i = 0; i < len; ++i) {
        ss << std::setw(2) << static_cast<int>(data[i]);
      }
    }
    return ss.str();
  }
};

BlockReader::BlockReader() : pImpl(std::make_unique<Impl>()) {}

BlockReader::~BlockReader() = default;

bool BlockReader::initialize(const std::string &dataDir) {
  pImpl->dataDirectory = dataDir;
  std::string blocksDir = dataDir + "/blocks";

  pImpl->blockFileSeq = std::make_unique<FlatFileSeq>(fs::u8path(blocksDir),
                                                      "blk", 128 * 1024 * 1024);

  return true;
}

bool BlockReader::readBlock(int fileNum, unsigned int dataPos,
                            std::vector<uint8_t> &blockData) {
  if (!pImpl->blockFileSeq) {
    LogError("BlockReader not initialized\n");
    return false;
  }

  FlatFilePos pos(fileNum, dataPos);
  FILE *file = pImpl->blockFileSeq->Open(pos, true);
  if (!file) {
    LogError("Failed to open block file %d\n", fileNum);
    return false;
  }

  // Seek to the position
  if (fseek(file, dataPos, SEEK_SET) != 0) {
    fclose(file);
    LogError("Failed to seek to position %u in file %d\n", dataPos, fileNum);
    return false;
  }

  // Read magic bytes
  uint32_t magic;
  if (fread(&magic, sizeof(magic), 1, file) != 1) {
    fclose(file);
    LogError("Failed to read magic bytes\n");
    return false;
  }

  if (magic != BITCOIN_MAGIC) {
    fclose(file);
    LogError("Invalid magic bytes: 0x%08x\n", magic);
    return false;
  }

  // Read block size
  uint32_t blockSize;
  if (fread(&blockSize, sizeof(blockSize), 1, file) != 1) {
    fclose(file);
    LogError("Failed to read block size\n");
    return false;
  }

  // Read block data
  blockData.resize(blockSize);
  if (fread(blockData.data(), 1, blockSize, file) != blockSize) {
    fclose(file);
    LogError("Failed to read block data\n");
    return false;
  }

  fclose(file);
  return true;
}

bool BlockReader::getTransactionIds(const std::vector<uint8_t> &blockData,
                                    std::vector<std::string> &txIds) {
  if (blockData.size() < 80) {
    return false; // Block header is 80 bytes minimum
  }

  size_t offset = 80; // Skip block header

  // Read transaction count
  uint64_t txCount;
  size_t varintSize =
      pImpl->readVarInt(blockData.data(), offset, blockData.size(), txCount);
  if (varintSize == 0) {
    return false;
  }
  offset += varintSize;

  txIds.clear();
  txIds.reserve(txCount);

  // Parse each transaction to get its hash
  for (uint64_t i = 0; i < txCount; i++) {
    if (offset >= blockData.size()) {
      break;
    }

    size_t txStart = offset;

    // Read version (4 bytes)
    if (offset + 4 > blockData.size())
      break;
    offset += 4;

    // Check for witness marker and flag
    bool hasWitness = false;
    if (offset + 2 <= blockData.size() && blockData[offset] == 0 &&
        blockData[offset + 1] != 0) {
      hasWitness = true;
      offset += 2; // Skip marker and flag
    }

    // Read input count
    uint64_t inputCount;
    varintSize = pImpl->readVarInt(blockData.data(), offset, blockData.size(),
                                   inputCount);
    if (varintSize == 0)
      break;
    offset += varintSize;

    // Skip inputs
    for (uint64_t j = 0; j < inputCount; j++) {
      if (offset + 36 > blockData.size())
        break; // prevout hash + index
      offset += 36;

      uint64_t scriptLen;
      varintSize = pImpl->readVarInt(blockData.data(), offset, blockData.size(),
                                     scriptLen);
      if (varintSize == 0)
        break;
      offset += varintSize + scriptLen;

      if (offset + 4 > blockData.size())
        break; // sequence
      offset += 4;
    }

    // Read output count
    uint64_t outputCount;
    varintSize = pImpl->readVarInt(blockData.data(), offset, blockData.size(),
                                   outputCount);
    if (varintSize == 0)
      break;
    offset += varintSize;

    // Skip outputs
    for (uint64_t j = 0; j < outputCount; j++) {
      if (offset + 8 > blockData.size())
        break; // value
      offset += 8;

      uint64_t scriptLen;
      varintSize = pImpl->readVarInt(blockData.data(), offset, blockData.size(),
                                     scriptLen);
      if (varintSize == 0)
        break;
      offset += varintSize + scriptLen;
    }

    // Skip witness data if present
    if (hasWitness) {
      for (uint64_t j = 0; j < inputCount; j++) {
        uint64_t witnessCount;
        varintSize = pImpl->readVarInt(blockData.data(), offset,
                                       blockData.size(), witnessCount);
        if (varintSize == 0)
          break;
        offset += varintSize;

        for (uint64_t k = 0; k < witnessCount; k++) {
          uint64_t witnessLen;
          varintSize = pImpl->readVarInt(blockData.data(), offset,
                                         blockData.size(), witnessLen);
          if (varintSize == 0)
            break;
          offset += varintSize + witnessLen;
        }
      }
    }

    // Read locktime (4 bytes)
    if (offset + 4 > blockData.size())
      break;
    size_t txEnd = offset + 4;
    offset = txEnd;

    // Calculate transaction hash (double SHA256)
    // For witness transactions, we need to hash the non-witness serialization
    size_t txLen = txEnd - txStart;
    std::vector<uint8_t> hash =
        SHA256::doubleHash(blockData.data() + txStart, txLen);
    std::reverse(hash.begin(), hash.end());
    txIds.push_back(pImpl->bytesToHex(hash.data(), hash.size()));
  }

  return true;
}

void BlockReader::calculateBlockSizes(const std::vector<uint8_t> &blockData,
                                      uint64_t &size, uint64_t &strippedSize,
                                      uint64_t &weight) {
  size = blockData.size();

  // For now, use simplified calculation
  // TODO: Properly calculate stripped size by removing witness data
  strippedSize = size; // Simplified

  // Weight calculation per BIP 141: weight = base_size * 3 + total_size
  // For now, estimate
  weight = strippedSize * 3 + size;
}
