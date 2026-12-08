#include "BTreeIndex.h"

#include <fstream>
#include <iostream>
#include <string>

using namespace std;

static bool readNodeAt(ifstream& inFile, int nodeIndex, Node& node) {
    if (nodeIndex < 1) {
        return false;
    }

    streamoff offset = static_cast<streamoff>(nodeIndex) * sizeof(Node);
    inFile.clear();
    inFile.seekg(offset, ios::beg);
    if (!inFile.good()) {
        return false;
    }

    inFile.read(reinterpret_cast<char*>(&node), sizeof(Node));
    return inFile.gcount() == sizeof(Node);
}

int SearchARecord(string filename, int RecordID) {
    if (filename.empty()) {
        return -1;
    }

    ifstream inFile(filename, ios::binary);
    if (!inFile.is_open()) {
        return -1;
    }

    int currentNodeIndex = 1;
    Node currentNode;

    while (true) {
        if (!readNodeAt(inFile, currentNodeIndex, currentNode)) {
            inFile.close();
            return -1;
        }

        if (currentNode.status == -1) {
            inFile.close();
            return -1;
        }

        if (currentNode.status == 1) {
            bool foundChild = false;

            for (int i = 0; i < MAX_KEYS_PER_NODE; i++) {
                int key = currentNode.entries[i].key;
                int childIndex = currentNode.entries[i].offset;

                if (key == -1) {
                    break;
                }

                if (RecordID <= key) {
                    currentNodeIndex = childIndex;
                    foundChild = true;
                    break;
                }
            }

            if (!foundChild) {
                inFile.close();
                return -1;
            }
        }
        else if (currentNode.status == 0) {
            for (int i = 0; i < MAX_KEYS_PER_NODE; i++) {
                int key = currentNode.entries[i].key;
                int byteOffset = currentNode.entries[i].offset;

                if (key == -1) {
                    break;
                }

                if (key == RecordID) {
                    inFile.close();
                    return byteOffset;
                }

                if (key > RecordID) {
                    break;
                }
            }

            inFile.close();
            return -1;
        }
        else {
            inFile.close();
            return -1;
        }
    }
}