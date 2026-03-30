// BTreeNode.h
#ifndef BTREENODE_H
#define BTREENODE_H

#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <algorithm>

using namespace std;

// Structure representing a B-Tree node
struct BTreeNode {
    vector<int> keys;           // Keys within the node
    vector<string> data;        // Data associated with each key
    vector<string> children;    // File paths to child nodes
    bool leaf;                  // True if the node is a leaf

    // Constructor
    BTreeNode(bool isLeaf = true) : leaf(isLeaf) {}
};

#endif // BTREENODE_H
