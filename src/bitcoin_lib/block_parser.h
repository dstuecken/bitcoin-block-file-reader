#ifndef BLOCK_PARSER_H
#define BLOCK_PARSER_H

#include <string>
#include <vector>
#include <memory>
#include <cstdint>

// Forward declarations
namespace leveldb
{
    class DB;
}

class BlockIndexDB;

struct BlockInfo
{
    // Block header fields
    uint32_t version;
    std::string hash;
    std::string previous_block_hash;
    std::string merkle_root;
    uint32_t timestamp;
    uint32_t time; // Same as timestamp for compatibility
    uint32_t bits;
    uint32_t nonce;

    // Additional block fields
    uint32_t height;
    std::string date; // Human readable date
    std::string chainwork;
    double difficulty;

    // Transaction info
    uint64_t transaction_count;
    double total_fees;
    double total_reward;
    double mint_reward;
    std::string coinbase;

    // Size info
    uint64_t size;
    uint64_t stripped_size;
    uint64_t weight;

    // Convert to JSON string
    std::string toJSON() const;
};

class BlockParser
{
public:
    BlockParser();
    ~BlockParser();

    // Initialize with Bitcoin data directory
    bool initialize(const std::string& dataDir);

    // Initialize block index database for height lookup
    bool initializeBlockIndex(const std::string& dataDir);

    // Read block by height
    bool readBlockByHeight(uint32_t height, BlockInfo& info);

private:
    class Impl;
    std::unique_ptr<Impl> pImpl;
};

#endif // BLOCK_PARSER_H