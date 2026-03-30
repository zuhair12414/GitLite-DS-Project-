// RBTree.h
#ifndef RBTREE_H
#define RBTREE_H
#include <iostream>
#include <fstream>
#include <vector>
#include <sstream>
#include <queue>
#include <unordered_set>
#include <windows.h> 
#include <iomanip>   
#include <stack>
#include <cstdio>    
#include "custom_string.h"


using namespace std;

struct Node {
    int key;                // Key of the node
    string color;           // Color of the node ("red" or "black")
    string data;            // Data associated with the node (row data from CSV)
    string parent;          // File path of the parent node
    string left;            // File path of the left child node
    string right;           // File path of the right child node

    // Constructor with default values
    Node(int k = -1, string c = "red", string d = "", string p = "-1", string l = "-1", string r = "-1")
        : key(k), color(c), data(d), parent(p), left(l), right(r) {}
};

// Class representing the Red-Black Tree
class RedBlackTree {
private:
    string baseDir;           // Base directory path (Used For Branching)
    string treeFile;          // Path to tree_structure.txt (For Cross-Accessing)
    string traversalFile;

public:
    RedBlackTree(string directoryPath) {
        baseDir = directoryPath;
        if (baseDir.back() != '/' && baseDir.back() != '\\') {
            baseDir += '/';
        }
        treeFile = baseDir + "tree_structure.txt";
        traversalFile = baseDir + "tree.structure.txt";

        ifstream tf(treeFile);
        if (!tf.is_open()) {
            ofstream newTreeFile(treeFile, ios::trunc);
            newTreeFile << "-1"; // Empty Tree
            newTreeFile.close();
        }
        tf.close();
    }

    string getTreeFile() const { return treeFile; }

    Node readNode(const string& filepath) {
        Node node;
        ifstream file(filepath);
        if (!file.is_open()) {
            return node;
        }

        string line;
        while (getline(file, line)) {
            size_t start = line.find_first_not_of(" \t");
            size_t end = line.find_last_not_of(" \t");  //Traverses The File To Find The Last Character Marking The End
            if (start == string::npos || end == string::npos) continue;
            string trimmedLine = line.substr(start, end - start + 1);

            // Parse key-value pairs
            size_t pos = trimmedLine.find(':');
            if (pos != string::npos) {
                string key = trimmedLine.substr(0, pos);
                string value = trimmedLine.substr(pos + 1); //Extracts The Value From The Key-Value Pair

                key.erase(key.find_last_not_of(" \t") + 1);
                value.erase(0, value.find_first_not_of(" \t")); //Removing Leading Spaces
                value.erase(value.find_last_not_of(" \t") + 1);

                if (key == "key") {
                    node.key = stoi(value);
                }
                else if (key == "color") {
                    node.color = value;
                }
                else if (key == "data") {
                    node.data = value;
                }
                else if (key == "parent") {         //Extracting Out Data & Storing In Node Object
                    node.parent = value;
                }
                else if (key == "left") {
                    node.left = value;
                }
                else if (key == "right") {
                    node.right = value;
                }
            }
        }

        file.close();
        return node;
    }

    void writeNode(const string& filepath, const Node& node) {
        ofstream file(filepath, ios::trunc); //Truncate Used To Clear The File Before Writing
        if (!file.is_open()) {
            return;
        }

        file << "key: " << node.key << endl;
        file << "color: " << node.color << endl;
        file << "data: " << node.data << endl;
        file << "parent: " << node.parent << endl;
        file << "left: " << node.left << endl;
        file << "right: " << node.right << endl;
        file << "----------------------------" << endl;
        file.close();
    }

