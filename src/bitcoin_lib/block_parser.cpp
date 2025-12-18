#include "block_parser.h"
#include "block_index_db.h"
#include <sstream>
#include <iomanip>
#include <cmath>
#include <iostream>
#include <nlohmann/json.hpp>

using json = nlohmann::json;

// Helper function to convert bytes to hex string
std::string bytesToHex(const uint8_t* data, size_t len)
{
    std::stringstream ss;
    ss << std::hex << std::setfill('0');
    for (size_t i = 0; i < len; ++i)
    {
        ss << std::setw(2) << static_cast<int>(data[i]);
    }
    return ss.str();
}

// Helper to reverse byte order (for hashes)
std::string reverseHex(const std::string& hex)
{
    std::string result;
    for (int i = hex.length() - 2; i >= 0; i -= 2)
    {
        result += hex.substr(i, 2);
    }
    return result;
}

// Calculate difficulty from bits
double calculateDifficulty(uint32_t bits)
{
    uint32_t mantissa = bits & 0x00ffffff;
    uint8_t exponent = (bits >> 24) & 0xff;

    double target = mantissa * pow(256.0, exponent - 3);
    double max_target = pow(2, 224) - 1; // Bitcoin's max target

    return max_target / target;
}

// Convert timestamp to date string
std::string timestampToDate(uint32_t timestamp)
{
    time_t time = timestamp;
    char buffer[30];
    struct tm* tm_info = gmtime(&time);
    strftime(buffer, 30, "%Y-%m-%d %H:%M:%S UTC", tm_info);
    return std::string(buffer);
}

std::string BlockInfo::toJSON() const
{
    json j;
    
    j["hash"] = hash;
    j["version"] = version;
    j["previous_block_hash"] = previous_block_hash;
    j["merkle_root"] = merkle_root;
    j["timestamp"] = timestamp;
    j["time"] = time;
    j["date"] = date;
    
    // Format bits as hex string
    std::stringstream ss;
    ss << std::hex << bits;
    j["bits"] = ss.str();
    
    j["nonce"] = nonce;
    j["height"] = height;
    j["difficulty"] = difficulty;
    j["chainwork"] = chainwork;
    j["transaction_count"] = transaction_count;
    j["total_fees"] = total_fees;
    j["total_reward"] = total_reward;
    j["mint_reward"] = mint_reward;
    j["coinbase"] = coinbase;
    j["size"] = size;
    j["stripped_size"] = stripped_size;
    j["weight"] = weight;
    
    return j.dump(2);  // Pretty print with 2-space indentation
}

// Implementation class
class BlockParser::Impl
{
public:
    std::unique_ptr<BlockIndexDB> blockIndexDB;
    std::string dataDirectory;
};

BlockParser::BlockParser() : pImpl(std::make_unique<Impl>())
{
}

BlockParser::~BlockParser() = default;

bool BlockParser::initialize(const std::string& dataDir)
{
    pImpl->dataDirectory = dataDir;
    return true;
}

bool BlockParser::initializeBlockIndex(const std::string& dataDir)
{
    pImpl->blockIndexDB = std::make_unique<BlockIndexDB>();
    return pImpl->blockIndexDB->open(dataDir);
}

bool BlockParser::readBlockByHeight(uint32_t /*height*/, BlockInfo& /*info*/)
{
    // This would need implementation to read from block index
    return false;
}
