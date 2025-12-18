#ifndef TRANSACTION_FORMATTER_H
#define TRANSACTION_FORMATTER_H

#include "bitcoin_transaction.h"
#include <nlohmann/json.hpp>
#include <string>

// Utility functions for formatting transactions to JSON
namespace TransactionFormatter {

// Convert bytes to hex string
std::string bytesToHex(const uint8_t *data, size_t len);

// Reverse hex string (for hash display)
std::string reverseHex(const std::string &hex);

// Convert uint256 to hex string
std::string uint256ToHex(const uint256 &hash);

// Parse hex string to uint256
uint256 parseHash(const std::string &hex);

// Convert a transaction to JSON format (used by getrawtransaction and listblocks)
nlohmann::json transactionToJSON(const CTransaction &tx);

} // namespace TransactionFormatter

#endif // TRANSACTION_FORMATTER_H