    void updateParentChild(const string& parentFilePath, const string& childFilePath, const string& side) {
        if (parentFilePath == "-1") {
            return; //No parent case for root, which means no need to check 
        }

        Node parent = readNode(parentFilePath); //Extracts Filepath & The Keys
        int childKey = getKeyFromPath(childFilePath);

        if (side == "left") {
            parent.left = childFilePath; //Updating The Left Child, In Case Of Left Child
        }
        else if (side == "right") {
            parent.right = childFilePath; //Updating The Right Child, In Case Of Right Child
        }
        writeNode(parentFilePath, parent); //Write Changes In The Actual File
    }

    int getKeyFromPath(const string& filepath) {
        Node node = readNode(filepath);
        return node.key;
    }

    void leftRotate(const string& xFilePath) {
        Node x = readNode(xFilePath); // X represents the node to be rotated
        if (x.right == "-1") {
            return;
        }

        string yFilePath = x.right;
        Node y = readNode(yFilePath); // Y represents the right child of X

        // Move y's left subtree to x's right subtree
        x.right = y.left;
        writeNode(xFilePath, x);

        if (y.left != "-1") {
            Node yLeft = readNode(y.left);
            yLeft.parent = xFilePath;
            writeNode(y.left, yLeft);
        }

        // Link y's parent to x's parent
        y.parent = x.parent;
        if (x.parent != "-1") {
            Node parent = readNode(x.parent);
            if (parent.left == xFilePath) {
                parent.left = yFilePath;
            }
            else if (parent.right == xFilePath) {
                parent.right = yFilePath;
            }
            writeNode(x.parent, parent);
        }
        else {
            // x was root, update tree_structure.txt to y
            ofstream outTree(treeFile, ios::trunc);
            if (!outTree.is_open()) {
                return;
            }
            outTree << yFilePath;
            outTree.close();
        }

        y.left = xFilePath;
        x.parent = yFilePath;
        writeNode(xFilePath, x);
        writeNode(yFilePath, y);
    }

    void rightRotate(const string& yFilePath) {
        Node y = readNode(yFilePath);
        if (y.left == "-1") {
            return;
        }

        string xFilePath = y.left;
        Node x = readNode(xFilePath);

        // Turn x's right subtree into y's left subtree
        y.left = x.right;
        writeNode(yFilePath, y);

        if (x.right != "-1") {
            Node xRight = readNode(x.right);
            xRight.parent = yFilePath;
            writeNode(x.right, xRight);
        }

        // Link x's parent to y's parent
        x.parent = y.parent;
        if (y.parent != "-1") {
            Node parent = readNode(y.parent);
            if (parent.left == yFilePath) {
                parent.left = xFilePath;
            }
            else if (parent.right == yFilePath) {
                parent.right = xFilePath;
            }
            writeNode(y.parent, parent);
        }
        else {
            // y was root, update tree_structure.txt to x
            ofstream outTree(treeFile, ios::trunc);
            if (!outTree.is_open()) {
                return;
            }
            outTree << xFilePath;
            outTree.close();
        }

        // Put y on x's right
        x.right = yFilePath;
        y.parent = xFilePath;
        writeNode(yFilePath, y);
        writeNode(xFilePath, x);
    }


