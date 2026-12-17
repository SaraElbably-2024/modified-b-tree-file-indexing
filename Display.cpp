#include "BTreeIndex.h"

#include <fstream>
#include <iomanip>
#include <iostream>

using namespace std;

// Prints the index file, one node (11 integers) per line.
void DisplayIndexFileContent(string filename) {
    ifstream inFile(filename, ios::binary);
    if (!inFile.is_open()) {
        cerr << "Error: Could not open index file '" << filename << "'." << endl;
        return;
    }

    Node node;
    while (inFile.read(reinterpret_cast<char*>(&node), sizeof(Node))) {
        cout << setw(5) << node.status;
        for (const NodeEntry& entry : node.entries) {
            cout << setw(5) << entry.key << setw(5) << entry.offset;
        }
        cout << '\n';
    }
}
