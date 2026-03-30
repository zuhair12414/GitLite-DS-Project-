// BTree.h
#ifndef BTREE_H
#define BTREE_H

#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <algorithm>
#include <memory>
#include <sstream>
#include <queue>
#include <unordered_set>
#include <stack>
#include <cstdio> // For remove and rename functions
#include "BTreeNode.h"

using namespace std;

// Class representing the B-Tree
class BTree {
private:
    string baseDir;           // Base directory path for storing node files
    string treeFile;          // Path to tree_structure.txt (holds root file path)
    string traversalFile;     // Path to traversal output file
    int t;                    // Minimum degree of B-Tree

public:
    // Constructor
    BTree(string directoryPath, int degree) : baseDir(directoryPath), t(degree) {
        if (baseDir.back() != '/' && baseDir.back() != '\\') {
            baseDir += '/';
        }
        treeFile = baseDir + "tree_structure.txt";
        traversalFile = baseDir + "b_tree_traversal.txt";

        // Initialize tree_structure.txt if it doesn't exist
        ifstream tf(treeFile);
        if (!tf.is_open()) {
            ofstream newTreeFile(treeFile, ios::trunc);
            newTreeFile << "-1"; // Indicates an empty tree
            newTreeFile.close();
            cout << "Initialized tree_structure.txt as empty.\n";
        }
        tf.close();
    }

    // Read a node from its file
    BTreeNode readNode(const string& filepath) {
        BTreeNode node;
        ifstream file(filepath);
        if (!file.is_open()) {
            cerr << "Failed to open node file: " << filepath << endl;
            return node;
        }

        string line;
        while (getline(file, line)) {
            // Skip empty lines or separators
            if (line.empty() || line.find("----") != string::npos) continue;

            // Parse key-value pairs
            size_t pos = line.find(':');
            if (pos != string::npos) {
                string key = line.substr(0, pos);
                string value = line.substr(pos + 1);

                // Trim whitespace
                key.erase(0, key.find_first_not_of(" \t"));
                key.erase(key.find_last_not_of(" \t") + 1);
                value.erase(0, value.find_first_not_of(" \t"));
                value.erase(value.find_last_not_of(" \t") + 1);

                if (key == "key") {
                    node.keys.push_back(stoi(value));
                }
                else if (key == "data") {
                    node.data.push_back(value);
                }
                else if (key == "child") {
                    node.children.push_back(value);
                }
                else if (key == "leaf") {
                    node.leaf = (value == "true") ? true : false;
                }
            }
        }

        file.close();
        return node;
    }

    // Write a node to its file
    void writeNode(const string& filepath, const BTreeNode& node) {
        ofstream file(filepath, ios::trunc);
        if (!file.is_open()) {
            cerr << "Failed to open node file for writing: " << filepath << endl;
            return;
        }

        // Write leaf status
        file << "leaf: " << (node.leaf ? "true" : "false") << endl;

        // Write keys and data
        for (size_t i = 0; i < node.keys.size(); ++i) {
            file << "key: " << node.keys[i] << endl;
            file << "data: " << node.data[i] << endl;
            if (!node.leaf) {
                file << "child: " << node.children[i] << endl;
            }
        }
        // Write the last child if not a leaf
        if (!node.leaf && node.children.size() > node.keys.size()) {
            file << "child: " << node.children.back() << endl;
        }

        // Write separator
        file << "----------------------------" << endl;
        file.close();
    }

    // Insert a key and its associated data into the B-Tree
    void insert(int key, const string& data) {
        // Read the root file path
        ifstream tf(treeFile);
        string rootFilePath;
        if (tf.is_open()) {
            getline(tf, rootFilePath);
            tf.close();
        }
        else {
            cerr << "Failed to open tree_structure.txt.\n";
            return;
        }

        if (rootFilePath == "-1") {
            // Tree is empty, create root
            string newRootPath = baseDir + "BTreeNode_Root_" + to_string(key) + ".txt";
            BTreeNode root;
            root.leaf = true;
            root.keys.push_back(key);
            root.data.push_back(data);
            writeNode(newRootPath, root);

            // Update tree_structure.txt
            ofstream outTree(treeFile, ios::trunc);
            if (!outTree.is_open()) {
                cerr << "Failed to open tree_structure.txt for writing.\n";
                return;
            }
            outTree << newRootPath;
            outTree.close();

            return;
        }

        // Read the root node
        BTreeNode root = readNode(rootFilePath);

        // If root is full, tree grows in height
        if (root.keys.size() == 2 * t - 1) {
            // Create a new root
            string newRootPath = baseDir + "BTreeNode_Root_" + to_string(key) + ".txt";
            BTreeNode newRoot;
            newRoot.leaf = false;
            // Temporary key and data placeholders
            newRoot.keys.push_back(0);
            newRoot.data.push_back("");
            newRoot.children.push_back(rootFilePath); // Old root as first child

            // Split the old root and move one key to the new root
            splitChild(newRootPath, 0, rootFilePath);

            // Update tree_structure.txt to point to new root
            ofstream outTree(treeFile, ios::trunc);
            if (!outTree.is_open()) {
                cerr << "Failed to open tree_structure.txt for writing.\n";
                return;
            }
            outTree << newRootPath;
            outTree.close();

            // Insert the key into the B-Tree
            insertNonFull(newRootPath, key, data);
        }
        else {
            // Insert the key into the existing root
            insertNonFull(rootFilePath, key, data);
        }
    }

private:
    // Insert a key into a node that is not full
    void insertNonFull(const string& nodePath, int key, const string& data) {
        BTreeNode node = readNode(nodePath);

        // Find the location where the new key should be inserted
        int i = node.keys.size() - 1;
        while (i >= 0 && key < node.keys[i]) {
            i--;
        }
        i++;

        if (node.leaf) {
            // Insert the key into the leaf node
            node.keys.insert(node.keys.begin() + i, key);
            node.data.insert(node.data.begin() + i, data);
            writeNode(nodePath, node);
        }
        else {
            // Read the child node
            if (i >= node.children.size()) {
                cerr << "Invalid child index during insertion.\n";
                return;
            }
            string childPath = node.children[i];
            BTreeNode child = readNode(childPath);

            // If the child is full, split it
            if (child.keys.size() == 2 * t - 1) {
                splitChild(nodePath, i, childPath);
                node = readNode(nodePath); // Reload node after split

                if (key > node.keys[i]) {
                    i++;
                }
            }

            // Recurse on the appropriate child
            string updatedChildPath = node.children[i];
            insertNonFull(updatedChildPath, key, data);
        }
    }

