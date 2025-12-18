#ifndef LEVELDB_CONFIG_H
#define LEVELDB_CONFIG_H

#include <leveldb/cache.h>
#include <leveldb/filter_policy.h>
#include <leveldb/options.h>
#include <memory>
#include <string>

/**
 * Shared LevelDB configuration utility
 * Uses the same settings as Bitcoin Core for compatibility and safety
 * Optimized for read-only access to Bitcoin Core databases
 */
class LevelDBConfig {
public:
  /**
   * Get read-only options for opening Bitcoin Core databases
   * Based on Bitcoin Core's dbwrapper.cpp settings
   *
   * @param cache_size Cache size in bytes (default: 8 MiB for block index, 2
   * MiB for txindex)
   * @param env Optional custom environment (e.g. for caching)
   * @return Configured leveldb::Options for read-only access
   */
  static leveldb::Options getReadOnlyOptions(size_t cache_size = 8 << 20,
                                             leveldb::Env *env = nullptr);

  /**
   * Get read options with checksums enabled
   * Matches Bitcoin Core's read settings for data integrity
   */
  static leveldb::ReadOptions getReadOptions();

  /**
   * Verify that a database directory exists and is accessible
   * Warns if the directory appears to be writable (safety check)
   *
   * @param dbPath Path to the database directory
   * @return true if the directory exists and can be opened
   */
  static bool verifyReadOnlyAccess(const std::string &dbPath);

private:
  /**
   * Set max_open_files based on platform
   * Follows Bitcoin Core's SetMaxOpenFiles logic from dbwrapper.cpp
   */
  static void setMaxOpenFiles(leveldb::Options *options);
};

#endif // LEVELDB_CONFIG_H
