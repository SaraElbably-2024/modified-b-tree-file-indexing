#include "BTreeIndex.h"
#include <cassert>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

using namespace std;

int InsertNewRecordAtIndex(string filename, int Key, int ByteOffset);

static const string F = "test_insert.dat";

static vector<int> readAll() {
    ifstream in(F, ios::binary);
    vector<int> data;
    int value;
    while (in.read(reinterpret_cast<char*>(&value), sizeof(int))) {
        data.push_back(value);
    }
    return data;
}

static vector<int> row(int node) {
    vector<int> all = readAll();
    return vector<int>(all.begin() + node * 11, all.begin() + (node + 1) * 11);
}

// Overwrites one node with the given row (unused columns become -1)
static void setRow(int node, vector<int> values) {
    values.resize(11, -1);
    fstream file(F, ios::binary | ios::in | ios::out);
    file.seekp(static_cast<streamoff>(node) * sizeof(Node), ios::beg);
    file.write(reinterpret_cast<const char*>(values.data()), sizeof(Node));
}

static vector<int> full(vector<int> values) {
    values.resize(11, -1);
    return values;
}

static void fresh() {
    remove(F.c_str());
    CreateIndexFile(F, 10);
}

static void pass(const string& name) {
    cout << "[PASS] " << name << endl;
}

int main() {
    fresh();
    assert(InsertNewRecordAtIndex(F, 10, 100) == 1);
    assert(row(0) == full({-1, 2}));
    assert(row(1) == full({0, 10, 100}));
    pass("Test 1: first key into the empty root");

    assert(InsertNewRecordAtIndex(F, 5, 50) == 1);
    assert(row(1) == full({0, 5, 50, 10, 100}));
    pass("Test 2: insert at the beginning");

    assert(InsertNewRecordAtIndex(F, 7, 70) == 1);
    assert(row(1) == full({0, 5, 50, 7, 70, 10, 100}));
    pass("Test 3: insert in the middle");

    assert(InsertNewRecordAtIndex(F, 20, 200) == 1);
    assert(row(1) == full({0, 5, 50, 7, 70, 10, 100, 20, 200}));
    pass("Test 4: insert at the end");

    // PDF page 1, same insertion order
    fresh();
    int keys[] = {3, 7, 10, 24, 14};
    int offsets[] = {12, 24, 48, 60, 72};
    for (int i = 0; i < 5; i++) {
        assert(InsertNewRecordAtIndex(F, keys[i], offsets[i]) == 1);
    }
    assert(row(0) == full({-1, 2}));
    assert(row(1) == full({0, 3, 12, 7, 24, 10, 48, 14, 72, 24, 60}));
    for (int i = 2; i < 10; i++) {
        assert(row(i) == full({-1, i < 9 ? i + 1 : -1}));
    }
    pass("Test 5: multiple keys stay sorted (file matches PDF page 1)");

    for (int i = 0; i < 5; i++) {
        assert(SearchARecord(F, keys[i]) == offsets[i]);
    }
    pass("Test 6: each key keeps its own offset");

    // readAll() and SearchARecord() each open the file again
    assert(readAll().size() == 110);
    pass("Test 7: changes are on disk and the file size is unchanged");

    assert(InsertNewRecordAtIndex(F, 19, 84) == 3);
    assert(row(0) == full({-1, 4}));
    assert(row(1) == full({1, 10, 2, 24, 3}));
    assert(row(2) == full({0, 3, 12, 7, 24, 10, 48}));
    assert(row(3) == full({0, 14, 72, 19, 84, 24, 60}));
    assert(SearchARecord(F, 19) == 84);
    pass("Test 8a: full root leaf splits into nodes 2 and 3 (matches PDF page 2)");

    // PDF page 2 tree, then the four insertions of pages 2-3
    fresh();
    setRow(0, {-1, 4});
    setRow(1, {1, 10, 2, 24, 3});
    setRow(2, {0, 3, 12, 7, 24, 10, 48});
    setRow(3, {0, 14, 72, 19, 84, 24, 60});
    assert(InsertNewRecordAtIndex(F, 30, 96) == 3);
    assert(InsertNewRecordAtIndex(F, 15, 108) == 3);
    assert(InsertNewRecordAtIndex(F, 1, 120) == 2);
    assert(InsertNewRecordAtIndex(F, 5, 132) == 2);
    assert(row(0) == full({-1, 4}));
    assert(row(1) == full({1, 10, 2, 30, 3}));
    assert(row(2) == full({0, 1, 120, 3, 12, 5, 132, 7, 24, 10, 48}));
    assert(row(3) == full({0, 14, 72, 15, 108, 19, 84, 24, 60, 30, 96}));
    assert(SearchARecord(F, 30) == 96);
    assert(SearchARecord(F, 1) == 120);
    pass("Two levels: matches PDF page 3, parent key 24 -> 30");

    assert(InsertNewRecordAtIndex(F, 40, 400) == 4);
    assert(row(0) == full({-1, 5}));
    assert(row(1) == full({1, 10, 2, 19, 3, 40, 4}));
    assert(row(3) == full({0, 14, 72, 15, 108, 19, 84}));
    assert(row(4) == full({0, 24, 60, 30, 96, 40, 400}));
    assert(SearchARecord(F, 40) == 400);
    pass("Test 8b: full child leaf splits when sibling is also full");

    // PDF page 5: state before and after inserting 4
    setRow(0, {-1, 5});
    setRow(1, {1, 5, 2, 10, 4, 30, 3});
    setRow(2, {0, 1, 120, 2, 144, 3, 12, 5, 132});
    setRow(4, {0, 6, 180, 7, 24, 8, 156, 9, 168, 10, 48});
    assert(InsertNewRecordAtIndex(F, 4, 192) == 2);
    assert(row(2) == full({0, 1, 120, 2, 144, 3, 12, 4, 192, 5, 132}));
    pass("PDF page 5: insert 4");

    // Three levels, new maximum must reach both nodes above the leaf
    fresh();
    setRow(1, {1, 10, 2, 30, 3});
    setRow(2, {1, 10, 4});
    setRow(3, {1, 30, 5});
    setRow(4, {0, 10, 1});
    setRow(5, {0, 30, 3});
    assert(InsertNewRecordAtIndex(F, 50, 5) == 5);
    assert(row(1) == full({1, 10, 2, 50, 3}));
    assert(row(3) == full({1, 50, 5}));
    assert(SearchARecord(F, 50) == 5);
    pass("Three levels: new maximum updated on the whole path");

    fresh();
    vector<int> before = readAll();
    assert(InsertNewRecordAtIndex(F, -1, 5) == -1);
    assert(InsertNewRecordAtIndex("missing.dat", 1, 5) == -1);
    assert(readAll() == before);
    remove(F.c_str());
    CreateIndexFile(F, 1);
    assert(InsertNewRecordAtIndex(F, 1, 5) == -1);
    pass("Invalid input: key -1, missing file, file with no root node");

    // Not a rule, only reports what the code does today
    fresh();
    InsertNewRecordAtIndex(F, 8, 100);
    int result = InsertNewRecordAtIndex(F, 8, 200);
    cout << "[INFO] Duplicate key: returned " << result
         << ", search gives " << SearchARecord(F, 8) << endl;

    remove(F.c_str());
    cout << "\nAll insertion tests PASSED." << endl;
    return 0;
}