    void insert(int key, const string& data) {
        ifstream tf(treeFile);
        string rootFilePath = "-1";
        if (tf.is_open()) {
            getline(tf, rootFilePath);
            tf.close();
        }
        else {
            return;
        }

        if (rootFilePath == "-1") {
            // Tree is empty, insert as root
            string newRootPath = baseDir + "RBTreeNode_Root " + to_string(key) + ".txt";
            Node newRoot(key, "black", data, "-1", "-1", "-1");
            writeNode(newRootPath, newRoot);

            ofstream outTree(treeFile, ios::trunc);
            if (!outTree.is_open()) {
                return;
            }
            outTree << newRootPath;
            outTree.close();

            return;
        }

        string existingNodePath = baseDir + "RBTreeNode " + to_string(key) + ".txt";
        ifstream existingNodeFile(existingNodePath);
        if (existingNodeFile.is_open()) {
            // Duplicate key found, append data
            existingNodeFile.close();
            Node existingNode = readNode(existingNodePath);
            existingNode.data += " | " + data; // Append with a separator
            writeNode(existingNodePath, existingNode);
            return;
        }

        Node currentNode = readNode(rootFilePath);
        string currentFilePath = rootFilePath;
        string side = "";
        int traversalSteps = 0;
        unordered_set<string> visitedNodesDuringTraversal;

        while (true) {
            traversalSteps++;
            if (traversalSteps > 1000) { // Arbitrary limit to prevent infinite loops
                return;
            }

            if (visitedNodesDuringTraversal.find(currentFilePath) != visitedNodesDuringTraversal.end()) {
                return;
            }
            visitedNodesDuringTraversal.insert(currentFilePath);

            if (key < currentNode.key) {
                if (currentNode.left == "-1") {
                    side = "left";
                    break;
                }
                else {
                    currentFilePath = currentNode.left;
                    currentNode = readNode(currentFilePath);
                }
            }
            else { // key > currentNode.key (duplicates handled earlier)
                if (currentNode.right == "-1") {
                    side = "right";
                    break;
                }
                else {
                    currentFilePath = currentNode.right;
                    currentNode = readNode(currentFilePath);
                }
            }
        }

        string newNodePath = baseDir + "RBTreeNode " + to_string(key) + ".txt";
        Node newNode(key, "red", data, currentFilePath, "-1", "-1");
        writeNode(newNodePath, newNode);

        // Update parent node's left or right child with new node's file path
        updateParentChild(currentFilePath, newNodePath, side);

        // Balance the tree starting from the newly inserted node
        balanceInsert(newNodePath, key);
    }

    void balanceInsert(string nodeFilePath, int key) {
        Node node = readNode(nodeFilePath);

        int iteration = 0;
        const int MAX_ITERATIONS = 1000;
        while (node.parent != "-1") {
            if (++iteration > MAX_ITERATIONS) {
                break;
            }

            Node parent = readNode(node.parent);
            if (parent.color == "black") {
                break;
            }

            if (parent.parent == "-1") {
                parent.color = "black";
                writeNode(node.parent, parent);
                break;
            }

            Node grandParent = readNode(parent.parent);
            bool isParentLeft = (grandParent.left == node.parent);

            string uncleFilePath = isParentLeft ? grandParent.right : grandParent.left;
            Node uncle;
            bool uncleExists = false;

            if (uncleFilePath != "-1") {
                uncle = readNode(uncleFilePath);
                if (uncle.key != -1 && uncle.color == "red") {
                    uncleExists = true;
                }
            }

            if (uncleExists) {
                // Case 1: Uncle is red
                parent.color = "black";
                uncle.color = "black";
                grandParent.color = "red";
                writeNode(node.parent, parent);
                writeNode(uncleFilePath, uncle);
                writeNode(parent.parent, grandParent);
                node = grandParent;
            }
            else {
                // Uncle is black
                if (isParentLeft) {
                    if (key > parent.key) {
                        // Case 2: Node is right child
                        leftRotate(parent.parent);
                        parent = readNode(node.parent); // Update parent after rotation
                    }
                    // Case 3: Node is left child
                    parent.color = "black";
                    grandParent.color = "red";
                    writeNode(node.parent, parent);
                    writeNode(parent.parent, grandParent);
                    rightRotate(parent.parent);
                }
                else {
                    if (key < parent.key) {
                        // Case 2: Node is left child
                        rightRotate(parent.parent);
                        parent = readNode(node.parent); // Update parent after rotation
                    }
                    // Case 3: Node is right child
                    parent.color = "black";
                    grandParent.color = "red";
                    writeNode(node.parent, parent);
                    writeNode(parent.parent, grandParent);
                    leftRotate(parent.parent);
                }
            }
        }

        // Ensure root is black
        ifstream tf(treeFile);
        string rootFilePath = "-1";
        if (tf.is_open()) {
            getline(tf, rootFilePath);
            tf.close();
        }

        if (rootFilePath != "-1") {
            Node root = readNode(rootFilePath);
            if (root.color != "black") {
                root.color = "black";
                writeNode(rootFilePath, root);
            }
        }
    }

