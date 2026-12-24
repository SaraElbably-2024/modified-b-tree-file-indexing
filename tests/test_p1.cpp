#include "BTreeIndex.h"

#include <cassert>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

using namespace std;

// Reads an entire binary index file as raw integers and checks its layout
// against the Assignment 2 specification.
static bool verifyIndexFile(const string& filename, int expectedNodes, bool printNodes) {
    ifstream inFile(filename, ios::binary | ios::ate);
    if (!inFile.is_open()) {
        cerr << "[FAIL] Could not open '" << filename << "' for reading." << endl;
        return false;
    }

    streamsize fileSize = inFile.tellg();
    streamsize expectedBytes = static_cast<streamsize>(expectedNodes) * INTS_PER_NODE * sizeof(int);
    if (fileSize != expectedBytes) {
        cerr << "[FAIL] File '" << filename << "' size mismatch: expected "
             << expectedBytes << " bytes, got " << fileSize << " bytes." << endl;
        return false;
    }

    inFile.seekg(0, ios::beg);
    int expectedIntCount = expectedNodes * INTS_PER_NODE;
    vector<int> rawInts(expectedIntCount);
    inFile.read(reinterpret_cast<char*>(rawInts.data()), expectedBytes);
    if (!inFile.good()) {
        cerr << "[FAIL] Failed reading " << expectedIntCount << " integers from '"
             << filename << "'." << endl;
        return false;
    }
    inFile.close();

    // Verify every integer in every node
    for (int nodeIdx = 0; nodeIdx < expectedNodes; nodeIdx++) {
        int base = nodeIdx * INTS_PER_NODE;
        int expectedNext = (nodeIdx < expectedNodes - 1) ? (nodeIdx + 1) : -1;

        if (printNodes) {
            cout << "Node " << nodeIdx << ":";
            for (int col = 0; col < INTS_PER_NODE; col++) {
                cout << " " << rawInts[base + col];
            }
            cout << endl;
        }

        // Integer 0: must be -1 (empty)
        if (rawInts[base + 0] != -1) {
            cerr << "[FAIL] Node " << nodeIdx << " col 0 expected -1, got "
                 << rawInts[base + 0] << endl;
            return false;
        }

        // Integer 1: must point to next free node (or -1 for the last node)
        if (rawInts[base + 1] != expectedNext) {
            cerr << "[FAIL] Node " << nodeIdx << " col 1 expected " << expectedNext
                 << ", got " << rawInts[base + 1] << endl;
            return false;
        }

        // Integers 2..10: must all be -1
        for (int col = 2; col < INTS_PER_NODE; col++) {
            if (rawInts[base + col] != -1) {
                cerr << "[FAIL] Node " << nodeIdx << " col " << col
                     << " expected -1, got " << rawInts[base + col] << endl;
                return false;
            }
        }
    }

    return true;
}

static bool fileExists(const string& filename) {
    ifstream f(filename, ios::binary);
    return f.good();
}

int main() {
    cout << "=== Running P1 (CreateIndexFile) Verification Tests ===" << endl;

    // 1. Primary test: CreateIndexFile("index.dat", 10) matching Assignment 2.pdf
    const string mainFile = "index.dat";
    remove(mainFile.c_str());
    CreateIndexFile(mainFile, 10);

    cout << "\n--- Test 1: index.dat with 10 nodes (110 integers) ---" << endl;
    if (!verifyIndexFile(mainFile, 10, true)) {
        return 1;
    }
    cout << "[PASS] Test 1: Verified 10 nodes (110 integers) match Assignment 2.pdf layout." << endl;

    // 2. Additional valid node counts
    cout << "\n--- Test 2: Additional valid node counts (5, 2, 1) ---" << endl;
    const string file5 = "test_5.dat";
    remove(file5.c_str());
    CreateIndexFile(file5, 5);
    if (!verifyIndexFile(file5, 5, false)) {
        return 1;
    }
    cout << "[PASS] numberOfRecords = 5 verified (55 integers)." << endl;

    const string file2 = "test_2.dat";
    remove(file2.c_str());
    CreateIndexFile(file2, 2);
    if (!verifyIndexFile(file2, 2, false)) {
        return 1;
    }
    cout << "[PASS] numberOfRecords = 2 verified (22 integers)." << endl;

    const string file1 = "test_1.dat";
    remove(file1.c_str());
    CreateIndexFile(file1, 1);
    if (!verifyIndexFile(file1, 1, false)) {
        return 1;
    }
    cout << "[PASS] numberOfRecords = 1 verified (11 integers, Node 0 -> -1)." << endl;

    // 3. Overwrite / truncation check (overwrite 10-node file with 3 nodes)
    cout << "\n--- Test 3: Truncate/overwrite existing file (10 -> 3 nodes) ---" << endl;
    CreateIndexFile(mainFile, 3);
    if (!verifyIndexFile(mainFile, 3, false)) {
        return 1;
    }
    cout << "[PASS] Re-creating existing file truncated cleanly to 3 nodes (33 integers)." << endl;

    // 4. Edge cases & error handling
    cout << "\n--- Test 4: Invalid inputs & file creation error handling ---" << endl;
    const string badCountFile0 = "test_zero.dat";
    const string badCountFileNeg = "test_neg.dat";
    remove(badCountFile0.c_str());
    remove(badCountFileNeg.c_str());

    CreateIndexFile(badCountFile0, 0);
    if (fileExists(badCountFile0)) {
        cerr << "[FAIL] numberOfRecords = 0 should not create a file." << endl;
        return 1;
    }
    cout << "[PASS] numberOfRecords = 0 rejected safely." << endl;

    CreateIndexFile(badCountFileNeg, -5);
    if (fileExists(badCountFileNeg)) {
        cerr << "[FAIL] Negative numberOfRecords should not create a file." << endl;
        return 1;
    }
    cout << "[PASS] numberOfRecords = -5 rejected safely." << endl;

    CreateIndexFile("", 10);
    cout << "[PASS] Empty filename handled safely without crash." << endl;

    CreateIndexFile("nonexistent_dir_p1_test/index.dat", 10);
    cout << "[PASS] Invalid directory path handled safely without crash." << endl;

    // Clean up temporary test files
    remove(mainFile.c_str());
    remove(file5.c_str());
    remove(file2.c_str());
    remove(file1.c_str());

    cout << "\nAll P1 tests PASSED." << endl;
    return 0;
}
