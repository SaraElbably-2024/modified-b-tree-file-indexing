#include "BTreeIndex.h"

#include <fstream>
#include <iostream>

using namespace std;

// Helper function to build an initialized empty node.
// All 11 integers are set to -1, except entries[0].key (the 2nd integer),
// which stores `nextEmptyNode` to link the free-node list.
static Node createEmptyNode(int nextEmptyNode) {
    Node node;
    node.status = NODE_EMPTY;

    for (int i = 0; i < MAX_KEYS_PER_NODE; i++) {
        node.entries[i].key = -1;
        node.entries[i].offset = -1;
    }

    // Store the index of the next free node in the 2nd integer of the node
    node.entries[0].key = nextEmptyNode;
    return node;
}

void CreateIndexFile(string filename, int numberOfRecords) {
    // Validate input parameters before touching the filesystem
    if (filename.empty()) {
        cerr << "Error: Filename cannot be empty." << endl;
        return;
    }

    if (numberOfRecords <= 0) {
        cerr << "Error: numberOfRecords must be greater than 0." << endl;
        return;
    }

    // Open/create the index file in binary mode (truncating any previous file)
    ofstream outFile(filename, ios::binary | ios::out | ios::trunc);
    if (!outFile.is_open()) {
        cerr << "Error: Could not open or create index file '" << filename << "'." << endl;
        return;
    }

    // Sequentially initialize and write all nodes (indices 0 through numberOfRecords - 1):
    // - Node 0: free-node list header -> points to Node 1 (or -1 if numberOfRecords == 1)
    // - Node 1: initially empty and acts as the first available node (future root) -> points to Node 2
    // - Nodes 2 .. N-2: empty nodes linked sequentially
    // - Node N-1: last empty node -> points to -1
    for (int i = 0; i < numberOfRecords; i++) {
        int nextEmpty = (i < numberOfRecords - 1) ? (i + 1) : -1;
        Node node = createEmptyNode(nextEmpty);

        outFile.write(reinterpret_cast<const char*>(&node), sizeof(Node));
        if (!outFile.good()) {
            cerr << "Error: Failed while writing node " << i
                 << " to index file '" << filename << "'." << endl;
            outFile.close();
            return;
        }
    }

    outFile.close();
}
