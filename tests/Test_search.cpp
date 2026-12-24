#include "BTreeIndex.h"
#include <cassert>
#include <cstdio>
#include <fstream>
#include <iostream>

using namespace std;

void writeMockNode(const string& filename, int index, const Node& node) {
    fstream file(filename, ios::binary | ios::in | ios::out);
    file.seekp(static_cast<streamoff>(index) * sizeof(Node), ios::beg);
    file.write(reinterpret_cast<const char*>(&node), sizeof(Node));
    file.close();
}

Node makeNode(int status, int k0, int o0, int k1, int o1, int k2, int o2, int k3 = -1, int o3 = -1, int k4 = -1, int o4 = -1) {
    Node n;
    n.status = status;
    n.entries[0] = {k0, o0};
    n.entries[1] = {k1, o1};
    n.entries[2] = {k2, o2};
    n.entries[3] = {k3, o3};
    n.entries[4] = {k4, o4};
    return n;
}

int main() {
    const string testFile = "test_search.dat";
    remove(testFile.c_str());

    CreateIndexFile(testFile, 10);

    assert(SearchARecord(testFile, 10) == -1);
    cout << "[PASS] Empty tree search returned -1." << endl;

    writeMockNode(testFile, 1, makeNode(1, 10, 2, 24, 3, -1, -1));
    writeMockNode(testFile, 2, makeNode(0, 3, 12, 7, 24, 10, 48));
    writeMockNode(testFile, 3, makeNode(0, 14, 72, 19, 84, 24, 60));

    assert(SearchARecord(testFile, 3) == 12);
    assert(SearchARecord(testFile, 10) == 48);
    assert(SearchARecord(testFile, 19) == 84);
    assert(SearchARecord(testFile, 24) == 60);
    cout << "[PASS] Found existing keys with exact Byte Offsets." << endl;

    assert(SearchARecord(testFile, 1) == -1);
    assert(SearchARecord(testFile, 8) == -1);
    assert(SearchARecord(testFile, 12) == -1);
    assert(SearchARecord(testFile, 30) == -1);
    cout << "[PASS] Non-existing keys correctly returned -1." << endl;

    remove(testFile.c_str());
    cout << "\nAll P2 (SearchARecord) tests PASSED!" << endl;
    return 0;
}