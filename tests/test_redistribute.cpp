#include "BTreeIndex.h"
#include "Redistribute.h"
#include "Split.h"

#include <cassert>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <set>
#include <string>
#include <vector>

using namespace std;

static const string TEST_FILE = "test_member5.dat";

static vector<int> readRow(const string& filename, int nodeIndex) {
    ifstream in(filename, ios::binary);
    vector<int> row(INTS_PER_NODE, -1);
    in.seekg(static_cast<streamoff>(nodeIndex) * sizeof(Node), ios::beg);
    in.read(reinterpret_cast<char*>(row.data()), sizeof(Node));
    return row;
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
    file.flush();
}

static void verifyAllSearchable(const string& filename, const vector<pair<int, int>>& records) {
    for (const auto& rec : records) {
        int found = SearchARecord(filename, rec.first);
        if (found != rec.second) {
            cerr << "Search mismatch for key " << rec.first
                 << ": expected " << rec.second << ", got " << found << endl;
            assert(found == rec.second);
        }
    }
}

static void verifyBinaryConsistency(const string& filename, int expectedNodes) {
    fstream file(filename, ios::binary | ios::in | ios::out);
    assert(file.is_open());

    set<int> freeSet;
    Node cur;
    assert(readNode(file, 0, cur));
    assert(cur.status == NODE_EMPTY);
    int idx = cur.entries[0].key;
    while (idx != -1) {
        assert(idx >= 1 && idx < expectedNodes);
        assert(freeSet.insert(idx).second);
        assert(readNode(file, idx, cur));
        assert(cur.status == NODE_EMPTY);
        idx = cur.entries[0].key;
    }

    set<int> treeSet;
    Node root;
    assert(readNode(file, 1, root));
    if (root.status != NODE_EMPTY) {
        vector<int> stack = {1};
        while (!stack.empty()) {
            int nIdx = stack.back();
            stack.pop_back();
            assert(nIdx >= 1 && nIdx < expectedNodes);
            assert(treeSet.insert(nIdx).second);
            assert(freeSet.find(nIdx) == freeSet.end());

            Node n;
            assert(readNode(file, nIdx, n));
            assert(n.status == NODE_LEAF || n.status == NODE_NON_LEAF);
            int cnt = countEntries(n);
            for (int i = 0; i < cnt; i++) {
                if (i > 0) {
                    assert(n.entries[i - 1].key <= n.entries[i].key);
                }
                if (n.status == NODE_NON_LEAF) {
                    stack.push_back(n.entries[i].offset);
                }
            }
        }
    }

    assert(static_cast<int>(freeSet.size() + treeSet.size()) == expectedNodes - 1);
}