    // Split the child of a node at index i
    void splitChild(const string& parentPath, int i, const string& childPath) {
        BTreeNode parent = readNode(parentPath);
        BTreeNode child = readNode(childPath);

        // Create a new node to store (t-1) keys of child
        BTreeNode newChild;
        newChild.leaf = child.leaf;
        for (int j = t; j < 2 * t - 1; ++j) {
            newChild.keys.push_back(child.keys[j]);
            newChild.data.push_back(child.data[j]);
        }
        if (!child.leaf) {
            for (int j = t; j < 2 * t; ++j) {
                newChild.children.push_back(child.children[j]);
            }
            child.children.resize(t);
        }

        // Reduce the number of keys in child
        child.keys.resize(t - 1);
        child.data.resize(t - 1);

        // Write the updated child to its file
        writeNode(childPath, child);

        // Create a new file for the new child
        string newChildPath = baseDir + "BTreeNode_" + to_string(newChild.keys[0]) + ".txt";
        writeNode(newChildPath, newChild);

        // Insert the new child into the parent
        parent.children.insert(parent.children.begin() + i + 1, newChildPath);
        parent.keys.insert(parent.keys.begin() + i, child.keys[t - 1]);
        parent.data.insert(parent.data.begin() + i, child.data[t - 1]);

        // Write the updated parent to its file
        writeNode(parentPath, parent);
    }

public:
    // Display the tree structure (In-order traversal)
    void displayTree() {
        ofstream outTraversal(traversalFile, ios::trunc);
        if (!outTraversal.is_open()) {
            cerr << "Failed to open traversal output file.\n";
            return;
        }

        // Read the root file path
        ifstream tf(treeFile);
        string rootFilePath;
        if (tf.is_open()) {
            getline(tf, rootFilePath);
            tf.close();
        }
        else {
            cerr << "Failed to open tree_structure.txt.\n";
            return;
        }

        if (rootFilePath == "-1") {
            cout << "The B-Tree is empty.\n";
            return;
        }

        // Perform in-order traversal
        inOrderTraversal(rootFilePath, outTraversal);

        outTraversal.close();
    }

    // Validate the B-Tree (basic validation: keys are sorted and tree structure is correct)
    bool validateTree() {
        // Read the root file path
        ifstream tf(treeFile);
        string rootFilePath;
        if (tf.is_open()) {
            getline(tf, rootFilePath);
            tf.close();
        }
        else {
            cerr << "Failed to open tree_structure.txt.\n";
            return false;
        }

        if (rootFilePath == "-1") {
            // Empty tree is valid
            return true;
        }

        // Perform BFS to ensure no cycles and proper key ordering
        queue<string> q;
        q.push(rootFilePath);
        unordered_set<string> visited;

        while (!q.empty()) {
            string currentPath = q.front();
            q.pop();

            if (visited.find(currentPath) != visited.end()) {
                cerr << "Cycle detected at node: " << currentPath << endl;
                return false;
            }
            visited.insert(currentPath);

            BTreeNode node = readNode(currentPath);

            // Check if keys are sorted
            for (size_t i = 1; i < node.keys.size(); ++i) {
                if (node.keys[i] <= node.keys[i - 1]) {
                    cerr << "Keys are not sorted in node: " << currentPath << endl;
                    return false;
                }
            }

            // Enqueue children
            for (const auto& childPath : node.children) {
                if (childPath != "-1") {
                    q.push(childPath);
                }
            }
        }

        return true;
    }

private:
    // In-order traversal helper function
    void inOrderTraversal(const string& nodePath, ofstream& outFile) {
        if (nodePath == "-1") return;

        BTreeNode node = readNode(nodePath);

        for (size_t i = 0; i < node.keys.size(); ++i) {
            // Traverse the subtree before the key
            if (!node.leaf && i < node.children.size()) {
                inOrderTraversal(node.children[i], outFile);
            }

            // Visit the key
            outFile << "Key: " << node.keys[i] << " | Data: " << node.data[i] << "\n";
            cout << "Key: " << node.keys[i] << " | Data: " << node.data[i] << "\n";
        }

        // Traverse the subtree after the last key
        if (!node.leaf && node.children.size() > node.keys.size()) {
            inOrderTraversal(node.children.back(), outFile);
        }
    }
};

#endif // BTREE_H
