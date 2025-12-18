#include "block_index_db.h"
#include "bitcoin_serialize.h"
#include "leveldb_config.h"
#include "logging.h"
#include <iomanip>
#include <leveldb/db.h>
#include <sstream>

static constexpr uint8_t DB_BLOCK_INDEX = 'b';

BlockIndexDB::BlockIndexDB() = default;

BlockIndexDB::~BlockIndexDB() { close(); }

void BlockIndexDB::close() {
  if (db) {
    db.reset();
  }
}

bool BlockIndexDB::open(const std::string &dataDir, leveldb::Env *env) {
  std::string dbPath = dataDir + "/blocks/index";

  LogPrintf("Opening LevelDB database at: %s\n", dbPath);

  // Verify read-only access and warn if writable
  if (!LevelDBConfig::verifyReadOnlyAccess(dbPath)) {
    return false;
  }

  // Use shared Bitcoin Core-compatible configuration (8 MiB cache for block
  // index)
  leveldb::Options options = LevelDBConfig::getReadOnlyOptions(8 << 20, env);

  leveldb::DB *rawDb;
  leveldb::Status status = leveldb::DB::Open(options, dbPath, &rawDb);

  if (status.ok()) {
    db.reset(rawDb);

    LogPrintf("LevelDB opened successfully\n");
    LogPrintf("  Database path: %s\n", dbPath);

    std::string testKey;
    testKey.push_back(DB_BLOCK_INDEX);
    std::string testValue;
    leveldb::Status testStatus = db->Get(getReadOptions(), testKey, &testValue);

    LogPrintf(
        "Database accessibility test: %s\n",
        (testStatus.ok() || testStatus.IsNotFound() ? "PASSED" : "FAILED"));

    LogPrintf("Successfully opened block index database (READ-ONLY): %s\n",
              dbPath);
    LogPrintf("Database opened in secure read-only mode with integrity checks "
              "enabled.\n");
    return true;
  } else {
    LogError("Failed to open block index database: %s\n", status.ToString());
    LogError("  Database path: %s\n", dbPath);
    return false;
  }
}

bool BlockIndexDB::hexToUint256(const std::string &hex, uint256 &result) {
  if (hex.length() != 64)
    return false;

  result.SetNull();
  for (size_t i = 0; i < 64; i += 2) {
    char byte_str[3] = {hex[i], hex[i + 1], '\0'};
    unsigned int byte_val;
    if (sscanf(byte_str, "%02x", &byte_val) != 1) {
      return false;
    }
    // Bitcoin stores hashes in reverse byte order
    result.data[31 - (i / 2)] = static_cast<uint8_t>(byte_val);
  }
  return true;
}

std::string BlockIndexDB::uint256ToHex(const uint256 &hash) {
  std::stringstream ss;
  ss << std::hex << std::setfill('0');
  // Bitcoin displays hashes in reverse byte order
  for (int i = 31; i >= 0; i--) {
    ss << std::setw(2) << static_cast<int>(hash.data[i]);
  }
  return ss.str();
}

std::string BlockIndexDB::makeBlockIndexKey(const uint256 &blockHash) {
  std::string key;
  key.reserve(33);
  key.push_back(DB_BLOCK_INDEX);
  key.append(reinterpret_cast<const char *>(blockHash.data), 32);
  return key;
}

leveldb::ReadOptions BlockIndexDB::getReadOptions() const {
  // Use shared Bitcoin Core-compatible read options
  return LevelDBConfig::getReadOptions();
}

bool BlockIndexDB::getBlockHeight(const std::string &blockHashHex,
                                  int &height) {
  CDiskBlockIndex index;
  if (getBlockIndex(blockHashHex, index)) {
    height = index.nHeight;
    return true;
  }
  return false;
}

bool BlockIndexDB::getBlockIndex(const std::string &blockHashHex,
                                 CDiskBlockIndex &index) {
  if (!db)
    return false;

  uint256 blockHash;
  if (!hexToUint256(blockHashHex, blockHash)) {
    LogError("Invalid block hash format: %s\n", blockHashHex);
    return false;
  }

  std::string key = makeBlockIndexKey(blockHash);
  std::string value;

  LogPrintf("Reading block index for hash: %s\n", blockHashHex);

  leveldb::Status status = db->Get(getReadOptions(), key, &value);
  if (status.ok()) {
    LogPrintf("  Found block index entry (%d bytes)\n", value.size());

    try {
      DataStream stream(reinterpret_cast<const uint8_t *>(value.data()),
                        value.size());
      stream >> index;

      LogPrintf("  Successfully deserialized block index\n");
      LogPrintf("    Height: %d\n", index.nHeight);
      LogPrintf("    File: blk%05d.dat\n", index.nFile);
      LogPrintf("    Data position: %d\n", index.nDataPos);

      return true;
    } catch (const std::exception &e) {
      LogError("Failed to deserialize block index: %s\n", e.what());
      return false;
    }
  } else if (status.IsNotFound()) {
    LogError("Block not found in index: %s\n", blockHashHex);
    return false;
  } else {
    LogError("Database error: %s\n", status.ToString());
    return false;
  }
}