int main() {
    // =========================================================================
    // Test 1: Assignment 2.pdf Pages 1-9 Sequence (Redistribution + Splits)
    // =========================================================================
    cout << "=== Test 1: Full Assignment 2.pdf Pages 1-9 Sequence ===" << endl;
    remove(TEST_FILE.c_str());
    CreateIndexFile(TEST_FILE, 10);

    vector<pair<int, int>> allRecords = {
        {3, 12}, {7, 24}, {10, 48}, {24, 60}, {14, 72},
        {19, 84}, {30, 96}, {15, 108}, {1, 120}, {5, 132},
        {2, 144}, {8, 156}, {9, 168}
    };
    for (const auto& r : allRecords) {
        assert(InsertNewRecordAtIndex(TEST_FILE, r.first, r.second) != -1);
    }

    // Insert (6, 180) -> redistributes with Left Sibling (Node 2)
    int res = InsertNewRecordAtIndex(TEST_FILE, 6, 180);
    allRecords.push_back({6, 180});
    assert(res == 4);
    assert(readRow(TEST_FILE, 0) == makeRow({-1, 5}));
    assert(readRow(TEST_FILE, 1) == makeRow({1, 5, 2, 10, 4, 30, 3}));
    assert(readRow(TEST_FILE, 2) == makeRow({0, 1, 120, 2, 144, 3, 12, 5, 132}));
    assert(readRow(TEST_FILE, 4) == makeRow({0, 6, 180, 7, 24, 8, 156, 9, 168, 10, 48}));
    verifyAllSearchable(TEST_FILE, allRecords);
    verifyBinaryConsistency(TEST_FILE, 10);

    vector<pair<int, int>> restPdf = {
        {4, 192}, {11, 204}, {12, 216}, {13, 228},
        {17, 240}, {18, 252}, {16, 264}, {0, 276}
    };
    for (const auto& r : restPdf) {
        assert(InsertNewRecordAtIndex(TEST_FILE, r.first, r.second) != -1);
        allRecords.push_back(r);
    }
    assert(readRow(TEST_FILE, 0) == makeRow({-1, -1}));
    assert(readRow(TEST_FILE, 1) == makeRow({1, 10, 8, 30, 9}));
    verifyAllSearchable(TEST_FILE, allRecords);
    verifyBinaryConsistency(TEST_FILE, 10);
    cout << "[PASS] Test 1: PDF Pages 1-9 end-to-end passed." << endl;

    // =========================================================================
    // Test 2: Left Sibling Redistribution (New Key Moves Left)
    // =========================================================================
    cout << "\n=== Test 2: Left Sibling Redistribution (New Key Moves Left) ===" << endl;
    remove(TEST_FILE.c_str());
    CreateIndexFile(TEST_FILE, 6);
    writeRow(TEST_FILE, 0, {-1, 4});
    writeRow(TEST_FILE, 1, {1, 3, 2, 10, 3});
    writeRow(TEST_FILE, 2, {0, 1, 100, 3, 300});
    writeRow(TEST_FILE, 3, {0, 5, 500, 6, 600, 7, 700, 8, 800, 10, 1000});

    res = InsertNewRecordAtIndex(TEST_FILE, 4, 400);
    assert(res == 2);
    assert(readRow(TEST_FILE, 0) == makeRow({-1, 4}));
    assert(readRow(TEST_FILE, 1) == makeRow({1, 5, 2, 10, 3}));
    assert(readRow(TEST_FILE, 2) == makeRow({0, 1, 100, 3, 300, 4, 400, 5, 500}));
    assert(readRow(TEST_FILE, 3) == makeRow({0, 6, 600, 7, 700, 8, 800, 10, 1000}));
    verifyAllSearchable(TEST_FILE, {
        {1, 100}, {3, 300}, {4, 400}, {5, 500}, {6, 600}, {7, 700}, {8, 800}, {10, 1000}
    });
    verifyBinaryConsistency(TEST_FILE, 6);
    cout << "[PASS] Test 2: Left sibling redistribution passed." << endl;

    // =========================================================================
    // Test 3: Right Sibling Redistribution
    // =========================================================================
    cout << "\n=== Test 3: Right Sibling Redistribution ===" << endl;
    remove(TEST_FILE.c_str());
    CreateIndexFile(TEST_FILE, 6);
    writeRow(TEST_FILE, 0, {-1, 4});
    writeRow(TEST_FILE, 1, {1, 10, 2, 30, 3});
    writeRow(TEST_FILE, 2, {0, 2, 20, 4, 40, 6, 60, 8, 80, 10, 100});
    writeRow(TEST_FILE, 3, {0, 20, 200, 30, 300});

    res = InsertNewRecordAtIndex(TEST_FILE, 5, 50);
    assert(res == 2);
    assert(readRow(TEST_FILE, 0) == makeRow({-1, 4}));
    assert(readRow(TEST_FILE, 1) == makeRow({1, 6, 2, 30, 3}));
    assert(readRow(TEST_FILE, 2) == makeRow({0, 2, 20, 4, 40, 5, 50, 6, 60}));
    assert(readRow(TEST_FILE, 3) == makeRow({0, 8, 80, 10, 100, 20, 200, 30, 300}));
    verifyAllSearchable(TEST_FILE, {
        {2, 20}, {4, 40}, {5, 50}, {6, 60}, {8, 80}, {10, 100}, {20, 200}, {30, 300}
    });
    verifyBinaryConsistency(TEST_FILE, 6);
    cout << "[PASS] Test 3: Right sibling redistribution passed." << endl;

    // =========================================================================
    // Test 4: 3-Level Redistribution + Max Key Propagation + Empty Free List
    // =========================================================================
    cout << "\n=== Test 4: 3-Level Redistribution + Max Key Propagation ===" << endl;
    remove(TEST_FILE.c_str());
    CreateIndexFile(TEST_FILE, 8);
    writeRow(TEST_FILE, 0, {-1, -1});
    writeRow(TEST_FILE, 1, {1, 10, 2, 50, 3});
    writeRow(TEST_FILE, 2, {1, 5, 7, 10, 4});
    writeRow(TEST_FILE, 3, {1, 20, 5, 50, 6});
    writeRow(TEST_FILE, 4, {0, 10, 100});
    writeRow(TEST_FILE, 5, {0, 12, 120, 20, 200});
    writeRow(TEST_FILE, 6, {0, 25, 250, 30, 300, 35, 350, 40, 400, 50, 500});
    writeRow(TEST_FILE, 7, {0, 5, 50});

    res = InsertNewRecordAtIndex(TEST_FILE, 60, 600);
    assert(res == 6);
    assert(readRow(TEST_FILE, 0) == makeRow({-1, -1}));
    assert(readRow(TEST_FILE, 1) == makeRow({1, 10, 2, 60, 3}));
    assert(readRow(TEST_FILE, 3) == makeRow({1, 30, 5, 60, 6}));
    verifyAllSearchable(TEST_FILE, {
        {5, 50}, {10, 100}, {12, 120}, {20, 200}, {25, 250},
        {30, 300}, {35, 350}, {40, 400}, {50, 500}, {60, 600}
    });
    verifyBinaryConsistency(TEST_FILE, 8);
    cout << "[PASS] Test 4: 3-level max key propagation passed." << endl;

    // =========================================================================
    // Test 5: Free Node Allocation, Release, Reuse, and Node 0 Updates
    // =========================================================================
    cout << "\n=== Test 5: Free Node Allocation, Release, Reuse & Node 0 ===" << endl;
    remove(TEST_FILE.c_str());
    CreateIndexFile(TEST_FILE, 5); // free: 1 -> 2 -> 3 -> 4 -> -1
    {
        fstream file(TEST_FILE, ios::binary | ios::in | ios::out);
        assert(hasEnoughFreeNodes(file, 4));
        assert(!hasEnoughFreeNodes(file, 5));

        assert(allocateFreeNode(file) == 1);
        assert(readRow(TEST_FILE, 0)[1] == 2);
        assert(allocateFreeNode(file) == 2);
        assert(allocateFreeNode(file) == 3);
        assert(allocateFreeNode(file) == 4);
        assert(readRow(TEST_FILE, 0)[1] == -1);
        assert(!hasEnoughFreeNodes(file, 1));
        assert(allocateFreeNode(file) == -1);

        // Release node 3 back to empty free list, then node 2
        assert(releaseFreeNode(file, 3));
        assert(readRow(TEST_FILE, 0)[1] == 3);
        assert(readRow(TEST_FILE, 3) == makeRow({NODE_EMPTY, -1}));

        assert(releaseFreeNode(file, 2));
        assert(readRow(TEST_FILE, 0)[1] == 2);
        assert(readRow(TEST_FILE, 2) == makeRow({NODE_EMPTY, 3}));

        // Reject Node 0, already free nodes, and out-of-range indices
        assert(!releaseFreeNode(file, 0));
        assert(!releaseFreeNode(file, 2));
        assert(!releaseFreeNode(file, 3));
        assert(!releaseFreeNode(file, 99));

        // Reuse released nodes and verify no index is lost
        assert(allocateFreeNode(file) == 2);
        assert(readRow(TEST_FILE, 0)[1] == 3);
        assert(allocateFreeNode(file) == 3);
        assert(readRow(TEST_FILE, 0)[1] == -1);
        assert(allocateFreeNode(file) == -1);

        // Guard against allocating an occupied node if Node 0 points to one
        writeRow(TEST_FILE, 0, {-1, 2});
        assert(allocateFreeNode(file) == -1);
    }
    cout << "[PASS] Test 5: Free node allocation, release, reuse & Node 0 passed." << endl;

    // =========================================================================
    // Test 6: Reusing a Released Node in a Subsequent B-Tree Split
    // =========================================================================
    cout << "\n=== Test 6: Reusing Released Node in B-Tree Split ===" << endl;
    remove(TEST_FILE.c_str());
    CreateIndexFile(TEST_FILE, 5); // Nodes 0..4
    // Build 2-level full tree using Nodes 1, 2, 3 while Node 4 is left free,
    // consume Node 4, verify split fails when empty, then release & reuse Node 4.
    vector<pair<int, int>> splitRecs = {
        {10, 100}, {20, 200}, {30, 300}, {40, 400}, {50, 500},
        {60, 600}, {70, 700}, {80, 800}, {5, 50}, {15, 150}
    };
    for (const auto& r : splitRecs) {
        assert(InsertNewRecordAtIndex(TEST_FILE, r.first, r.second) != -1);
    }
    {
        fstream file(TEST_FILE, ios::binary | ios::in | ios::out);
        assert(allocateFreeNode(file) == 4);
        assert(readRow(TEST_FILE, 0)[1] == -1);
    }
    assert(InsertNewRecordAtIndex(TEST_FILE, 90, 900) == -1);
    {
        fstream file(TEST_FILE, ios::binary | ios::in | ios::out);
        assert(releaseFreeNode(file, 4));
        assert(readRow(TEST_FILE, 0)[1] == 4);
    }
    assert(InsertNewRecordAtIndex(TEST_FILE, 90, 900) == 4);
    splitRecs.push_back({90, 900});
    assert(readRow(TEST_FILE, 0) == makeRow({-1, -1}));
    assert(readRow(TEST_FILE, 1) == makeRow({1, 30, 2, 60, 3, 90, 4}));
    verifyAllSearchable(TEST_FILE, splitRecs);
    verifyBinaryConsistency(TEST_FILE, 5);
    cout << "[PASS] Test 6: Released node reused cleanly by B-Tree split." << endl;

    remove(TEST_FILE.c_str());
    cout << "\nAll Member 5 (Redistribution & Empty Node Management) tests PASSED!" << endl;
    return 0;
}
