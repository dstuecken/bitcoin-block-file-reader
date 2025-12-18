#ifndef TX_INDEX_DB_H
#define TX_INDEX_DB_H

#include "bitcoin_transaction.h"
#include <leveldb/db.h>
#include <memory>
#include <string>

class TxIndexDB {
public:
  TxIndexDB();
  ~TxIndexDB();

  // Open Bitcoin Core's txindex database (READ-ONLY)
  bool open(const std::string &dataDir, leveldb::Env *env = nullptr);
  void close();

  // Check if database is open
  bool isOpen() const { return db != nullptr; }

  // Look up transaction position by txid
  bool findTx(const uint256 &txid, CDiskTxPos &pos);

private:
  std::unique_ptr<leveldb::DB> db;

  // Create standard read-only options
  leveldb::ReadOptions getReadOptions() const;
};

#endif // TX_INDEX_DB_H