    // Display the tree structure (In-order traversal)
    void displayTree() {
        ofstream outTraversal(traversalFile + "_InOrder.txt", ios::trunc);
        if (!outTraversal.is_open()) {
            return;
        }

        ifstream tf(treeFile);
        string rootFilePath = "-1";
        if (tf.is_open()) {
            getline(tf, rootFilePath);
            tf.close();
        }

        if (rootFilePath == "-1") {
            return;
        }

        // Recursive in-order traversal using a stack
        stack<string> stackNodes;
        string currentFilePath = rootFilePath;

        while (!stackNodes.empty() || currentFilePath != "-1") {
            while (currentFilePath != "-1") {
                stackNodes.push(currentFilePath);
                Node currentNode = readNode(currentFilePath);
                currentFilePath = currentNode.left;
            }

            if (stackNodes.empty()) break;

            currentFilePath = stackNodes.top();
            stackNodes.pop();

            Node node = readNode(currentFilePath);
            outTraversal << "Key: " << node.key << " | Color: " << node.color << "\n";
            outTraversal << "    Data: " << node.data << "\n";

            Node currentNode = readNode(currentFilePath);
            currentFilePath = currentNode.right;
        }

        outTraversal.close();
    }

    bool validateTree() {
        ifstream tf(treeFile);
        string rootFilePath = "-1";
        if (tf.is_open()) {
            getline(tf, rootFilePath);
            tf.close();
        }
        else {
            return false;
        }

        if (rootFilePath == "-1") {
            return true;
        }

        // BFS to detect cycles
        queue<string> q;
        q.push(rootFilePath);
        unordered_set<string> visited;

        bool isValid = true;

        while (!q.empty()) {
            string currentFilePath = q.front();
            q.pop();

            if (visited.find(currentFilePath) != visited.end()) {
                isValid = false;
                break;
            }

            visited.insert(currentFilePath);

            Node currentNode = readNode(currentFilePath);

            if (currentNode.left != "-1") q.push(currentNode.left);
            if (currentNode.right != "-1") q.push(currentNode.right);
        }

        return isValid;
    }

