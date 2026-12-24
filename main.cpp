#include "BTreeIndex.h"
#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
using namespace std;

static bool readInt(const string& prompt, int& value) {
    string line;
    while (cout << prompt && getline(cin, line)) {
        istringstream input(line);
        char extra;
        if (input >> value && !(input >> extra)) return true;
        cout << "[!] Enter a valid integer.\n";
    }
    return false;
}

int main() {
    const string filename = "index.dat";
    cout << "==========================================\n"
         << "        MODIFIED B-TREE INDEX\n"
         << "        File Management | Assignment 2\n"
         << "==========================================\n"
         << "Index file: " << filename << '\n';
    while (true) {
        cout << "\n-------------- MAIN MENU -----------------\n"
             << "  1. Create index file\n  2. Insert record\n"
             << "  3. Search record\n  4. Display index\n  0. Exit\n"
             << "------------------------------------------\n";
        int choice, key, offset, count;
        if (!readInt("Select option: ", choice) || choice == 0) break;
        switch (choice) {
        case 1: {
            cout << "\nCREATE INDEX\n";
            if (!readInt("Number of nodes (including header): ", count)) return 0;
            if (count < 2) { cout << "[!] At least 2 nodes are needed for a usable index.\n"; break; }
            if (ifstream(filename, ios::binary)) {
                cout << "Existing index will be overwritten. Continue? (y/N): ";
                string answer;
                if (!getline(cin, answer)) return 0;
                if (answer != "y" && answer != "Y") { cout << "Cancelled.\n"; break; }
            }
            CreateIndexFile(filename, count);
            DisplayIndexFileContent(filename);
            break;
        }
        case 2: {
            cout << "\nINSERT RECORD\n";
            if (!readInt("Record key: ", key) || !readInt("Byte offset: ", offset)) return 0;
            if (key < 0 || offset < 0) { cout << "[!] Key and offset must be non-negative.\n"; break; }
            if (SearchARecord(filename, key) != -1) { cout << "[!] Key already exists.\n"; break; }
            int result = InsertNewRecordAtIndex(filename, key, offset);
            if (result == -1) cout << "[FAILED] Cannot insert (no space or invalid index).\n";
            else cout << "[OK] Key " << key << " inserted in node " << result << ".\n";
            break;
        }
        case 3:
            cout << "\nSEARCH RECORD\n";
            if (!readInt("Record key: ", key)) return 0;
            if ((offset = SearchARecord(filename, key)) == -1) cout << "[NOT FOUND] Key " << key << ".\n";
            else cout << "[FOUND] Key " << key << " | Byte offset: " << offset << '\n';
            break;
        case 4: DisplayIndexFileContent(filename); break;
        default: cout << "[!] Choose an option from 0 to 4.\n";
        }
    }
    cout << "\nSession ended.\n";
    return 0;
}
