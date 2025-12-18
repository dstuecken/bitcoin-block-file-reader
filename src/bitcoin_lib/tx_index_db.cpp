#include "tx_index_db.h"
#include "leveldb_config.h"
#include "logging.h"
#include <chrono>
#include <leveldb/db.h>

TxIndexDB::TxIndexDB() = default;
TxIndexDB::~TxIndexDB() { db.reset(); }

void TxIndexDB::close() {
  if (db) {
    db.reset();
  }
}

bool TxIndexDB::open(const std::string &dataDir, leveldb::Env *env) {
  std::string dbPath = dataDir + "/indexes/txindex";
  LogPrintf("Opening LevelDB txindex at: %s\n", dbPath);

  // Verify read-only access and warn if writable
  if (!LevelDBConfig::verifyReadOnlyAccess(dbPath)) {
    return false;
  }

  // Use shared Bitcoin Core-compatible configuration (2 MiB cache for txindex)
  leveldb::Options options = LevelDBConfig::getReadOnlyOptions(2 << 20, env);

  leveldb::DB *rawDb;
  auto start = std::chrono::high_resolution_clock::now();
  leveldb::Status status = leveldb::DB::Open(options, dbPath, &rawDb);
  auto end = std::chrono::high_resolution_clock::now();
  LogPrintf("LevelDB::DB::Open took %ld ms\n",
            std::chrono::duration_cast<std::chrono::milliseconds>(end - start)
                .count());

  if (status.ok()) {
    db.reset(rawDb);
    LogPrintf("TxIndexDB opened successfully\n");
    return true;
  } else {
    LogError("Failed to open txindex database: %s\n", status.ToString());
    return false;
  }
}

leveldb::ReadOptions TxIndexDB::getReadOptions() const {
  // Use shared Bitcoin Core-compatible read options
  return LevelDBConfig::getReadOptions();
}

bool TxIndexDB::findTx(const uint256 &txid, CDiskTxPos &pos) {
  if (!db)
    return false;

  // Key format: 't' + txid
  std::string key;
  key.push_back('t');
  key.append((const char *)txid.data, 32);

  std::string value;
  leveldb::Status status = db->Get(getReadOptions(), key, &value);

  if (status.ok()) {
    try {
      DataStream stream(reinterpret_cast<const uint8_t *>(value.data()),
                        value.size());
      stream >> pos;
      return true;
    } catch (const std::exception &e) {
      LogError("Failed to deserialize tx pos: %s\n", e.what());
      return false;
    }
  }

  return false;
}