    // Delete a node from the tree
    void deleteNode(int key) {
        // Read the root file path from tree_structure.txt
        ifstream tf(treeFile);
        string rootFilePath = "-1";
        if (tf.is_open()) {
            getline(tf, rootFilePath);
            tf.close();
        }
        else {
            return;
        }

        if (rootFilePath == "-1") {
            return;
        }

        // Construct the node file path
        string nodeFilePath = baseDir + "RBTreeNode " + to_string(key) + ".txt";
        ifstream nodeFile(nodeFilePath);
        if (!nodeFile.is_open()) {
            return;
        }
        nodeFile.close();

        // Traverse the tree to find the node to remove
        Node currentNode = readNode(rootFilePath);
        string currentFilePath = rootFilePath;
        string side = "";
        int traversalSteps = 0;
        unordered_set<string> visitedNodesDuringTraversal;

        while (true) {
            traversalSteps++;
            if (traversalSteps > 1000) { // Arbitrary limit to prevent infinite loops
                return;
            }

            if (visitedNodesDuringTraversal.find(currentFilePath) != visitedNodesDuringTraversal.end()) {
                return;
            }
            visitedNodesDuringTraversal.insert(currentFilePath);

            if (key < currentNode.key) {
                if (currentNode.left == "-1") {
                    return;
                }
                else {
                    currentFilePath = currentNode.left;
                    currentNode = readNode(currentFilePath);
                }
            }
            else if (key > currentNode.key) {
                if (currentNode.right == "-1") {
                    return;
                }
                else {
                    currentFilePath = currentNode.right;
                    currentNode = readNode(currentFilePath);
                }
            }
            else {
                // Node found
                break;
            }
        }

        Node nodeToDelete = readNode(currentFilePath);

        // Case 1: Node has two children
        if (nodeToDelete.left != "-1" && nodeToDelete.right != "-1") {
            // Find in-order successor (minimum in the right subtree)
            string successorPath = findMin(nodeToDelete.right);
            Node successor = readNode(successorPath);

            // Swap key and data with successor
            swap(nodeToDelete.key, successor.key);
            swap(nodeToDelete.data, successor.data);

            // Write the swapped data back to the files
            writeNode(currentFilePath, nodeToDelete);
            writeNode(successorPath, successor);

            // Rename the successor file to match the new key
            string newSuccessorPath = baseDir + "RBTreeNode " + to_string(successor.key) + ".txt";

            // Check if a file with the new key already exists to prevent overwrite
            ifstream checkFile(newSuccessorPath);
            if (checkFile.is_open()) {
                checkFile.close();
                return;
            }
            checkFile.close();

            if (rename(successorPath.c_str(), newSuccessorPath.c_str()) != 0) {
                return;
            }

            // Recursively delete the successor node using its new key
            deleteNode(successor.key);
            return;
        }

        // Case 2 & 3: Node has at most one child
        string childPath = (nodeToDelete.left != "-1") ? nodeToDelete.left : nodeToDelete.right;
        Node child = (childPath != "-1") ? readNode(childPath) : Node();

        // Replace node with its child
        if (nodeToDelete.parent != "-1") {
            Node parent = readNode(nodeToDelete.parent);
            if (parent.left == currentFilePath) {
                parent.left = childPath;
            }
            else {
                parent.right = childPath;
            }
            writeNode(nodeToDelete.parent, parent);
        }
        else {
            // Node is root
            ofstream outTree(treeFile, ios::trunc);
            if (!outTree.is_open()) {
                return;
            }
            outTree << childPath;
            outTree.close();
        }

        if (childPath != "-1") {
            child.parent = nodeToDelete.parent;
            writeNode(childPath, child);
        }

        // If the node to delete is black, fix up the tree
        if (nodeToDelete.color == "black") {
            fixDelete(childPath, nodeToDelete.parent);
        }

        // Delete the node file from the directory
        remove(nodeFilePath.c_str());
    }

    string findMin(const string& nodeFilePath) {
        string currentPath = nodeFilePath;
        Node currentNode = readNode(currentPath);
        while (currentNode.left != "-1") {
            currentPath = currentNode.left;
            currentNode = readNode(currentPath);
        }
        return currentPath;
    }

