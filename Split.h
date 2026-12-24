#ifndef SPLIT_H
#define SPLIT_H

#include "BTreeIndex.h"
#include <fstream>
#include <vector>

using namespace std;

// Shared low-level helpers defined in Insert.cpp
bool readNode(fstream& file, int nodeIndex, Node& node);
bool writeNode(fstream& file, int nodeIndex, const Node& node);
int countEntries(const Node& node);

// Free list helpers
bool hasEnoughFreeNodes(fstream& file, int needed);
int allocateFreeNode(fstream& file);

// Split a full leaf and propagate splits up the tree if needed.
// Return the inserted record's leaf index, or -1 on failure.
int splitAndInsert(fstream& file, int leafIndex, int key, int byteOffset,
                   const vector<int>& path);

#endif // SPLIT_H
