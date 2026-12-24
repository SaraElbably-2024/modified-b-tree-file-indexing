#include "BTreeIndex.h"
#include <fstream>
#include <iomanip>
#include <iostream>
#include <vector>
#include <algorithm>

using namespace std;

void DisplayIndexFileContent(string filename) {
    ifstream in(filename, ios::binary);
    if (!in) {
        cerr << "[ERROR] Cannot open " << filename << '\n';
        return;
    }

    vector<Node> nodes;
    Node node;

    while (in.read(reinterpret_cast<char*>(&node), sizeof(Node))) {
        nodes.push_back(node);
    }

    if (nodes.empty() || in.gcount() != 0 || in.bad()) {
        cerr << "[ERROR] Empty or invalid index file.\n";
        return;
    }

    int columnWidth = 5;
    int freeCount = 0;
    int leaves = 0;
    int internal = 0;

    // Count node types and determine the column width.
    for (size_t i = 0; i < nodes.size(); ++i) {
        const Node& n = nodes[i];
        if (i != 0) {
            freeCount += n.status == NODE_EMPTY;
            leaves += n.status == NODE_LEAF;
            internal += n.status == NODE_NON_LEAF;
        }
        for (const auto& e : n.entries) {
            columnWidth = max(columnWidth, int(to_string(e.key).size()) + 1);
            columnWidth = max(columnWidth, int(to_string(e.offset).size()) + 1);
        }
    }
    int nodeWidth = max(4, int(to_string(nodes.size() - 1).size()));
    string rule(nodeWidth + 3 + 8 + 3 + 5 + 3 + 2 * MAX_KEYS_PER_NODE * columnWidth, '-');
    cout << "\nINDEX CONTENT | " << filename << '\n'
         << "Nodes: " << nodes.size() << "  |  Leaf: " << leaves
         << "  |  Internal: " << internal << "  |  Free: " << freeCount << '\n'
         << "Next free: " << nodes[0].entries[0].key << "  |  Root: 1\n\n";

    // Print the table header.
    cout << rule << '\n' << right << setw(nodeWidth) << "Node" << " | "
         << left << setw(8) << "Type" << " | " << right << setw(5) << "Flag" << " | ";
    for (int i = 1; i <= MAX_KEYS_PER_NODE; ++i) {
        cout << setw(columnWidth) << ("K" + to_string(i))
             << setw(columnWidth) << ("R" + to_string(i));
    }
    cout << '\n' << rule << '\n';

    // Display one node per row.
    for (size_t i = 0; i < nodes.size(); ++i) {
        const Node& n = nodes[i];
        string type = "Unknown";

        if (i == 0) {
            type = "Header";
        } else if (n.status == NODE_EMPTY) {
            type = "Free";
        } else if (n.status == NODE_LEAF) {
            type = "Leaf";
        } else if (n.status == NODE_NON_LEAF) {
            type = "Internal";
        }

        cout << right << setw(nodeWidth) << i << " | " << left << setw(8) << type
             << " | " << right << setw(5) << n.status << " | ";
        for (const auto& entry : n.entries) {
            cout << setw(columnWidth) << entry.key
                 << setw(columnWidth) << entry.offset;
        }
        cout << '\n';
    }

    cout << rule << "\nK = Key; R = Byte offset (leaf) / Child index (internal).\n"
         << "For Header/Free nodes, K1 is the next free node. -1 = unused.\n";
}
