#include "BTreeIndex.h"

#include <fstream>
#include <iostream>

using namespace std;

// Empty nodes store the next free index in entries[0].key.
static Node createEmptyNode(int nextEmptyNode) {
    Node node;
    node.status = NODE_EMPTY;

    for (int i = 0; i < MAX_KEYS_PER_NODE; i++) {
        node.entries[i].key = -1;
        node.entries[i].offset = -1;
    }

    node.entries[0].key = nextEmptyNode;
    return node;
}

void CreateIndexFile(string filename, int numberOfRecords) {
    if (filename.empty()) {
        cerr << "Error: Filename cannot be empty." << endl;
        return;
    }

    if (numberOfRecords <= 0) {
        cerr << "Error: numberOfRecords must be greater than 0." << endl;
        return;
    }

    ofstream outFile(filename, ios::binary | ios::out | ios::trunc);
    if (!outFile.is_open()) {
        cerr << "Error: Could not open or create index file '" << filename << "'." << endl;
        return;
    }

    // Link all free nodes, starting with the header at node 0.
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
