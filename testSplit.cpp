#include "BTreeIndex.h"
#include "Split.h"
#include <cassert>
#include <cstdio>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <string>
#include <vector>

using namespace std;

static const string TEST_FILE = "test_split.dat";

static vector<int> readRow(const string& filename, int nodeIndex) {
    ifstream in(filename, ios::binary);
    vector<int> row(INTS_PER_NODE, -1);
    in.seekg(static_cast<streamoff>(nodeIndex) * sizeof(Node), ios::beg);
    in.read(reinterpret_cast<char*>(row.data()), sizeof(Node));
    return row;
}

static vector<int> readAllInts(const string& filename) {
    ifstream in(filename, ios::binary);
    vector<int> data;
    int value;
    while (in.read(reinterpret_cast<char*>(&value), sizeof(int))) {
        data.push_back(value);
    }
    return data;
}

static vector<int> makeRow(vector<int> values) {
    values.resize(INTS_PER_NODE, -1);
    return values;
}

static void writeRow(const string& filename, int nodeIndex, vector<int> values) {
    values.resize(INTS_PER_NODE, -1);
    fstream file(filename, ios::binary | ios::in | ios::out);
    file.seekp(static_cast<streamoff>(nodeIndex) * sizeof(Node), ios::beg);
    file.write(reinterpret_cast<const char*>(values.data()), sizeof(Node));
}

static void printAllNodes(const string& filename, int nodeCount, const string& label) {
    cout << "--- " << label << " ---" << endl;
    for (int i = 0; i < nodeCount; i++) {
        vector<int> r = readRow(filename, i);
        cout << "Node " << setw(2) << i << ":";
        for (int col = 0; col < INTS_PER_NODE; col++) {
            cout << setw(4) << r[col];
        }
        cout << endl;
    }
}

static void verifyAllSearchable(const string& filename, const vector<pair<int, int>>& records) {
    for (const auto& rec : records) {
        int foundOffset = SearchARecord(filename, rec.first);
        if (foundOffset != rec.second) {
            cerr << "Search mismatch for key " << rec.first
                 << ": expected " << rec.second << ", got " << foundOffset << endl;
            assert(foundOffset == rec.second);
        }
    }
}

