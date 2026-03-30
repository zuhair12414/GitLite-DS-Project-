# testDataProj

A file-system-backed tree data structure library written in C++, built around the same core idea Git uses internally: **every node is a file, and pointers between nodes are file paths**.

The project implements three self-balancing tree structures — a Red-Black Tree, a Red-Black Tree with Merkle integrity hashing, and a B-Tree — all of which persist their nodes to disk rather than keeping them in memory. The Merkle variant takes this further by attaching a SHA-256 hash chain to every node, so any modification anywhere in the tree is detectable from the root.

---

## How it works

Most tree implementations store nodes as objects in memory. Here, each node is its own `.txt` file on disk. Instead of a raw pointer like `node->left`, a node stores the **file path** of its left child — exactly how Git's object store links commits, trees, and blobs together.

When you insert a key, the tree walks the directory by reading files, finds the correct position, and writes a new file for that node. The `tree_structure.txt` file always holds the path to the current root, which is how the tree stays navigable across program runs.

```
tree_structure.txt        <-- always points to the root node
RBTreeNode 10.txt         <-- a node file
RBTreeNode 20.txt
RBTreeNode 5.txt
...
```

Each node file looks like this:

```
key: 10
color: black
data: Alice,30,Engineer
parent: -1
left: /path/to/RBTreeNode 5.txt
right: /path/to/RBTreeNode 20.txt
hash: 3b4c1f9a...           (Merkle variant only)
```

`-1` is used as a null sentinel — a node with `left: -1` has no left child.

---

## Files

| File | What it is |
|---|---|
| `RBMerkle.h` | Red-Black Tree + Merkle hash chain. Full insert, delete, rebalance, and SHA-256 integrity verification via OpenSSL. |
| `RBtree (2).h` | Red-Black Tree without hashing. Uses a custom string class and Windows file APIs. |
| `Btree.h` | B-Tree of configurable minimum degree `t`. File-backed nodes with split and traversal. |
| `BTreeNode.h` | B-Tree node struct — holds a vector of keys, associated data strings, and child file paths. |
| `custom_string.h` | Hand-written dynamic string class. Heap-allocated char array with manual resize — no STL string dependency. |

---

## The Merkle layer (`RBMerkle.h`)

This is the most interesting part. Every node stores a SHA-256 hash computed from:

```
hash(node) = SHA256( key + color + data + hash(left_child) + hash(right_child) )
```

This is a Merkle tree. The root's hash is a fingerprint of the entire tree — if any node's data changes, its hash changes, which invalidates every ancestor's hash up to the root. The library propagates these updates automatically after every insert, delete, or modify operation via `updateHashesUpwards()`.

You can call `verifyIntegrity()` at any time to recompute the full hash chain from scratch and compare it against the stored values. A mismatch means something changed outside the API.

---

## Red-Black Tree properties

Both RB tree variants maintain the standard invariants:

- Every node is red or black.
- The root is always black.
- No two consecutive red nodes on any path.
- Every path from a node to a null leaf has the same number of black nodes.

Balancing after insert and delete is handled through the standard three-case fixup (recolor, single rotation, double rotation), all operating on node files rather than in-memory objects.

---

## B-Tree

`Btree.h` implements a B-Tree of minimum degree `t`. A node can hold between `t-1` and `2t-1` keys. When a node fills up, it splits — the median key is pushed up to the parent, and the node becomes two. The tree stays flat and balanced even with large datasets.

Like the RB trees, all nodes are files. The `tree_structure.txt` holds the root path, and child relationships are stored as file path strings inside each node file.

---

## Building

This project was developed with Visual Studio on Windows (MSVC, x64). It requires OpenSSL for the Merkle variant.

**Visual Studio:**

Open `testDataProj.vcxproj` and build. Make sure OpenSSL headers and libraries are linked (`openssl/sha.h` must be on your include path).

**Manual / GCC (Linux or MinGW):**

For `RBtree (2).h` — note it includes `<windows.h>`, so it needs MinGW or a compatibility layer on Linux.

For `RBMerkle.h` and `Btree.h`, compile with OpenSSL linked:

```bash
g++ -std=c++17 main.cpp -lssl -lcrypto -o testDataProj
```

Install OpenSSL on Ubuntu/Debian:

```bash
sudo apt install libssl-dev
```

---

## Usage example

```cpp
#include "RBMerkle.h"

int main() {
    // Point the tree at a directory — it will create node files there
    RedBlackTree tree("C:/tree_data/");

    // Insert records (key, CSV-formatted data string)
    tree.insertRecord(10, "Alice,30,Engineer");
    tree.insertRecord(5,  "Bob,25,Designer");
    tree.insertRecord(20, "Carol,35,Manager");

    // Traverse
    tree.performBFSTraversal();
    tree.performInOrderTraversal();

    // Verify nothing was tampered with
    bool ok = tree.verifyIntegrity();

    // Update a record's second column where first column == "Alice"
    tree.updateNode(10, 0, "Alice", 1, "31");

    // Remove a node
    tree.removeNode(5);

    return 0;
}
```

---

## Known limitations

- **Windows paths in `RBtree (2).h`** — this file uses `<windows.h>` and Windows-style path separators. It won't compile on Linux without changes.
- **Debug output** — all three implementations print verbose `DEBUG:` lines to stdout. This was intentional during development but should be stripped or gated behind a flag for production use.
- **No main entry point included** — the repo ships header files only. You supply your own `main.cpp`.
- **OpenSSL dependency** — `RBMerkle.h` requires OpenSSL. The other two headers have no external dependencies.
- **Single-threaded** — no locking. Concurrent access to the same directory from multiple processes will corrupt the tree.

---

## What this is good for

- Understanding how Git-style content-addressable storage works at a small scale.
- Learning how Merkle trees are used for tamper detection (same principle as Git's object integrity and blockchain).
- A base for building a simple file-backed database engine where data survives between runs without a full DBMS.

---

## License

No license is currently specified. All rights reserved by the author until one is added.
