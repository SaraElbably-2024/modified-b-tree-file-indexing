#include "Redistribute.h"
#include "Split.h"

using namespace std;

static Node makeClearedNode(int status) {
    Node node;
    node.status = status;
    for (int i = 0; i < MAX_KEYS_PER_NODE; i++) {
        node.entries[i].key = -1;
        node.entries[i].offset = -1;
    }
    return node;
}

bool hasEnoughFreeNodes(fstream& file, int needed) {
    if (needed <= 0) {
        return true;
    }
    Node header;
    if (!readNode(file, 0, header) || header.status != NODE_EMPTY) {
        return false;
    }
    vector<int> seen;
    int nextIdx = header.entries[0].key;
    for (int i = 0; i < needed; i++) {
        if (nextIdx < 1) {
            return false;
        }
        for (int s : seen) {
            if (s == nextIdx) {
                return false;
            }
        }
        Node current;
        if (!readNode(file, nextIdx, current) || current.status != NODE_EMPTY) {
            file.clear();
            return false;
        }
        seen.push_back(nextIdx);
        nextIdx = current.entries[0].key;
    }
    return true;
}

int allocateFreeNode(fstream& file) {
    Node header;
    if (!readNode(file, 0, header) || header.status != NODE_EMPTY) {
        return -1;
    }
    int freeIndex = header.entries[0].key;
    if (freeIndex < 1) {
        return -1;
    }
    Node freeNode;
    if (!readNode(file, freeIndex, freeNode) || freeNode.status != NODE_EMPTY) {
        file.clear();
        return -1;
    }
    int nextFree = freeNode.entries[0].key;
    if (nextFree == freeIndex) {
        return -1;
    }
    Node allocated = makeClearedNode(NODE_LEAF);
    if (!writeNode(file, freeIndex, allocated)) {
        return -1;
    }
    header.entries[0].key = nextFree;
    if (!writeNode(file, 0, header)) {
        return -1;
    }
    return freeIndex;
}

bool releaseFreeNode(fstream& file, int nodeIndex) {
    if (nodeIndex < 1) {
        return false;
    }
    Node target;
    if (!readNode(file, nodeIndex, target) || target.status == NODE_EMPTY) {
        file.clear();
        return false;
    }
    Node header;
    if (!readNode(file, 0, header) || header.status != NODE_EMPTY) {
        return false;
    }
    Node freed = makeClearedNode(NODE_EMPTY);
    freed.entries[0].key = header.entries[0].key;
    if (!writeNode(file, nodeIndex, freed)) {
        return false;
    }
    header.entries[0].key = nodeIndex;
    return writeNode(file, 0, header);
}

static int redistributePair(fstream& file,
                            int leftIdx, const Node& leftNode,
                            int rightIdx, const Node& rightNode,
                            int key, int byteOffset,
                            Node& parent, int leftPos, int parentIdx,
                            const vector<int>& path) {
    int leftCount = countEntries(leftNode);
    int rightCount = countEntries(rightNode);
    int totalBefore = leftCount + rightCount;
    if (totalBefore + 1 > 2 * MAX_KEYS_PER_NODE) {
        return -1;
    }
    NodeEntry combined[2 * MAX_KEYS_PER_NODE];
    for (int i = 0; i < leftCount; i++) {
        combined[i] = leftNode.entries[i];
    }
    for (int i = 0; i < rightCount; i++) {
        combined[leftCount + i] = rightNode.entries[i];
    }
    int insertPos = totalBefore;
    while (insertPos > 0 && combined[insertPos - 1].key > key) {
        combined[insertPos] = combined[insertPos - 1];
        insertPos--;
    }
    combined[insertPos] = {key, byteOffset};
    int total = totalBefore + 1;
    int newLeftCount = total / 2;
    int newRightCount = total - newLeftCount;
    Node newLeft = makeClearedNode(leftNode.status);
    Node newRight = makeClearedNode(rightNode.status);
    for (int i = 0; i < newLeftCount; i++) {
        newLeft.entries[i] = combined[i];
    }
    for (int i = 0; i < newRightCount; i++) {
        newRight.entries[i] = combined[newLeftCount + i];
    }
    parent.entries[leftPos].key = newLeft.entries[newLeftCount - 1].key;
    parent.entries[leftPos + 1].key = newRight.entries[newRightCount - 1].key;
    if (!writeNode(file, leftIdx, newLeft) ||
        !writeNode(file, rightIdx, newRight) ||
        !writeNode(file, parentIdx, parent)) {
        return -1;
    }
    int newParentMax = parent.entries[countEntries(parent) - 1].key;
    for (int up = static_cast<int>(path.size()) - 2; up >= 0; up--) {
        Node ancestor;
        if (!readNode(file, path[up], ancestor)) {
            return -1;
        }
        int last = countEntries(ancestor) - 1;
        if (newParentMax > ancestor.entries[last].key) {
            ancestor.entries[last].key = newParentMax;
            if (!writeNode(file, path[up], ancestor)) {
                return -1;
            }
        }
    }
    return (insertPos < newLeftCount) ? leftIdx : rightIdx;
}

int redistributeAndInsert(fstream& file, int leafIndex, int key, int byteOffset,
                          const vector<int>& path) {
    if (path.empty() || leafIndex <= 1) {
        return -1;
    }
    int parentIdx = path.back();
    Node parent;
    Node leaf;
    if (!readNode(file, parentIdx, parent) || !readNode(file, leafIndex, leaf)) {
        return -1;
    }
    if (parent.status != NODE_NON_LEAF || leaf.status != NODE_LEAF) {
        return -1;
    }
    int parentCount = countEntries(parent);
    int childPos = -1;
    for (int i = 0; i < parentCount; i++) {
        if (parent.entries[i].offset == leafIndex) {
            childPos = i;
            break;
        }
    }
    if (childPos == -1) {
        return -1;
    }
    if (childPos > 0) {
        int leftSibIdx = parent.entries[childPos - 1].offset;
        Node leftSib;
        if (leftSibIdx >= 1 && readNode(file, leftSibIdx, leftSib) &&
            leftSib.status == NODE_LEAF &&
            countEntries(leftSib) < MAX_KEYS_PER_NODE) {
            return redistributePair(file,
                                    leftSibIdx, leftSib,
                                    leafIndex, leaf,
                                    key, byteOffset,
                                    parent, childPos - 1, parentIdx, path);
        }
    }
    if (childPos + 1 < parentCount) {
        int rightSibIdx = parent.entries[childPos + 1].offset;
        Node rightSib;
        if (rightSibIdx >= 1 && readNode(file, rightSibIdx, rightSib) &&
            rightSib.status == NODE_LEAF &&
            countEntries(rightSib) < MAX_KEYS_PER_NODE) {
            return redistributePair(file,
                                    leafIndex, leaf,
                                    rightSibIdx, rightSib,
                                    key, byteOffset,
                                    parent, childPos, parentIdx, path);
        }
    }
    return -1;
}