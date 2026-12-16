#include "BTreeIndex.h"
#include "Redistribute.h"
#include "Split.h"
#include <fstream>
#include <string>
#include <vector>
using namespace std;

bool readNode(fstream& file, int nodeIndex, Node& node) {
    file.seekg(static_cast<streamoff>(nodeIndex) * sizeof(Node), ios::beg);
    file.read(reinterpret_cast<char*>(&node), sizeof(Node));
    return file.good();
}
bool writeNode(fstream& file, int nodeIndex, const Node& node) {
    file.seekp(static_cast<streamoff>(nodeIndex) * sizeof(Node), ios::beg);
    file.write(reinterpret_cast<const char*>(&node), sizeof(Node));
    file.flush();
    return file.good();
}

int countEntries(const Node& node) {
    int count = 0;
    while (count < MAX_KEYS_PER_NODE && node.entries[count].key != -1) {
        count++;
    }
    return count;
}

int InsertNewRecordAtIndex(string filename, int Key, int ByteOffset) {
    if (Key == -1) {
        return -1;
    }
    fstream file(filename, ios::binary | ios::in | ios::out);
    if (!file.is_open()) {
        return -1;
    }
    int nodeIndex = 1; 
    Node node;
    if (!readNode(file, nodeIndex, node)) {
        return -1;
    }
    if (node.status == NODE_EMPTY) {
        Node header;
        if (!readNode(file, 0, header) || header.entries[0].key != 1) {
            return -1;
        }
        header.entries[0].key = node.entries[0].key;  
        node.status = NODE_LEAF;
        node.entries[0].key = -1;               
        if (!writeNode(file, 0, header)) {
            return -1;
        }
    }

    vector<int> path;
    while (node.status == NODE_NON_LEAF) {
        int count = countEntries(node);
        if (count == 0) {
            return -1;
        }
        int i = 0;
        while (i < count - 1 && Key > node.entries[i].key) {
            i++;
        }
        path.push_back(nodeIndex);
        nodeIndex = node.entries[i].offset;
        if (nodeIndex < 1 || !readNode(file, nodeIndex, node)) {
            return -1;
        }
    }
    if (node.status != NODE_LEAF) {
        return -1;
    }

    int count = countEntries(node);
    if (count == MAX_KEYS_PER_NODE) {
        // Member 5: attempt sibling redistribution before splitting
        int redistributedNode = redistributeAndInsert(file, nodeIndex, Key, ByteOffset, path);
        if (redistributedNode != -1) {
            return redistributedNode;
        }
        return splitAndInsert(file, nodeIndex, Key, ByteOffset, path);
    }
    int pos = count;
    while (pos > 0 && node.entries[pos - 1].key > Key) {
        node.entries[pos] = node.entries[pos - 1];
        pos--;
    }
    node.entries[pos].key = Key;
    node.entries[pos].offset = ByteOffset;

    if (!writeNode(file, nodeIndex, node)) {
        return -1;
    }
    for (int parentIndex : path) {
        Node parent;
        if (!readNode(file, parentIndex, parent)) {
            return -1;
        }

        int last = countEntries(parent) - 1;
        if (Key > parent.entries[last].key) {
            parent.entries[last].key = Key;
            if (!writeNode(file, parentIndex, parent)) {
                return -1;
            }
        }
    }

    return nodeIndex;
}