bool BlockIndexDB::loadAllBlockIndices(
    std::unordered_map<std::string, CDiskBlockIndex> &indices) {
  if (!db)
    return false;

  LogPrintf("Starting to load all block indices from LevelDB...\n");

  std::unique_ptr<leveldb::Iterator> it(db->NewIterator(getReadOptions()));

  std::string prefix;
  prefix.push_back(DB_BLOCK_INDEX);
  it->Seek(prefix);

  int count = 0;
  int skipped = 0;

  while (it->Valid()) {
    leveldb::Slice key = it->key();

    if (key.size() != 33 || key[0] != DB_BLOCK_INDEX) {
      skipped++;
      it->Next();
      continue;
    }

    try {
      uint256 blockHash;
      std::memcpy(blockHash.data, key.data() + 1, 32);
      std::string hashHex = uint256ToHex(blockHash);

      leveldb::Slice value = it->value();
      DataStream stream(reinterpret_cast<const uint8_t *>(value.data()),
                        value.size());
      CDiskBlockIndex index;
      stream >> index;

      indices[hashHex] = index;
      count++;

      if (count % 10000 == 0) {
        LogPrintf("  Loaded %d block indices...\n", count);
      }
    } catch (const std::exception &e) {
      LogError("Failed to parse block index entry: %s\n", e.what());
    }

    it->Next();
  }

  LogPrintf("Finished loading block indices:\n");
  LogPrintf("  Total loaded: %d\n", count);
  LogPrintf("  Skipped (non-block entries): %d\n", skipped);

  return count > 0;
}

bool BlockIndexDB::getHighestBlock(int &height) {
  if (!db)
    return false;

  std::unique_ptr<leveldb::Iterator> it(db->NewIterator(getReadOptions()));

  std::string prefix;
  prefix.push_back(DB_BLOCK_INDEX);
  it->Seek(prefix);

  int maxHeight = -1;
  bool found = false;

  while (it->Valid()) {
    leveldb::Slice key = it->key();

    if (key.size() != 33 || key[0] != DB_BLOCK_INDEX) {
      it->Next();
      continue;
    }

    try {
      leveldb::Slice value = it->value();
      DataStream stream(reinterpret_cast<const uint8_t *>(value.data()),
                        value.size());
      CDiskBlockIndex index;
      stream >> index;

      if (index.nHeight > maxHeight) {
        maxHeight = index.nHeight;
        found = true;
      }
    } catch (const std::exception &e) {
      LogError("Failed to parse block index entry: %s\n", e.what());
    }

    it->Next();
  }

  if (found) {
    height = maxHeight;
    return true;
  }

  return false;
}

bool BlockIndexDB::getNextBlock(const std::string &blockHashHex,
                                std::string &nextBlockHash) {
  if (!db)
    return false;

  uint256 currentBlockHash;
  if (!hexToUint256(blockHashHex, currentBlockHash)) {
    return false;
  }

  std::unique_ptr<leveldb::Iterator> it(db->NewIterator(getReadOptions()));

  std::string prefix;
  prefix.push_back(DB_BLOCK_INDEX);
  it->Seek(prefix);

  while (it->Valid()) {
    leveldb::Slice key = it->key();

    if (key.size() != 33 || key[0] != DB_BLOCK_INDEX) {
      it->Next();
      continue;
    }

    try {
      leveldb::Slice value = it->value();
      DataStream stream(reinterpret_cast<const uint8_t *>(value.data()),
                        value.size());
      CDiskBlockIndex index;
      stream >> index;

      // Check if this block's previous hash matches our block
      if (index.hashPrev == currentBlockHash) {
        // Found the next block
        uint256 blockHash;
        std::memcpy(blockHash.data, key.data() + 1, 32);
        nextBlockHash = uint256ToHex(blockHash);
        return true;
      }
    } catch (const std::exception &e) {
      // Skip invalid entries
    }

    it->Next();
  }

  return false; // No next block found
}

