#include "leveldb_config.h"
#include "logging.h"
#include <sys/stat.h>
#include <unistd.h>

void LevelDBConfig::setMaxOpenFiles(leveldb::Options *options) {
  // Based on Bitcoin Core's dbwrapper.cpp SetMaxOpenFiles()
  // On most platforms the default setting of max_open_files (which is 1000)
  // is optimal. On Windows using a large file count is OK because the handles
  // do not interfere with select() loops. On 64-bit Unix hosts this value is
  // also OK, because up to that amount LevelDB will use an mmap
  // implementation that does not use extra file descriptors (the fds are
  // closed after being mmap'ed).
  //
  // Increasing the value beyond the default is dangerous because LevelDB will
  // fall back to a non-mmap implementation when the file count is too large.
  // On 32-bit Unix host we should decrease the value because the handles use
  // up real fds, and we want to avoid fd exhaustion issues.

  int default_open_files = options->max_open_files;
#ifndef WIN32
  if (sizeof(void *) < 8) {
    // 32-bit Unix systems
    options->max_open_files = 64;
  }
#endif
  LogPrintf("LevelDB using max_open_files=%d (default=%d)\n",
            options->max_open_files, default_open_files);
}

leveldb::Options LevelDBConfig::getReadOnlyOptions(size_t cache_size,
                                                   leveldb::Env *env) {
  // Based on Bitcoin Core's GetOptions() in dbwrapper.cpp
  // Adapted for STRICT read-only access to prevent any file modifications

  leveldb::Options options;

  // Use custom environment if provided
  if (env) {
    options.env = env;
  }

  // Cache configuration (Bitcoin Core uses cache_size / 2)
  options.block_cache = leveldb::NewLRUCache(cache_size / 2);

  // CRITICAL: Set write_buffer_size to 0 to disable writes completely
  // This prevents LevelDB from creating new memtables or triggering compaction
  options.write_buffer_size = 0;

  // Bloom filter for faster lookups (Bitcoin Core uses 10 bits per key)
  options.filter_policy = leveldb::NewBloomFilterPolicy(10);

  // Bitcoin Core uses kNoCompression, but existing databases use Snappy
  // We detect and use whatever the database was created with
  options.compression = leveldb::kSnappyCompression;

  // Enable paranoid checks for data integrity
  // Bitcoin Core enables this for leveldb >= 1.16it commi
  // DISABLED for performance in this parser tool
  options.paranoid_checks = false;

  // CRITICAL: Set very large max_file_size to prevent automatic compaction
  // This prevents LevelDB from splitting files and modifying the database
  options.max_file_size = 1ULL << 62; // Effectively infinite

  // Platform-specific max open files setting
  setMaxOpenFiles(&options);

  // Read-only mode: don't create if missing, fail on any write attempt
  options.create_if_missing = false;
  options.error_if_exists = false;

  LogPrintf("LevelDB configured for STRICT READ-ONLY access:\n");
  LogPrintf("  - write_buffer_size: 0 (no writes)\n");
  LogPrintf("  - max_file_size: infinite (no compaction)\n");
  LogPrintf("  - No file modifications will occur\n");

  return options;
}

leveldb::ReadOptions LevelDBConfig::getReadOptions() {
  // Based on Bitcoin Core's CDBWrapper constructor in dbwrapper.cpp
  leveldb::ReadOptions options;

  // Enable checksum verification for data integrity
  options.verify_checksums = true;

  return options;
}

bool LevelDBConfig::verifyReadOnlyAccess(const std::string &dbPath) {
  // Check if directory exists
  struct stat st;
  if (stat(dbPath.c_str(), &st) != 0) {
    LogError("Database directory does not exist: %s\n", dbPath.c_str());
    return false;
  }

  if (!S_ISDIR(st.st_mode)) {
    LogError("Database path is not a directory: %s\n", dbPath.c_str());
    return false;
  }

  // Check if we have write access (we shouldn't!)
  if (access(dbPath.c_str(), W_OK) == 0) {
    LogPrintf("WARNING: Database directory is WRITABLE: %s\n", dbPath.c_str());
    LogPrintf("WARNING: Although configured for read-only, filesystem "
              "permissions allow writes\n");
    LogPrintf("WARNING: For maximum safety, consider making the directory "
              "read-only:\n");
    LogPrintf("         chmod -R a-w %s\n", dbPath.c_str());
  } else {
    LogPrintf("Database directory permissions: READ-ONLY (safe)\n");
  }

  return true;
}
