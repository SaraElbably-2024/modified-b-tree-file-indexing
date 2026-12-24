#ifndef BTREE_INDEX_H
#define BTREE_INDEX_H

#include <string>
using namespace std;

const int MAX_KEYS_PER_NODE = 5;

// One status and 5 key/reference pairs.
const int INTS_PER_NODE = 11;

const int NODE_EMPTY = -1;
const int NODE_LEAF = 0;
const int NODE_NON_LEAF = 1;

// Offset is a data offset in leaves and a child index otherwise.
struct NodeEntry {
    int key;
    int offset;
};

// Each node has 11 integers. Free nodes use entries[0].key
// to point to the next free node (-1 means end of list).
struct Node {
    int status;
    NodeEntry entries[MAX_KEYS_PER_NODE];
};

static_assert(sizeof(Node) == INTS_PER_NODE * sizeof(int),
              "Node must contain exactly 11 contiguous integers.");

// Initialize the file and its free list.
void CreateIndexFile(string filename, int numberOfRecords);
int SearchARecord(string filename, int RecordID);
int InsertNewRecordAtIndex(string filename, int Key, int ByteOffset);
void DisplayIndexFileContent(string filename);

#endif // BTREE_INDEX_H
