#ifndef BITCOIN_SYNC_H
#define BITCOIN_SYNC_H

#include <mutex>

#define LOCK(cs) std::lock_guard<std::mutex> criticalblock(cs)
#define EXCLUSIVE_LOCKS_REQUIRED(...)
#define LOCKS_EXCLUDED(...)
#define GUARDED_BY(...)

class GlobalMutex : public std::mutex {};
using RecursiveMutex = std::recursive_mutex;

#endif // BITCOIN_SYNC_H
