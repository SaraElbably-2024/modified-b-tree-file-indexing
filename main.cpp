#include "BTreeIndex.h"

#include <iostream>
#include <limits>
#include <string>

using namespace std;

// Reads an integer, asking again on invalid input. Returns false at end of input.
static bool readInt(const string& prompt, int& value) {
    while (true) {
        cout << prompt;
        if (cin >> value) {
            return true;
        }
        if (cin.eof()) {
            return false;
        }
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        cout << "Please enter a number.\n";
    }
}

int main() {
    const string filename = "index.dat";
    int choice;

    while (true) {
        cout << "\n1) Create index file\n2) Insert\n3) Search\n4) Display\n0) Exit\n";
        if (!readInt("Choice: ", choice) || choice == 0) {
            break;
        }

        int key, offset, count;
        if (choice == 1) {
            if (!readInt("Number of records: ", count)) break;
            CreateIndexFile(filename, count);
        } else if (choice == 2) {
            if (!readInt("Key: ", key) || !readInt("Byte offset: ", offset)) break;
            int node = InsertNewRecordAtIndex(filename, key, offset);
            if (node == -1) {
                cout << "Insertion failed.\n";
            } else {
                cout << "Inserted in node " << node << ".\n";
            }
        } else if (choice == 3) {
            if (!readInt("Key: ", key)) break;
            int found = SearchARecord(filename, key);
            if (found == -1) {
                cout << "Record not found.\n";
            } else {
                cout << "Byte offset: " << found << "\n";
            }
        } else if (choice == 4) {
            DisplayIndexFileContent(filename);
        } else {
            cout << "Invalid choice.\n";
        }
    }
    return 0;
}
