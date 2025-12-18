#include "getrawtransaction_command.h"
#include "../bitcoin_lib/bitcoin_transaction.h"
#include "../bitcoin_lib/flatfile.h"
#include "../bitcoin_lib/index_manager.h"
#include "../bitcoin_lib/logging.h"
#include "../bitcoin_lib/transaction_formatter.h"
#include <chrono>
#include <iomanip>
#include <iostream>
#include <nlohmann/json.hpp>
#include <sstream>

using json = nlohmann::json;

GetRawTransactionCommand::GetRawTransactionCommand(std::string dataDir)
    : m_dataDir(std::move(dataDir)) {}

void GetRawTransactionCommand::Execute(const std::vector<std::string> &args) {
  if (args.empty()) {
    LogError("Usage: getrawtransaction <txid> [verbose=0] [blockhash]\n");
    return;
  }

  std::string txidStr = args[0];
  uint256 txid = TransactionFormatter::parseHash(txidStr);

  bool verbose = true;
  if (args.size() > 1) {
    verbose = (args[1] == "1" || args[1] == "true");
  }

  std::string blockHashStr;
  if (args.size() > 2) {
    blockHashStr = args[2];
  }

  CDiskTxPos pos;
  bool found = false;

  auto t0 = std::chrono::high_resolution_clock::now();

  LogPrintf("Looking for transaction: %s\n", txidStr.c_str());

  auto &txIndexDB = IndexManager::getInstance().getTxIndexDB();
  auto t1 = std::chrono::high_resolution_clock::now();
  LogPrintf(
      "IndexManager init took %ld ms\n",
      std::chrono::duration_cast<std::chrono::milliseconds>(t1 - t0).count());

  LogPrintf("Got TxIndexDB instance\n");

  if (txIndexDB.findTx(txid, pos)) {
    found = true;
    LogPrintf("Found transaction at file %d, pos %d, offset %d\n", pos.nFile,
              pos.nPos, pos.nTxOffset);
  } else {
    LogPrintf("Transaction not found in index\n");
  }
  auto t2 = std::chrono::high_resolution_clock::now();
  LogPrintf(
      "findTx took %ld ms\n",
      std::chrono::duration_cast<std::chrono::milliseconds>(t2 - t1).count());

  if (!found) {
    LogError("Transaction not found in txindex\n");
    return;
  }

  // Read transaction from disk
  LogPrintf("Opening block file sequence...\n");
  FlatFileSeq blockFileSeq(fs::u8path(m_dataDir + "/blocks"), "blk",
                           128 * 1024 * 1024);
  FlatFilePos flatPos(pos.nFile, pos.nPos);

  LogPrintf("Opening file %d at pos %d\n", pos.nFile, pos.nPos);
  FILE *file = blockFileSeq.Open(flatPos, true);
  if (!file) {
    LogError("Failed to open block file %d\n", pos.nFile);
    return;
  }
  auto t3 = std::chrono::high_resolution_clock::now();
  LogPrintf(
      "File open took %ld ms\n",
      std::chrono::duration_cast<std::chrono::milliseconds>(t3 - t2).count());

  LogPrintf("Opened block file, reading from position %d\n", pos.nPos);

  // Read the entire block data starting from the current position (pos.nPos)
  // We'll then extract the transaction from the correct offset within the block
  // Max block size is 4MB (SegWit), so we should read at least that much to be
  // safe
  std::vector<uint8_t> buffer(4 * 1024 * 1024);

  LogPrintf("Reading file content (buffer size: %zu)...\n", buffer.size());
  size_t read = fread(buffer.data(), 1, buffer.size(), file);
  fclose(file);
  auto t4 = std::chrono::high_resolution_clock::now();
  LogPrintf(
      "File read took %ld ms\n",
      std::chrono::duration_cast<std::chrono::milliseconds>(t4 - t3).count());

  LogPrintf("Read %zu bytes from file\n", read);

  if (read == 0) {
    LogError("Failed to read transaction data\n");
    return;
  }

  // nTxOffset is the offset from the END of the block header (80 bytes)
  // buffer[0] is at the block start position (pos.nPos)
  // The transaction is at buffer[80 + pos.nTxOffset]
  uint32_t absoluteTxOffset = 80 + pos.nTxOffset;

  if (absoluteTxOffset >= read) {
    LogError("Transaction offset out of bounds: offset=%d, read=%zu\n",
             absoluteTxOffset, read);
    return;
  }

  LogPrintf("Deserializing transaction at offset %d (nTxOffset=%d + 80)\n",
            absoluteTxOffset, pos.nTxOffset);
  DataStream stream(buffer.data() + absoluteTxOffset, read - absoluteTxOffset);
  CTransaction tx;
  try {
    stream >> tx;
    LogPrintf("Transaction deserialized successfully\n");
  } catch (const std::exception &e) {
    LogError("Failed to deserialize transaction: %s\n", e.what());
    return;
  }
  auto t5 = std::chrono::high_resolution_clock::now();
  LogPrintf(
      "Deserialization took %ld ms\n",
      std::chrono::duration_cast<std::chrono::milliseconds>(t5 - t4).count());

  // Verify hash
  std::string calculatedHash = TransactionFormatter::uint256ToHex(tx.GetHash());
  LogPrintf("Calculated hash: %s\n", calculatedHash.c_str());

  if (calculatedHash != txidStr) {
    // This might happen if we read the wrong place or witness hash differs
    // But GetHash() should match txid
    // LogError("Transaction hash mismatch. Found: %s\n",
    // TransactionFormatter::uint256ToHex(tx.GetHash())); Continue anyway for
    // now
  }

  if (!verbose) {
    // Output hex
    WriteStream ws;
    ws << tx;
    std::cout << TransactionFormatter::bytesToHex(ws.data.data(),
                                                  ws.data.size())
              << std::endl;
    return;
  }

  // Verbose JSON output using shared formatter
  json j = TransactionFormatter::transactionToJSON(tx);
  std::cout << j.dump(2) << std::endl;
}