int main() {
    // =========================================================================
    // Test 1: PDF Pages 1-2 - Root Leaf Split (Insert 19, 84)
    // =========================================================================
    cout << "\n=== Test 1: Root Leaf Split (PDF Page 2) ===" << endl;
    remove(TEST_FILE.c_str());
    CreateIndexFile(TEST_FILE, 10);

    vector<pair<int, int>> records = {
        {3, 12}, {7, 24}, {10, 48}, {24, 60}, {14, 72}
    };
    for (const auto& r : records) {
        assert(InsertNewRecordAtIndex(TEST_FILE, r.first, r.second) == 1);
    }
    printAllNodes(TEST_FILE, 10, "Before Insert(19, 84)");

    int insertedNode = InsertNewRecordAtIndex(TEST_FILE, 19, 84);
    records.push_back({19, 84});
    printAllNodes(TEST_FILE, 10, "After Insert(19, 84)");

    assert(insertedNode == 3);
    assert(readRow(TEST_FILE, 0) == makeRow({-1, 4}));
    assert(readRow(TEST_FILE, 1) == makeRow({1, 10, 2, 24, 3}));
    assert(readRow(TEST_FILE, 2) == makeRow({0, 3, 12, 7, 24, 10, 48}));
    assert(readRow(TEST_FILE, 3) == makeRow({0, 14, 72, 19, 84, 24, 60}));
    verifyAllSearchable(TEST_FILE, records);
    cout << "[PASS] Test 1: Root leaf split matches PDF Page 2." << endl;

    // =========================================================================
    // Test 2: PDF Pages 2-3 - Non-Root Leaf Split (Insert 2, 144)
    // =========================================================================
    cout << "\n=== Test 2: Non-Root Leaf Split (PDF Page 3) ===" << endl;
    vector<pair<int, int>> page2Adds = {
        {30, 96}, {15, 108}, {1, 120}, {5, 132}
    };
    for (const auto& r : page2Adds) {
        assert(InsertNewRecordAtIndex(TEST_FILE, r.first, r.second) != -1);
        records.push_back(r);
    }
    printAllNodes(TEST_FILE, 10, "Before Insert(2, 144)");

    insertedNode = InsertNewRecordAtIndex(TEST_FILE, 2, 144);
    records.push_back({2, 144});
    printAllNodes(TEST_FILE, 10, "After Insert(2, 144)");

    assert(insertedNode == 2);
    assert(readRow(TEST_FILE, 0) == makeRow({-1, 5}));
    assert(readRow(TEST_FILE, 1) == makeRow({1, 3, 2, 10, 4, 30, 3}));
    assert(readRow(TEST_FILE, 2) == makeRow({0, 1, 120, 2, 144, 3, 12}));
    assert(readRow(TEST_FILE, 3) == makeRow({0, 14, 72, 15, 108, 19, 84, 24, 60, 30, 96}));
    assert(readRow(TEST_FILE, 4) == makeRow({0, 5, 132, 7, 24, 10, 48}));
    verifyAllSearchable(TEST_FILE, records);
    cout << "[PASS] Test 2: Non-root leaf split matches PDF Page 3." << endl;

    // =========================================================================
    // Test 3: PDF Page 6 - Leaf Split Inserting in Middle of Parent (11, 204)
    // (Starting from exact PDF Page 5 post-redistribution state)
    // =========================================================================
    cout << "\n=== Test 3: Leaf Split Updating Middle Parent Entry (PDF Page 6) ===" << endl;
    remove(TEST_FILE.c_str());
    CreateIndexFile(TEST_FILE, 10);
    writeRow(TEST_FILE, 0, {-1, 5});
    writeRow(TEST_FILE, 1, {1, 5, 2, 10, 4, 30, 3});
    writeRow(TEST_FILE, 2, {0, 1, 120, 2, 144, 3, 12, 4, 192, 5, 132});
    writeRow(TEST_FILE, 3, {0, 14, 72, 15, 108, 19, 84, 24, 60, 30, 196});
    writeRow(TEST_FILE, 4, {0, 6, 180, 7, 24, 8, 156, 9, 168, 10, 48});

    records = {
        {1, 120}, {2, 144}, {3, 12}, {4, 192}, {5, 132},
        {6, 180}, {7, 24}, {8, 156}, {9, 168}, {10, 48},
        {14, 72}, {15, 108}, {19, 84}, {24, 60}, {30, 196}
    };
    printAllNodes(TEST_FILE, 10, "Before Insert(11, 204)");

    insertedNode = InsertNewRecordAtIndex(TEST_FILE, 11, 204);
    records.push_back({11, 204});
    printAllNodes(TEST_FILE, 10, "After Insert(11, 204)");

    assert(insertedNode == 3);
    assert(readRow(TEST_FILE, 0) == makeRow({-1, 6}));
    assert(readRow(TEST_FILE, 1) == makeRow({1, 5, 2, 10, 4, 15, 3, 30, 5}));
    assert(readRow(TEST_FILE, 3) == makeRow({0, 11, 204, 14, 72, 15, 108}));
    assert(readRow(TEST_FILE, 5) == makeRow({0, 19, 84, 24, 60, 30, 196}));
    verifyAllSearchable(TEST_FILE, records);
    cout << "[PASS] Test 3: Leaf split matches PDF Page 6." << endl;

    // =========================================================================
    // Test 4: PDF Pages 7-8 - Leaf Split Filling Parent Node 1 (Insert 16, 264)
    // =========================================================================
    cout << "\n=== Test 4: Leaf Split Filling Parent Root (PDF Page 8) ===" << endl;
    vector<pair<int, int>> page7Adds = {
        {12, 216}, {13, 228}, {17, 240}, {18, 252}
    };
    for (const auto& r : page7Adds) {
        assert(InsertNewRecordAtIndex(TEST_FILE, r.first, r.second) != -1);
        records.push_back(r);
    }
    printAllNodes(TEST_FILE, 10, "Before Insert(16, 264)");

    insertedNode = InsertNewRecordAtIndex(TEST_FILE, 16, 264);
    records.push_back({16, 264});
    printAllNodes(TEST_FILE, 10, "After Insert(16, 264)");

    assert(insertedNode == 5);
    assert(readRow(TEST_FILE, 0) == makeRow({-1, 7}));
    assert(readRow(TEST_FILE, 1) == makeRow({1, 5, 2, 10, 4, 15, 3, 18, 5, 30, 6}));
    assert(readRow(TEST_FILE, 5) == makeRow({0, 16, 264, 17, 240, 18, 252}));
    assert(readRow(TEST_FILE, 6) == makeRow({0, 19, 84, 24, 60, 30, 196}));
    verifyAllSearchable(TEST_FILE, records);
    cout << "[PASS] Test 4: Leaf split matches PDF Page 8." << endl;

    // =========================================================================
    // Test 5: PDF Page 9 - Full Parent & Root Split (Insert 0, 276) -> 3 Levels
    // =========================================================================
    cout << "\n=== Test 5: Full Parent & Root Split (PDF Page 9, 3 Levels) ===" << endl;
    printAllNodes(TEST_FILE, 10, "Before Insert(0, 276)");

    insertedNode = InsertNewRecordAtIndex(TEST_FILE, 0, 276);
    records.push_back({0, 276});
    printAllNodes(TEST_FILE, 10, "After Insert(0, 276)");

    assert(insertedNode == 2);
    assert(readRow(TEST_FILE, 0) == makeRow({-1, -1}));
    assert(readRow(TEST_FILE, 1) == makeRow({1, 10, 8, 30, 9}));
    assert(readRow(TEST_FILE, 2) == makeRow({0, 0, 276, 1, 120, 2, 144}));
    assert(readRow(TEST_FILE, 3) == makeRow({0, 11, 204, 12, 216, 13, 228, 14, 72, 15, 108}));
    assert(readRow(TEST_FILE, 4) == makeRow({0, 6, 180, 7, 24, 8, 156, 9, 168, 10, 48}));
    assert(readRow(TEST_FILE, 5) == makeRow({0, 16, 264, 17, 240, 18, 252}));
    assert(readRow(TEST_FILE, 6) == makeRow({0, 19, 84, 24, 60, 30, 196}));
    assert(readRow(TEST_FILE, 7) == makeRow({0, 3, 12, 4, 192, 5, 132}));
    assert(readRow(TEST_FILE, 8) == makeRow({1, 2, 2, 5, 7, 10, 4}));
    assert(readRow(TEST_FILE, 9) == makeRow({1, 15, 3, 18, 5, 30, 6}));
    verifyAllSearchable(TEST_FILE, records);
    cout << "[PASS] Test 5: Full parent & root split matches PDF Page 9 (all 10 nodes)." << endl;

    // =========================================================================
    // Test 6: 3-Level Leaf Redistribution with Sibling + New Max Propagation
    // =========================================================================
    cout << "\n=== Test 6: 3-Level Leaf Redistribution + New Max ===" << endl;
    remove(TEST_FILE.c_str());
    CreateIndexFile(TEST_FILE, 12);
    // Root (1) -> [(10, 2), (60, 3)]
    // Internal (3) is FULL: [(20, 5), (30, 6), (40, 7), (50, 8), (60, 9)]
    // Leaf (8) has 1 entry: [50] (space available for redistribution)
    // Leaf (9) is FULL: [52, 54, 56, 58, 60]
    // Free list: 0 -> 10 -> 11 -> -1
    writeRow(TEST_FILE, 0, {-1, 10});
    writeRow(TEST_FILE, 1, {1, 10, 2, 60, 3});
    writeRow(TEST_FILE, 2, {1, 10, 4});
    writeRow(TEST_FILE, 3, {1, 20, 5, 30, 6, 40, 7, 50, 8, 60, 9});
    writeRow(TEST_FILE, 4, {0, 10, 100});
    writeRow(TEST_FILE, 5, {0, 20, 200});
    writeRow(TEST_FILE, 6, {0, 30, 300});
    writeRow(TEST_FILE, 7, {0, 40, 400});
    writeRow(TEST_FILE, 8, {0, 50, 500});
    writeRow(TEST_FILE, 9, {0, 52, 520, 54, 540, 56, 560, 58, 580, 60, 600});

    records = {
        {10, 100}, {20, 200}, {30, 300}, {40, 400}, {50, 500},
        {52, 520}, {54, 540}, {56, 560}, {58, 580}, {60, 600}
    };
    printAllNodes(TEST_FILE, 12, "Before Insert(100, 1000)");

    insertedNode = InsertNewRecordAtIndex(TEST_FILE, 100, 1000);
    records.push_back({100, 1000});
    printAllNodes(TEST_FILE, 12, "After Insert(100, 1000)");

    // Leaf 9 redistributes with left sibling Leaf 8 (no split, Node 0 stays at 10):
    // Leaf 8 -> [50, 52, 54] (max 54), Leaf 9 -> [56, 58, 60, 100] (max 100)
    // Internal 3 updates to [(20,5), (30,6), (40,7), (54,8), (100,9)]
    // Root 1 updates to [(10,2), (100,3)]
    assert(insertedNode == 9);
    assert(readRow(TEST_FILE, 0) == makeRow({-1, 10}));
    assert(readRow(TEST_FILE, 1) == makeRow({1, 10, 2, 100, 3}));
    assert(readRow(TEST_FILE, 3) == makeRow({1, 20, 5, 30, 6, 40, 7, 54, 8, 100, 9}));
    assert(readRow(TEST_FILE, 8) == makeRow({0, 50, 500, 52, 520, 54, 540}));
    assert(readRow(TEST_FILE, 9) == makeRow({0, 56, 560, 58, 580, 60, 600, 100, 1000}));
    verifyAllSearchable(TEST_FILE, records);
    cout << "[PASS] Test 6: 3-level leaf redistribution & new max propagation." << endl;

    // =========================================================================
    // Test 7: Insufficient Free Nodes Fails Cleanly (File Untouched)
    // =========================================================================
    cout << "\n=== Test 7: Insufficient Free Nodes Fails Safely ===" << endl;
    remove(TEST_FILE.c_str());
    CreateIndexFile(TEST_FILE, 9); // Nodes 0..8: only 2 free nodes (7, 8) left after setup
    writeRow(TEST_FILE, 0, {-1, 7});
    writeRow(TEST_FILE, 1, {1, 5, 2, 10, 4, 15, 3, 18, 5, 30, 6});
    writeRow(TEST_FILE, 2, {0, 1, 120, 2, 144, 3, 12, 4, 192, 5, 132});
    writeRow(TEST_FILE, 3, {0, 11, 204, 12, 216, 13, 228, 14, 72, 15, 108});
    writeRow(TEST_FILE, 4, {0, 6, 180, 7, 24, 8, 156, 9, 168, 10, 48});
    writeRow(TEST_FILE, 5, {0, 16, 264, 17, 240, 18, 252});
    writeRow(TEST_FILE, 6, {0, 19, 84, 24, 60, 30, 196});

    vector<int> snapshotBefore = readAllInts(TEST_FILE);
    printAllNodes(TEST_FILE, 9, "Before Insert(0, 276) with only 2 free nodes (needs 3)");

    insertedNode = InsertNewRecordAtIndex(TEST_FILE, 0, 276);
    printAllNodes(TEST_FILE, 9, "After failed Insert(0, 276)");

    assert(insertedNode == -1);
    assert(readAllInts(TEST_FILE) == snapshotBefore);
    cout << "[PASS] Test 7: Insufficient free nodes returned -1 without modifying file." << endl;

    remove(TEST_FILE.c_str());
    cout << "\nAll Member 4 (Split & Root Update) tests PASSED!" << endl;
    return 0;
}