    // Helper function to fix up the tree after deletion to maintain Red-Black properties
    void fixDelete(string xPath, string xParentPath) {
        // While x is not the root and x is black
        while (xPath != treeFile && xPath != "-1") { // Assuming treeFile holds the root path
            Node x = readNode(xPath);
            if (x.color == "red") {
                x.color = "black";
                writeNode(xPath, x);
                break;
            }

            // Find sibling
            Node xParent = readNode(xParentPath);
            string siblingPath = (xParent.left == xPath) ? xParent.right : xParent.left;
            if (siblingPath == "-1") {
                xPath = xParentPath;
                xParentPath = xParent.parent;
                continue;
            }
            Node sibling = readNode(siblingPath);

            if (sibling.color == "red") {
                // Case 1: Sibling is red
                sibling.color = "black";
                xParent.color = "red";
                writeNode(siblingPath, sibling);
                writeNode(xParentPath, xParent);
                if (xParent.left == siblingPath) {
                    leftRotate(xParentPath);
                }
                else {
                    rightRotate(xParentPath);
                }
                sibling = readNode(siblingPath); // Update sibling after rotation
            }

            // Now, sibling is black
            bool hasRedChild = false;
            Node leftChild = (sibling.left != "-1") ? readNode(sibling.left) : Node();
            Node rightChild = (sibling.right != "-1") ? readNode(sibling.right) : Node();

            if ((sibling.left != "-1" && leftChild.color == "red") ||
                (sibling.right != "-1" && rightChild.color == "red")) {
                hasRedChild = true;
            }

            if (xParent.left == siblingPath) {
                // Sibling is left child
                if (sibling.right != "-1" && rightChild.color == "red") {
                    // Case 2: Sibling's right child is red
                    sibling.color = xParent.color;
                    xParent.color = "black";
                    if (rightChild.key != -1) rightChild.color = "black";
                    writeNode(siblingPath, sibling);
                    writeNode(xParentPath, xParent);
                    if (sibling.right != "-1") writeNode(sibling.right, rightChild);
                    leftRotate(xParentPath);
                    break;
                }
                else {
                    if (sibling.left != "-1" && leftChild.color == "red") {
                        // Case 3: Sibling's left child is red
                        sibling.color = "red";
                        leftChild.color = "black";
                        writeNode(siblingPath, sibling);
                        writeNode(sibling.left, leftChild);
                        rightRotate(siblingPath);
                        sibling = readNode(siblingPath);
                    }

                    // Case 4: Sibling's right child is black
                    sibling.color = xParent.color;
                    xParent.color = "black";
                    if (sibling.right != "-1") {
                        Node siblingRight = readNode(sibling.right);
                        siblingRight.color = "black";
                        writeNode(sibling.right, siblingRight);
                    }
                    writeNode(siblingPath, sibling);
                    leftRotate(xParentPath);
                    break;
                }
            }
            else {
                // Sibling is right child
                if (sibling.left != "-1" && leftChild.color == "red") {
                    // Case 2: Sibling's left child is red
                    sibling.color = xParent.color;
                    xParent.color = "black";
                    if (leftChild.key != -1) leftChild.color = "black";
                    writeNode(siblingPath, sibling);
                    writeNode(sibling.left, leftChild);
                    rightRotate(xParentPath);
                    break;
                }
                else {
                    if (sibling.right != "-1" && rightChild.color == "red") {
                        // Case 3: Sibling's right child is red
                        sibling.color = "red";
                        rightChild.color = "black";
                        writeNode(siblingPath, sibling);
                        writeNode(sibling.right, rightChild);
                        leftRotate(siblingPath);
                        sibling = readNode(siblingPath);
                    }

                    // Case 4: Sibling's left child is black
                    sibling.color = xParent.color;
                    xParent.color = "black";
                    if (sibling.left != "-1") {
                        Node siblingLeft = readNode(sibling.left);
                        siblingLeft.color = "black";
                        writeNode(sibling.left, siblingLeft);
                    }
                    writeNode(siblingPath, sibling);
                    rightRotate(xParentPath);
                    break;
                }
            }
        }

        // Ensure root is black
        ifstream tf(treeFile);
        string rootFilePath = "-1";
        if (tf.is_open()) {
            getline(tf, rootFilePath);
            tf.close();
        }

        if (rootFilePath != "-1") {
            Node root = readNode(rootFilePath);
            if (root.color != "black") {
                root.color = "black";
                writeNode(rootFilePath, root);
            }
        }
    }

    // Update a node's data based on the key
    void update(int key, const string& data) {
        ifstream tf(treeFile);
        string rootFilePath = "-1";
        if (tf.is_open()) {
            getline(tf, rootFilePath);
            tf.close();
        }
        else {
            return;
        }

        if (rootFilePath == "-1") {
            return;
        }

        // Check if the key exists
        string nodeFilePath = baseDir + "RBTreeNode " + to_string(key) + ".txt";
        ifstream nodeFile(nodeFilePath);
        if (!nodeFile.is_open()) {
            return;
        }

        // Update the node's data
        Node node = readNode(nodeFilePath);
        node.data = data;
        writeNode(nodeFilePath, node);
    }

};

#endif // RBTREE_H
