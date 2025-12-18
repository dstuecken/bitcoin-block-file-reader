#include "verifyindex_command.h"
#include "../bitcoin_lib/index_manager.h"
#include "../bitcoin_lib/logging.h"
#include <unordered_map>

VerifyIndexCommand::VerifyIndexCommand(std::string dataDir)
    : m_dataDir(std::move(dataDir)) {}

void VerifyIndexCommand::Execute(const std::vector<std::string> &args) {
  LogPrintf("Verifying block index consistency...\n");

  auto &indexDB = IndexManager::getInstance().getBlockIndexDB();

  std::unordered_map<std::string, CDiskBlockIndex> indices;
  if (!indexDB.loadAllBlockIndices(indices)) {
    LogError("Failed to load block indices\n");
    return;
  }

  LogPrintf("Loaded %zu block index entries. Checking chain continuity...\n",
            indices.size());

  // 1. Find the chain tip (highest height)
  // We need to iterate to find the entry with the highest height
  // Note: In a split chain scenario, this simple logic picks the highest block
  // regardless of work, but for a basic continuity check it's a good start.

  CDiskBlockIndex *pTip = nullptr;
  std::string tipHash;

  for (auto &pair : indices) {
    if (!pTip || pair.second.nHeight > pTip->nHeight) {
      pTip = &pair.second;
      tipHash = pair.first;
    }
  }

  if (!pTip) {
    LogError("No blocks found in index.\n");
    return;
  }

  LogPrintf("Chain tip found: Height %d, Hash %s\n", pTip->nHeight,
            tipHash.c_str());

  // 2. Walk backwards to genesis
  // We use a map to quickly look up by hash (which we already have in
  // 'indices')

  CDiskBlockIndex *pCurrent = pTip;
  std::string currentHash = tipHash;
  int expectedHeight = pTip->nHeight;

  while (pCurrent->nHeight > 0) {
    // Check height continuity
    if (pCurrent->nHeight != expectedHeight) {
      LogError("Height mismatch at hash %s. Expected %d, got %d\n",
               currentHash.c_str(), expectedHeight, pCurrent->nHeight);
      return;
    }

    // Find parent
    if (pCurrent->hashPrev.IsNull()) {
      LogError("Block at height %d (%s) has null previous hash but is not "
               "genesis.\n",
               pCurrent->nHeight, currentHash.c_str());
      return;
    }

    std::string prevHashHex = pCurrent->hashPrev.ToString();
    auto it = indices.find(prevHashHex);

    if (it == indices.end()) {
      LogError("Block index is non-contiguous, index of height %d missing "
               "(Parent of %s)\n",
               expectedHeight - 1, currentHash.c_str());
      return;
    }

    // Move to parent
    pCurrent = &it->second;
    currentHash = prevHashHex;
    expectedHeight--;
  }

  // Check genesis
  if (pCurrent->nHeight != 0) {
    LogError("Failed to reach genesis block. Stopped at height %d\n",
             pCurrent->nHeight);
    return;
  }

  LogPrintf("Verification passed! Chain is contiguous from height 0 to %d.\n",
            pTip->nHeight);
}
