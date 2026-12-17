#ifndef BTREE_INDEX_H
#define BTREE_INDEX_H

#include <string>
using namespace std;

// Number of (Key, Offset/ChildPointer) pairs stored in each node
const int MAX_KEYS_PER_NODE = 5;

// Total number of integers per fixed-size node (1 status + 5 * 2 entry ints)
const int INTS_PER_NODE = 11;

// Node status values (stored in Node::status, the first integer of each node)
const int NODE_EMPTY = -1;
const int NODE_LEAF = 0;
const int NODE_NON_LEAF = 1;

// Represents a single (Key, ByteOffset / ChildNodeIndex) pair in a node
struct NodeEntry {
    int key;
    int offset;
};

// Fixed-size node on disk containing exactly 11 integers:
// - Integer 0: status (-1 = empty, 0 = leaf, 1 = non-leaf)
// - Integers 1..10: 5 pairs of (key, offset)
//   Note: When status == NODE_EMPTY (-1), entries[0].key (the 2nd integer)
//   stores the index of the next available empty node in the free list (-1 if none).
struct Node {
    int status;
    NodeEntry entries[MAX_KEYS_PER_NODE];
};

// Compile-time check to guarantee the node occupies exactly 11 integers on disk
static_assert(sizeof(Node) == INTS_PER_NODE * sizeof(int),
              "Node must contain exactly 11 contiguous integers.");

// P1 – File Creation & Initialization:
// Creates a binary index file with `numberOfRecords` fixed-size empty nodes.
// Node 0 acts as the free-node list header pointing to Node 1,
// Node 1..N-2 point to the next empty node, and Node N-1 points to -1.
void CreateIndexFile(string filename, int numberOfRecords);

int SearchARecord(string filename, int RecordID);
int InsertNewRecordAtIndex(string filename, int Key, int ByteOffset);
void DisplayIndexFileContent(string filename);

#endif // BTREE_INDEX_H
