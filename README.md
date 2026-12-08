<div align="center">

<!-- Project Banner (GitHub-native, self-contained) -->
<pre>
==============================================================================
                   MODIFIED B-TREE FILE INDEXING SYSTEM
          C++  |  Binary File Organization  |  Disk-Based Indexing
==============================================================================
</pre>

<p>
  <strong>A disk-based Modified B-Tree index stored directly in fixed-length binary records using C++ file streams.</strong>
</p>

<p>
  <img src="https://img.shields.io/badge/Language-C%2B%2B17-00599C?style=for-the-badge&logo=cplusplus&logoColor=white" alt="C++17" />
  <img src="https://img.shields.io/badge/Storage-Binary%20File%20I%2FO-2E8B57?style=for-the-badge" alt="Binary File I/O" />
  <img src="https://img.shields.io/badge/Structure-Modified%20B--Tree%20(Order%205)-6A5ACD?style=for-the-badge" alt="Modified B-Tree" />
  <img src="https://img.shields.io/badge/Status-P1%20Implemented%20%7C%20P2--P6%20Planned-D97706?style=for-the-badge" alt="Project Status" />
</p>

</div>

---

## Table of Contents

- [1. Project Overview](#1-project-overview)
- [2. Key Features](#2-key-features)
- [3. Technologies Used](#3-technologies-used)
- [4. System Architecture](#4-system-architecture)
- [5. Modified B-Tree Structure](#5-modified-b-tree-structure)
- [6. Binary File Organization](#6-binary-file-organization)
- [7. How It Works](#7-how-it-works)
- [8. Project Structure](#8-project-structure)
- [9. Installation & Running Instructions](#9-installation--running-instructions)
- [10. Usage Examples](#10-usage-examples)
- [11. Testing](#11-testing)
- [12. Team Contributions](#12-team-contributions)
- [13. Academic Context](#13-academic-context)
- [14. Assignment Reference](#14-assignment-reference)

---

## 1. Project Overview

The **Modified B-Tree File Indexing System** implements an on-disk tree index in C++ without relying on in-memory pointer graphs or external database engines. Every tree node is persisted as a fixed-length record of **11 integers** inside a binary index file, allowing direct random-access reads and writes by node index (`nodeIndex * sizeof(Node)`).

The index separates **index navigation** from **data storage**:
- **Non-leaf nodes** store separator keys paired with **child node indices** inside the binary index file.
- **Leaf nodes** store record keys paired with **byte offsets** pointing to fixed-length records in an external data file.
- **Node 0** acts as a dedicated free-node list header, while **Node 1** serves as the permanent root location.

> **Repository Implementation Status:** Module **P1 (File Creation & Initialization)** and its binary verification suite are currently implemented and verified. Remaining modules specified in [Assignment 2.pdf](./Assignment%202.pdf) (insertion, search, splitting, redistribution, deletion, and index display) are documented below as the target system design.

---

## 2. Key Features

| Feature | Scope | Status | Description |
|---|---|---|---|
| **Binary Index Creation (`CreateIndexFile`)** | P1 | **Implemented** | Allocates `numberOfRecords` fixed-size 11-integer nodes in binary mode and links all free nodes starting from Node 0. |
| **Free-Node Linked List Management** | P1 / Core | **Implemented (Init)** | Node 0 tracks the head of available empty nodes; each unused node chains to the next via its second integer (`-1` terminates). |
| **Sorted Record Insertion (`InsertNewRecordAtIndex`)** | Planned | **Planned** | Inserts `(Key, ByteOffset)` pairs while maintaining sorted key order and returning the inserted node index (or `-1` if full). |
| **Node Splitting & Key Redistribution** | Planned | **Planned** | Handles full-node overflow by redistributing keys with siblings or allocating free nodes from Node 0 and splitting. |
| **Record Search (`SearchARecord`)** | Planned | **Planned** | Traverses the on-disk Modified B-Tree to return the data-file byte offset for a `RecordID` (or `-1` if absent). |
| **Index Inspection (`DisplayIndexFileContent`)** | Planned | **Planned** | Reads the binary index file and prints each 11-integer node on its own line for debugging and grading. |
| **Record Deletion** | Planned | **Planned** | Removes keys from the index while maintaining tree structure and returning freed nodes to the Node 0 free list. |

---

## 3. Technologies Used

| Component | Technology / Standard | Role in Project |
|---|---|---|
| **Language** | C++ (compiled with C++17) | Core node structures, file I/O, and verification tests |
| **Persistence** | Standard `<fstream>` (`std::ios::binary`) | Sequential and random-access binary node reads/writes |
| **Data Structure** | Modified B-Tree (5 keys/node, 11 `int`s/node) | On-disk balanced multi-way index |
| **Toolchain** | `g++` (GCC / MinGW-w64) | Compilation with `-Wall -Wextra -std=c++17` |

---

## 4. System Architecture

The system cleanly separates user-facing index operations, tree maintenance logic, and raw binary storage across two files: the **Binary Index File** (node indices) and the **External Data File** (byte offsets).

```mermaid
flowchart TD
    User["User / Driver Program"] --> Ops

    subgraph Ops["Index Operations"]
        Create["CreateIndexFile (Implemented)"]
        Insert["InsertNewRecordAtIndex (Planned)"]
        Search["SearchARecord (Planned)"]
        Display["DisplayIndexFileContent (Planned)"]
    end

    Create --> FreeMgr["Free Node List Manager (Node 0 Header)"]
    Insert --> TreeEngine["Modified B-Tree Index Engine (Planned)"]
    Search --> TreeEngine
    Display --> IndexFile

    TreeEngine -->|"Allocate / Reclaim Free Nodes"| FreeMgr
    TreeEngine -->|"Read / Write 11-int Nodes (Child Node Indices)"| IndexFile["Binary Index File (.dat)"]
    FreeMgr -->|"Update Header & Next-Free Links"| IndexFile

    IndexFile -->|"Non-Leaf Entries: (Key, Child Node Index)"| IndexFile
    IndexFile -->|"Leaf Entries: (Key, Data Byte Offset)"| DataFile["External Data File (Actual Records)"]
```

---

## 5. Modified B-Tree Structure

Each node in the binary index file has a fixed size of **11 contiguous integers** (`44` bytes on platforms with 4-byte `int`), enforced at compile time in [BTreeIndex.h](./BTreeIndex.h) via `static_assert(sizeof(Node) == 11 * sizeof(int))`.

### 11-Integer Node Layout

```mermaid
flowchart LR
    I0["Int 0: status (-1 / 0 / 1)"] --> I1["Int 1: key[0] / nextFree"]
    I1 --> I2["Int 2: offset[0]"]
    I2 --> I3["Int 3: key[1]"]
    I3 --> I4["Int 4: offset[1]"]
    I4 --> I5["Int 5: key[2]"]
    I5 --> I6["Int 6: offset[2]"]
    I6 --> I7["Int 7: key[3]"]
    I7 --> I8["Int 8: offset[3]"]
    I8 --> I9["Int 9: key[4]"]
    I9 --> I10["Int 10: offset[4]"]
```

### Field Semantics by Node State

| Int Index | C++ Member (`Node`) | When Empty (`status = -1`) | When Leaf (`status = 0`) | When Non-Leaf (`status = 1`) |
|---|---|---|---|---|
| `0` | `node.status` | `-1` (`NODE_EMPTY`) | `0` (`NODE_LEAF`) | `1` (`NODE_NON_LEAF`) |
| `1` | `entries[0].key` | **Next free node index** (or `-1`) | Key 1 | Separator Key 1 (max key of child 1) |
| `2` | `entries[0].offset` | `-1` | **Data file byte offset** for Key 1 | **Child node index** in index file |
| `3..10` | `entries[1..4].key / .offset` | `-1` | Keys 2–5 & **data file byte offsets** | Separator Keys 2–5 & **child node indices** |

> **Important Distinction:** `entries[i].offset` holds a **byte offset into the external data file** when `status == 0` (leaf), and a **node index inside the binary index file** when `status == 1` (non-leaf). Unused slots always store `-1`.

---

## 6. Binary File Organization

### Special Node Rules
- **Node 0 (Free-Node List Header):** Always has `status = -1` and never stores record keys. Its second integer (`entries[0].key`) points to the first available empty node (`1` at creation time, updating as nodes are allocated, and `-1` when no free nodes remain).
- **Node 1 (Root Insertion Location):** Starts as an empty node (`-1 2 -1 ...`) at file creation time. On the first insertion, Node 1 is allocated from Node 0 and transitions to a leaf node (`status = 0`). When the root splits, Node 1 remains at index `1` and becomes a non-leaf node (`status = 1`) pointing to newly allocated child nodes.
- **Empty Nodes (`2..N-1`):** Form a singly linked list through `entries[0].key`, ending with `-1` at the final node (`N - 1`).

### Free-Node Linked List at Creation (`numberOfRecords = 10`)

```mermaid
flowchart LR
    N0["Node 0 (Header) | next = 1"] --> N1["Node 1 (Root Slot) | next = 2"]
    N1 --> N2["Node 2 | next = 3"]
    N2 --> Dots["... Nodes 3..7 ..."]
    Dots --> N8["Node 8 | next = 9"]
    N8 --> N9["Node 9 (Last) | next = -1"]
    N9 --> End["-1 (End of Free List)"]
```

| Node Index | Int 0 (`status`) | Int 1 (`nextFree`) | Ints 2–10 | Role at Initialization |
|---|---|---|---|---|
| `0` | `-1` | `1` | `-1 ... -1` | Free-node list header (points to Node 1) |
| `1` | `-1` | `2` | `-1 ... -1` | First available node & root insertion target |
| `2` – `8` | `-1` | `3` – `9` | `-1 ... -1` | Chained empty nodes (`i -> i + 1`) |
| `9` | `-1` | `-1` | `-1 ... -1` | Tail of free-node list |

<details>
<summary><strong>View exact 10-node (110-integer) initial binary matrix from Assignment 2.pdf</strong></summary>

```text
Node 0: -1  1 -1 -1 -1 -1 -1 -1 -1 -1 -1
Node 1: -1  2 -1 -1 -1 -1 -1 -1 -1 -1 -1
Node 2: -1  3 -1 -1 -1 -1 -1 -1 -1 -1 -1
Node 3: -1  4 -1 -1 -1 -1 -1 -1 -1 -1 -1
Node 4: -1  5 -1 -1 -1 -1 -1 -1 -1 -1 -1
Node 5: -1  6 -1 -1 -1 -1 -1 -1 -1 -1 -1
Node 6: -1  7 -1 -1 -1 -1 -1 -1 -1 -1 -1
Node 7: -1  8 -1 -1 -1 -1 -1 -1 -1 -1 -1
Node 8: -1  9 -1 -1 -1 -1 -1 -1 -1 -1 -1
Node 9: -1 -1 -1 -1 -1 -1 -1 -1 -1 -1 -1
```

</details>

---

## 7. How It Works

### A. File Creation & Initialization (Implemented — P1)

`CreateIndexFile(filename, numberOfRecords)` in [BTreeIndex.cpp](./BTreeIndex.cpp):
1. Validates that `filename` is non-empty and `numberOfRecords > 0`.
2. Opens the target file with `ios::binary | ios::out | ios::trunc`.
3. Loops `i` from `0` to `numberOfRecords - 1`, constructing each `Node` with `status = -1`, all entries set to `-1`, and `entries[0].key = (i < numberOfRecords - 1) ? (i + 1) : -1`.
4. Writes each `Node` sequentially (`sizeof(Node)` bytes) and checks stream health before closing the file.

### B. Insertion Workflow (Intended Assignment Workflow — Planned, Not Yet Implemented)

Per [Assignment 2.pdf](./Assignment%202.pdf), `InsertNewRecordAtIndex(filename, Key, ByteOffset)` follows this intended workflow (keeping an in-memory array of visited node indices for upward parent updates):

```mermaid
flowchart TD
    Start["InsertNewRecordAtIndex(Key, ByteOffset)"] --> CheckRoot{"Is Node 1 empty (status == -1)?"}
    CheckRoot -->|"Yes"| InitRoot["Pop Node 1 from Node 0 free list; set Node 1 status = 0 (Leaf) and insert (Key, ByteOffset)"]
    CheckRoot -->|"No"| Traverse["Traverse from Node 1 (Root) to target Leaf; record visited node indices"]

    Traverse --> LeafSpace{"Does target Leaf have fewer than 5 keys?"}
    LeafSpace -->|"Yes"| InsertSorted["Insert (Key, ByteOffset) in sorted order"]
    InsertSorted --> UpdateAncestors["Update separator keys along visited parent path if needed"]

    LeafSpace -->|"No (Leaf Full)"| TryRedist{"Can redistribute with adjacent sibling?"}
    TryRedist -->|"Yes"| Redistribute["Move key(s) between siblings and update parent separator keys"]
    TryRedist -->|"No"| CheckFree{"Are free nodes available in Node 0?"}
    CheckFree -->|"No (-1)"| Fail["Return -1 (No space to insert)"]
    CheckFree -->|"Yes"| SplitNode["Allocate free node(s) from Node 0, split keys, and update Node 0 header"]
    SplitNode --> ParentUpdate["Promote separator keys to parent (if Root splits, Node 1 becomes Non-Leaf pointing to 2 new children)"]
```

### C. Search & Display Workflows (Intended Assignment Workflow — Planned, Not Yet Implemented)
- **Search (`SearchARecord`):** Starts at Node 1; in non-leaf nodes (`status == 1`), follows the first child whose separator key is `>= RecordID` (or returns `-1` if `RecordID` exceeds all separator keys); in leaf nodes (`status == 0`), scans the up to 5 keys and returns the matching **data-file byte offset** or `-1`.
- **Display (`DisplayIndexFileContent`):** Sequentially reads every 11-integer `Node` from disk and prints one node per line.

---

## 8. Project Structure

```text
modified-b-tree-file-indexing/
├── Assignment 2.pdf    # Official assignment specification and step-by-step examples
├── BTreeIndex.h        # Shared Node/NodeEntry definitions, constants, and CreateIndexFile declaration
├── BTreeIndex.cpp      # P1 implementation: CreateIndexFile()
├── test_p1.cpp         # Verification suite for P1 binary file initialization and edge cases
└── README.md           # Project documentation
```

---

## 9. Installation & Running Instructions

### Prerequisites
- A C++17-compatible compiler such as `g++` (tested with MinGW-w64 GCC).

### Clone & Build P1 Tests
```bash
git clone https://github.com/SaraElbably-2024/modified-b-tree-file-indexing.git
cd modified-b-tree-file-indexing
g++ -Wall -Wextra -std=c++17 BTreeIndex.cpp test_p1.cpp -o test_p1
```

### Run Verification Suite
- **Windows (PowerShell / CMD):**
  ```powershell
  .\test_p1.exe
  ```
- **Linux / macOS:**
  ```bash
  ./test_p1
  ```

---

## 10. Usage Examples

### Using the Implemented P1 API
```cpp
#include "BTreeIndex.h"

int main() {
    // Creates "index.dat" containing 10 fixed-size nodes (110 integers total).
    // Node 0 points to Node 1, Node 1..8 chain sequentially, Node 9 ends with -1.
    CreateIndexFile("index.dat", 10);
    return 0;
}
```

### Planned Team APIs (Defined in [Assignment 2.pdf](./Assignment%202.pdf))
The assignment specifies the following additional operations to be integrated with `BTreeIndex.h` / `BTreeIndex.cpp`:
```cpp
int InsertNewRecordAtIndex(string filename, int Key, int ByteOffset);
void DisplayIndexFileContent(string filename);
int SearchARecord(string filename, int RecordID);
```
> *Note: Page 10 of [Assignment 2.pdf](./Assignment%202.pdf) lists the creation function header as `void CreateIndexFileFile (String filename, int numberOfRecords)`; in this C++ codebase, it is implemented as `void CreateIndexFile(std::string filename, int numberOfRecords)`.*

---

## 11. Testing

[test_p1.cpp](./test_p1.cpp) validates P1 by creating binary index files, reopening them in raw `ios::binary` mode, verifying exact byte sizes, and comparing every stored integer against [Assignment 2.pdf](./Assignment%202.pdf).

### Verified Test Cases
- **10-Node Initialization (`CreateIndexFile("index.dat", 10)`):** Verified exact file size (`10 * 11 * sizeof(int)` = 110 integers) and all 10 rows (`-1 1 -1...` through `-1 -1 -1...`).
- **Additional Valid Node Counts (`5`, `2`, `1`):** Verified 55, 22, and 11 integers respectively, including single-node edge case (`Node 0` pointing to `-1`).
- **Overwrite / Truncation (`10 -> 3` nodes):** Verified re-creating an existing file cleanly truncates to 33 integers.
- **Invalid Inputs & I/O Errors:** Verified safe rejection without crashes or corrupt files for `numberOfRecords = 0`, `numberOfRecords = -5`, empty filename `""`, and non-existent directory paths.

<details>
<summary><strong>Observed compilation and test run output (GCC 15.2.0, MinGW-w64)</strong></summary>

```text
=== Running P1 (CreateIndexFile) Verification Tests ===

--- Test 1: index.dat with 10 nodes (110 integers) ---
Node 0: -1 1 -1 -1 -1 -1 -1 -1 -1 -1 -1
Node 1: -1 2 -1 -1 -1 -1 -1 -1 -1 -1 -1
Node 2: -1 3 -1 -1 -1 -1 -1 -1 -1 -1 -1
Node 3: -1 4 -1 -1 -1 -1 -1 -1 -1 -1 -1
Node 4: -1 5 -1 -1 -1 -1 -1 -1 -1 -1 -1
Node 5: -1 6 -1 -1 -1 -1 -1 -1 -1 -1 -1
Node 6: -1 7 -1 -1 -1 -1 -1 -1 -1 -1 -1
Node 7: -1 8 -1 -1 -1 -1 -1 -1 -1 -1 -1
Node 8: -1 9 -1 -1 -1 -1 -1 -1 -1 -1 -1
Node 9: -1 -1 -1 -1 -1 -1 -1 -1 -1 -1 -1
[PASS] Test 1: Verified 10 nodes (110 integers) match Assignment 2.pdf layout.

--- Test 2: Additional valid node counts (5, 2, 1) ---
[PASS] numberOfRecords = 5 verified (55 integers).
[PASS] numberOfRecords = 2 verified (22 integers).
[PASS] numberOfRecords = 1 verified (11 integers, Node 0 -> -1).

--- Test 3: Truncate/overwrite existing file (10 -> 3 nodes) ---
[PASS] Re-creating existing file truncated cleanly to 3 nodes (33 integers).

--- Test 4: Invalid inputs & file creation error handling ---
Error: numberOfRecords must be greater than 0.
[PASS] numberOfRecords = 0 rejected safely.
Error: numberOfRecords must be greater than 0.
[PASS] numberOfRecords = -5 rejected safely.
Error: Filename cannot be empty.
[PASS] Empty filename handled safely without crash.
Error: Could not open or create index file 'nonexistent_dir_p1_test/index.dat'.
[PASS] Invalid directory path handled safely without crash.

All P1 tests PASSED.
```

</details>

---

## 12. Team Contributions

This project is structured as a collaborative **6-student** team assignment (`4 to 6 students` per [Assignment 2.pdf](./Assignment%202.pdf)):

| Part | Responsibility | Status |
|---|---|---|
| **P1** | Binary Index File Creation, Node Struct & Free-Node List Initialization (`CreateIndexFile`) | **Implemented** ([BTreeIndex.h](./BTreeIndex.h), [BTreeIndex.cpp](./BTreeIndex.cpp), [test_p1.cpp](./test_p1.cpp)) |
| **P2–P6** | Insertion (`InsertNewRecordAtIndex`), Node Splitting, Sibling Redistribution, Searching (`SearchARecord`), Deletion, and Display (`DisplayIndexFileContent`) | **Pending Team Integration** |

*(Individual student names and exact P2–P6 task splits are not listed here because they are not defined in the repository files.)*

---

## 13. Academic Context

- **Course:** File Management and Processing – Fall 2026
- **Assignment:** Assignment 2 — Modified B-Tree Assignment
- **Core Learning Outcomes:** Low-level binary file manipulation in C++, fixed-length disk record organization, free-space management via linked nodes, and multi-way disk indexing with splitting and redistribution.

---

## 14. Assignment Reference

- Full problem statement, node diagrams, and step-by-step insertion walkthroughs: [Assignment 2.pdf](./Assignment%202.pdf)
