#include "Split.h"

using namespace std;

// Builds a blank node with the given status and all 5 entries set to -1.
static Node makeBlankNode(int status) {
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

    Node current;
    if (!readNode(file, 0, current)) {
        return false;
    }

    int nextIdx = current.entries[0].key;
    for (int i = 0; i < needed; i++) {
        if (nextIdx < 1) {
            return false;
        }
        if (!readNode(file, nextIdx, current) || current.status != NODE_EMPTY) {
            return false;
        }
        nextIdx = current.entries[0].key;
    }
    return true;
}

int allocateFreeNode(fstream& file) {
    Node header;
    if (!readNode(file, 0, header)) {
        return -1;
    }

    int freeIndex = header.entries[0].key;
    if (freeIndex < 1) {
        return -1;
    }

    Node freeNode;
    if (!readNode(file, freeIndex, freeNode) || freeNode.status != NODE_EMPTY) {
        return -1;
    }

    // Pop freeIndex from the head of Node 0's free-node linked list
    header.entries[0].key = freeNode.entries[0].key;
    if (!writeNode(file, 0, header)) {
        return -1;
    }

    return freeIndex;
}

// Counts how many free nodes are needed before modifying the file,
// so a lack of space fails cleanly without leaving partial splits on disk.
static int countFreeNodesNeeded(fstream& file, int leafIndex, const vector<int>& path) {
    if (leafIndex == 1) {
        return 2; // Splitting root Node 1 allocates 2 new children
    }

    int needed = 1; // Splitting a non-root leaf allocates 1 new right sibling
    for (int i = static_cast<int>(path.size()) - 1; i >= 0; i--) {
        Node parent;
        if (!readNode(file, path[i], parent)) {
            return -1;
        }
        if (countEntries(parent) < MAX_KEYS_PER_NODE) {
            break;
        }
        needed += (path[i] == 1) ? 2 : 1;
    }
    return needed;
}

// Splits 6 sorted entries into two 3-entry nodes (first 3 left, last 3 right).
// If nodeIndex == 1 (root), allocates 2 new children and keeps Node 1 as root.
// Otherwise keeps the left half in nodeIndex and allocates 1 new right node.
static bool splitSixEntries(fstream& file, int nodeIndex, int status,
                            const NodeEntry all[MAX_KEYS_PER_NODE + 1],
                            int& outLeftIdx, int& outRightIdx) {
    Node leftNode = makeBlankNode(status);
    Node rightNode = makeBlankNode(status);
    for (int i = 0; i < 3; i++) {
        leftNode.entries[i] = all[i];
        rightNode.entries[i] = all[i + 3];
    }

    if (nodeIndex == 1) {
        int leftIdx = allocateFreeNode(file);
        int rightIdx = allocateFreeNode(file);
        if (leftIdx < 1 || rightIdx < 1) {
            return false;
        }
        if (!writeNode(file, leftIdx, leftNode) || !writeNode(file, rightIdx, rightNode)) {
            return false;
        }

        // Node 1 always remains the root and stores the max key of each child
        Node root = makeBlankNode(NODE_NON_LEAF);
        root.entries[0] = {all[2].key, leftIdx};
        root.entries[1] = {all[5].key, rightIdx};
        if (!writeNode(file, 1, root)) {
            return false;
        }

        outLeftIdx = leftIdx;
        outRightIdx = rightIdx;
        return true;
    }

    int rightIdx = allocateFreeNode(file);
    if (rightIdx < 1) {
        return false;
    }
    if (!writeNode(file, nodeIndex, leftNode) || !writeNode(file, rightIdx, rightNode)) {
        return false;
    }

    outLeftIdx = nodeIndex;
    outRightIdx = rightIdx;
    return true;
}

int splitAndInsert(fstream& file, int leafIndex, int key, int byteOffset,
                   const vector<int>& path) {
    int needed = countFreeNodesNeeded(file, leafIndex, path);
    if (needed < 0 || !hasEnoughFreeNodes(file, needed)) {
        return -1;
    }

    Node leaf;
    if (!readNode(file, leafIndex, leaf)) {
        return -1;
    }

    // Merge the 5 existing leaf entries and the new entry in sorted order
    NodeEntry all[MAX_KEYS_PER_NODE + 1];
    for (int i = 0; i < MAX_KEYS_PER_NODE; i++) {
        all[i] = leaf.entries[i];
    }
    int insertPos = MAX_KEYS_PER_NODE;
    while (insertPos > 0 && all[insertPos - 1].key > key) {
        all[insertPos] = all[insertPos - 1];
        insertPos--;
    }
    all[insertPos] = {key, byteOffset};

    int leftIdx = -1;
    int rightIdx = -1;
    if (!splitSixEntries(file, leafIndex, NODE_LEAF, all, leftIdx, rightIdx)) {
        return -1;
    }

    int insertedLeafIndex = (insertPos < 3) ? leftIdx : rightIdx;

    if (leafIndex == 1) {
        return insertedLeafIndex;
    }

    // Walk up the visited parent path to insert the new child pointer
    int childLeftIdx = leftIdx;
    int childRightIdx = rightIdx;
    int leftMax = all[2].key;
    int rightMax = all[5].key;

    int level = static_cast<int>(path.size()) - 1;
    while (level >= 0) {
        int parentIdx = path[level];
        Node parent;
        if (!readNode(file, parentIdx, parent)) {
            return -1;
        }

        int count = countEntries(parent);
        int childPos = -1;
        for (int i = 0; i < count; i++) {
            if (parent.entries[i].offset == childLeftIdx) {
                childPos = i;
                break;
            }
        }
        if (childPos == -1) {
            return -1;
        }

        // Case 1: Parent has space -> update left child's max key and insert right child
        if (count < MAX_KEYS_PER_NODE) {
            parent.entries[childPos].key = leftMax;
            for (int i = count; i > childPos + 1; i--) {
                parent.entries[i] = parent.entries[i - 1];
            }
            parent.entries[childPos + 1] = {rightMax, childRightIdx};
            if (!writeNode(file, parentIdx, parent)) {
                return -1;
            }

            // If this parent's maximum key grew, propagate it to remaining ancestors
            int newParentMax = parent.entries[count].key;
            for (int up = level - 1; up >= 0; up--) {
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
            return insertedLeafIndex;
        }

        // Case 2: Parent is full -> build 6 sorted entries and split the parent too
        NodeEntry parentAll[MAX_KEYS_PER_NODE + 1];
        for (int i = 0; i <= childPos; i++) {
            parentAll[i] = parent.entries[i];
        }
        parentAll[childPos].key = leftMax;
        parentAll[childPos + 1] = {rightMax, childRightIdx};
        for (int i = childPos + 1; i < MAX_KEYS_PER_NODE; i++) {
            parentAll[i + 1] = parent.entries[i];
        }

        int newLeftIdx = -1;
        int newRightIdx = -1;
        if (!splitSixEntries(file, parentIdx, NODE_NON_LEAF, parentAll, newLeftIdx, newRightIdx)) {
            return -1;
        }

        if (parentIdx == 1) {
            return insertedLeafIndex;
        }

        childLeftIdx = newLeftIdx;
        childRightIdx = newRightIdx;
        leftMax = parentAll[2].key;
        rightMax = parentAll[5].key;
        level--;
    }

    return insertedLeafIndex;
}
