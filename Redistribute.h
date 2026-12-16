#ifndef REDISTRIBUTE_H
#define REDISTRIBUTE_H

#include "BTreeIndex.h"
#include <fstream>
#include <vector>

bool hasEnoughFreeNodes(std::fstream& file, int needed);
int allocateFreeNode(std::fstream& file);
bool releaseFreeNode(std::fstream& file, int nodeIndex);
int redistributeAndInsert(std::fstream& file, int leafIndex, int key, int byteOffset, const std::vector<int>& path);

#endif // REDISTRIBUTE_H
