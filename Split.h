#ifndef SPLIT_H
#define SPLIT_H

#include "BTreeIndex.h"
#include <fstream>
#include <vector>

// Shared low-level helpers defined in Insert.cpp
bool readNode(std::fstream& file, int nodeIndex, Node& node);
bool writeNode(std::fstream& file, int nodeIndex, const Node& node);
int countEntries(const Node& node);

// Free-node list interface (uses Node 0's linked list created by Member 1;
// Member 5 can later plug into or replace these if needed)
bool hasEnoughFreeNodes(std::fstream& file, int needed);
int allocateFreeNode(std::fstream& file);

// Handles inserting (key, byteOffset) into a full leaf node by splitting
// the leaf and propagating splits up to ancestors / root Node 1 as needed.
// Returns the leaf node index where (key, byteOffset) was stored, or -1 on failure.
int splitAndInsert(std::fstream& file, int leafIndex, int key, int byteOffset,
                   const std::vector<int>& path);

#endif // SPLIT_H
