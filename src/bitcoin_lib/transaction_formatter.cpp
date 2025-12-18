#include "transaction_formatter.h"
#include "bitcoin_serialize.h"
#include <iomanip>
#include <sstream>

using json = nlohmann::json;

namespace TransactionFormatter {

std::string bytesToHex(const uint8_t *data, size_t len) {
  std::stringstream ss;
  ss << std::hex << std::setfill('0');
  for (size_t i = 0; i < len; ++i) {
    ss << std::setw(2) << static_cast<int>(data[i]);
  }
  return ss.str();
}

std::string reverseHex(const std::string &hex) {
  std::string result;
  for (int i = hex.length() - 2; i >= 0; i -= 2) {
    result += hex.substr(i, 2);
  }
  return result;
}

std::string uint256ToHex(const uint256 &hash) {
  return reverseHex(bytesToHex(hash.data, 32));
}

uint256 parseHash(const std::string &hex) {
  uint256 hash;
  std::string reversed = reverseHex(hex);

  for (size_t i = 0; i < 32; i++) {
    std::string byteStr = reversed.substr(i * 2, 2);
    hash.data[i] = static_cast<uint8_t>(strtol(byteStr.c_str(), nullptr, 16));
  }
  return hash;
}

json transactionToJSON(const CTransaction &tx) {
  json j;

  // Serialize transaction to hex
  WriteStream ws;
  ws << tx;
  j["hex"] = bytesToHex(ws.data.data(), ws.data.size());
  j["txid"] = uint256ToHex(tx.GetHash());
  j["hash"] = uint256ToHex(tx.GetWitnessHash());
  j["size"] = tx.GetTotalSize();
  j["vsize"] = tx.GetVirtualSize();
  j["weight"] = tx.GetWeight();
  j["version"] = tx.nVersion;
  j["locktime"] = tx.nLockTime;

  // Inputs
  json vin = json::array();
  for (const auto &in : tx.vin) {
    json input;
    if (in.prevout.IsNull()) {
      input["coinbase"] = bytesToHex(in.scriptSig.data(), in.scriptSig.size());
    } else {
      input["txid"] = uint256ToHex(in.prevout.hash);
      input["vout"] = in.prevout.n;
      input["scriptSig"] = {{"asm", in.scriptSig.ToString()},
                            {"hex", bytesToHex(in.scriptSig.data(),
                                               in.scriptSig.size())}};
    }

    if (!in.scriptWitness.IsNull()) {
      json witness = json::array();
      for (const auto &w : in.scriptWitness.stack) {
        witness.push_back(bytesToHex(w.data(), w.size()));
      }
      input["txinwitness"] = witness;
    }

    input["sequence"] = in.nSequence;
    vin.push_back(input);
  }
  j["vin"] = vin;

  // Outputs
  json vout = json::array();
  for (size_t i = 0; i < tx.vout.size(); ++i) {
    const auto &out = tx.vout[i];
    json output;

    // Format value with 8 decimal places
    std::stringstream ss;
    ss << std::fixed << std::setprecision(8)
       << static_cast<double>(out.nValue) / 100000000.0;
    output["value"] = std::stod(ss.str());

    output["n"] = i;
    output["scriptPubKey"] = {
        {"asm", out.scriptPubKey.ToString()},
        {"hex", bytesToHex(out.scriptPubKey.data(), out.scriptPubKey.size())},
        {"type", "nonstandard"} // Type inference is complex, skipping for now
    };
    vout.push_back(output);
  }
  j["vout"] = vout;

  return j;
}

} // namespace TransactionFormatter