bool BlockIndexDB::getBlockAtHeight(int height, std::string &blockHash) {
  // 1. Find the tip
  int tipHeight = 0;
  if (!getHighestBlock(tipHeight)) {
    return false;
  }

  if (height > tipHeight) {
    return false;
  }

  // 2. Find the tip block to start walking back
  std::unique_ptr<leveldb::Iterator> it(db->NewIterator(getReadOptions()));
  std::string prefix;
  prefix.push_back(DB_BLOCK_INDEX);
  it->Seek(prefix);

  CDiskBlockIndex currentBlock;
  uint256 currentHash;
  bool foundTip = false;

  while (it->Valid()) {
    leveldb::Slice key = it->key();
    if (key.size() != 33 || key[0] != DB_BLOCK_INDEX) {
      it->Next();
      continue;
    }

    try {
      leveldb::Slice value = it->value();
      DataStream stream(reinterpret_cast<const uint8_t *>(value.data()),
                        value.size());
      CDiskBlockIndex index;
      stream >> index;

      if (index.nHeight == tipHeight) {
        currentBlock = index;
        std::memcpy(currentHash.data, key.data() + 1, 32);
        foundTip = true;
        break;
      }
    } catch (...) {
    }
    it->Next();
  }

  if (!foundTip)
    return false;

  // 3. Walk back to the requested height
  while (currentBlock.nHeight > height) {
    if (currentBlock.hashPrev.IsNull())
      return false;

    currentHash = currentBlock.hashPrev;
    std::string prevHashHex = uint256ToHex(currentHash);

    if (!getBlockIndex(prevHashHex, currentBlock)) {
      return false;
    }
  }

  if (currentBlock.nHeight == height) {
    blockHash = uint256ToHex(currentHash);
    return true;
  }

  return false;
}
bool BlockIndexDB::getChainTip(int &height, std::string &blockHash) {
  // For now, use getHighestBlock to get the tip height
  // In a full implementation, this would track the active chain
  if (!getHighestBlock(height)) {
    return false;
  }

  // Find the block at this height
  // This is a simplified implementation - in reality we'd track the active
  // chain
  std::unique_ptr<leveldb::Iterator> it(db->NewIterator(getReadOptions()));

  std::string prefix;
  prefix.push_back(DB_BLOCK_INDEX);
  it->Seek(prefix);

  while (it->Valid()) {
    leveldb::Slice key = it->key();

    if (key.size() != 33 || key[0] != DB_BLOCK_INDEX) {
      it->Next();
      continue;
    }

    try {
      leveldb::Slice value = it->value();
      DataStream stream(reinterpret_cast<const uint8_t *>(value.data()),
                        value.size());
      CDiskBlockIndex index;
      stream >> index;

      if (index.nHeight == height) {
        uint256 hash;
        std::memcpy(hash.data, key.data() + 1, 32);
        blockHash = uint256ToHex(hash);
        return true;
      }
    } catch (const std::exception &e) {
      // Skip invalid entries
    }

    it->Next();
  }

  return false;
}

bool BlockIndexDB::getMedianTimePast(const std::string &blockHashHex,
                                     uint32_t &medianTime) {
  // Get the current block
  CDiskBlockIndex currentBlock;
  if (!getBlockIndex(blockHashHex, currentBlock)) {
    return false;
  }

  // Collect timestamps of up to 11 blocks (current + 10 previous)
  std::vector<uint32_t> timestamps;
  timestamps.push_back(currentBlock.nTime);

  // Walk back through previous blocks
  uint256 prevHash = currentBlock.hashPrev;
  for (int i = 0; i < 10 && !prevHash.IsNull(); i++) {
    std::string prevHashHex = uint256ToHex(prevHash);
    CDiskBlockIndex prevBlock;
    if (getBlockIndex(prevHashHex, prevBlock)) {
      timestamps.push_back(prevBlock.nTime);
      prevHash = prevBlock.hashPrev;
    } else {
      break;
    }
  }

  // Calculate median
  if (timestamps.empty()) {
    return false;
  }

  std::sort(timestamps.begin(), timestamps.end());
  medianTime = timestamps[timestamps.size() / 2];
  return true;
}

template <typename Stream> void CDiskBlockIndex::Unserialize(Stream &s) {
  [[maybe_unused]] uint64_t nVersionVar = s.ReadVarInt(); // VarInt version
  nHeight = (int)s.ReadVarInt();
  nStatus = (uint32_t)s.ReadVarInt();
  nTx = (unsigned int)s.ReadVarInt();
  if (nStatus & (BLOCK_HAVE_DATA | BLOCK_HAVE_UNDO))
    nFile = (int)s.ReadVarInt();
  if (nStatus & BLOCK_HAVE_DATA)
    nDataPos = (unsigned int)s.ReadVarInt();
  if (nStatus & BLOCK_HAVE_UNDO)
    nUndoPos = (unsigned int)s.ReadVarInt();

  // Block header
  s >> nVersion >> hashPrev >> hashMerkleRoot >> nTime >> nBits >> nNonce;
}

bool BlockIndexDB::getLatestBlock(std::string &blockHash, uint32_t &height) {
  int h;
  if (getChainTip(h, blockHash)) {
    height = static_cast<uint32_t>(h);
    return true;
  }
  return false;
}

// Explicit instantiation
template void CDiskBlockIndex::Unserialize<DataStream>(DataStream &s);