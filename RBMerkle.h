#ifndef RBTREE_H
#define RBTREE_H

#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <sstream>
#include <queue>
#include <unordered_set>
#include <iomanip>   // For std::setw
#include <stack>
#include <algorithm> // For std::remove_if
#include <openssl/sha.h> // For SHA-256 hashing

using namespace std;

// Structure representing each node in the Red-Black Tree
struct Node {
    int key;                // Key of the node
    string color;           // Color of the node ("red" or "black")
    string data;            // Data associated with the node (e.g., CSV row)
    string parent;          // File path of the parent node
    string left;            // File path of the left child node
    string right;           // File path of the right child node
    string hash;            // SHA-256 hash of the node's data and children's hashes

    // Constructor with default values
    Node(int k = -1, string c = "red", string d = "", string p = "-1", string l = "-1", string r = "-1", string h = "")
        : key(k), color(c), data(d), parent(p), left(l), right(r), hash(h) {}
};

// Class representing the Red-Black Tree with Merkle Tree integration
class RedBlackTree {
private:
    string baseDir;           // Base directory path for node files
    string treeFile;          // Path to tree_structure.txt (stores root node path)

    // Helper function to generate SHA-256 hash of a given input string
    string generateSHA256(const string& input) {
        unsigned char hash[SHA256_DIGEST_LENGTH];
        SHA256_CTX sha256;

        if (!SHA256_Init(&sha256)) {
            throw runtime_error("Failed to initialize SHA256 context");
        }
        if (!SHA256_Update(&sha256, input.c_str(), input.size())) {
            throw runtime_error("Failed to update SHA256 hash");
        }
        if (!SHA256_Final(hash, &sha256)) {
            throw runtime_error("Failed to finalize SHA256 hash");
        }

        // Convert hash bytes to hexadecimal string
        stringstream ss;
        for (int i = 0; i < SHA256_DIGEST_LENGTH; ++i) {
            ss << hex << setw(2) << setfill('0') << (int)hash[i];
        }
        return ss.str();
    }

    // Helper function to compute the hash of a node based on its data and children's hashes
    string computeNodeHash(const Node& node) {
        string toHash = to_string(node.key) + node.color + node.data;

        if (node.left != "-1") {
            Node leftChild = readNode(node.left);
            toHash += leftChild.hash;
        }
        if (node.right != "-1") {
            Node rightChild = readNode(node.right);
            toHash += rightChild.hash;
        }

        return generateSHA256(toHash);
    }

    // Helper function to read a node's details from its file
    Node readNode(const string& filepath) {
        Node node;
        ifstream file(filepath);
        if (!file.is_open()) {
            cout << "Failed to open node file: " << filepath << endl;
            return node;
        }

        string line;
        while (getline(file, line)) {
            // Trim leading/trailing spaces
            size_t start = line.find_first_not_of(" \t");
            size_t end = line.find_last_not_of(" \t");
            if (start == string::npos || end == string::npos) continue;
            string trimmedLine = line.substr(start, end - start + 1);

            // Parse key-value pairs
            size_t pos = trimmedLine.find(':');
            if (pos != string::npos) {
                string keyStr = trimmedLine.substr(0, pos);
                string value = trimmedLine.substr(pos + 1);

                // Trim spaces
                keyStr.erase(keyStr.find_last_not_of(" \t") + 1);
                value.erase(0, value.find_first_not_of(" \t"));
                value.erase(value.find_last_not_of(" \t") + 1);

                if (keyStr == "key") {
                    node.key = stoi(value);
                }
                else if (keyStr == "color") {
                    node.color = value;
                }
                else if (keyStr == "data") {
                    node.data = value;
                }
                else if (keyStr == "parent") {
                    node.parent = value;
                }
                else if (keyStr == "left") {
                    node.left = value;
                }
                else if (keyStr == "right") {
                    node.right = value;
                }
                else if (keyStr == "hash") {
                    node.hash = value;
                }
            }
        }

        file.close();
        return node;
    }

    // Helper function to write a node's details to its file
    void writeNode(const string& filepath, const Node& node) {
        ofstream file(filepath, ios::trunc);
        if (!file.is_open()) {
            cout << "Failed to open node file for writing: " << filepath << endl;
            return;
        }

        file << "key: " << node.key << endl;
        file << "color: " << node.color << endl;
        file << "data: " << node.data << endl;
        file << "parent: " << node.parent << endl;
        file << "left: " << node.left << endl;
        file << "right: " << node.right << endl;
        file << "hash: " << node.hash << endl;
        file << "----------------------------" << endl;
        file.close();

        cout << "DEBUG: Wrote Node - Key: " << node.key << ", Color: " << node.color
            << ", Data: " << node.data << ", Parent: " << node.parent
            << ", Left: " << node.left << ", Right: " << node.right
            << ", Hash: " << node.hash << endl;
    }

    // Helper function to update a parent's child reference
    void updateParentChild(const string& parentFilePath, const string& childFilePath, const string& side) {
        if (parentFilePath == "-1") {
            // No parent (shouldn't happen for non-root nodes)
            return;
        }

        Node parent = readNode(parentFilePath);
        int childKey = getKeyFromPath(childFilePath);

        if (side == "left") {
            parent.left = childFilePath;
            cout << "DEBUG: Updated left child of node " << parent.key << " to " << childKey << ".\n";
        }
        else if (side == "right") {
            parent.right = childFilePath;
            cout << "DEBUG: Updated right child of node " << parent.key << " to " << childKey << ".\n";
        }
        writeNode(parentFilePath, parent);
    }

    // Extract key from node file path
    int getKeyFromPath(const string& filepath) {
        if (filepath == "-1") return -1;
        Node node = readNode(filepath);
        return node.key;
    }

    // Left rotation
    void leftRotate(const string& xFilePath) {
        cout << "DEBUG: Performing left rotation on node with file path " << xFilePath << ".\n";
        Node x = readNode(xFilePath);
        if (x.right == "-1") {
            cout << "DEBUG: Left rotation not possible as right child is -1.\n";
            return;
        }

        string yFilePath = x.right;
        Node y = readNode(yFilePath);

        // Turn y's left subtree into x's right subtree
        x.right = y.left;
        writeNode(xFilePath, x);

        if (y.left != "-1") {
            Node yLeft = readNode(y.left);
            yLeft.parent = xFilePath;
            writeNode(y.left, yLeft);
            cout << "DEBUG: Updated parent of y's left child (" << yLeft.key << ") to " << x.key << ".\n";
        }

        // Link y's parent to x's parent
        y.parent = x.parent;
        if (x.parent != "-1") {
            Node parent = readNode(x.parent);
            if (parent.left == xFilePath) {
                parent.left = yFilePath;
                cout << "DEBUG: y (" << y.key << ") is now the left child of parent (" << parent.key << ").\n";
            }
            else if (parent.right == xFilePath) {
                parent.right = yFilePath;
                cout << "DEBUG: y (" << y.key << ") is now the right child of parent (" << parent.key << ").\n";
            }
            writeNode(x.parent, parent);
        }
        else {
            // x was root, update tree_structure.txt to y
            ofstream outTree(treeFile, ios::trunc);
            if (!outTree.is_open()) {
                cout << "Failed to open tree_structure.txt for writing.\n";
                return;
            }
            outTree << yFilePath;
            outTree.close();
            cout << "DEBUG: Updated tree_structure.txt to new root y (" << y.key << ").\n";
        }

        // Put x on y's left
        y.left = xFilePath;
        x.parent = yFilePath;
        writeNode(xFilePath, x);
        writeNode(yFilePath, y);
        cout << "DEBUG: Left rotation complete. y (" << y.key << ") is now the parent of x (" << x.key << ").\n";

        // Update hashes after rotation
        updateHashesUpwards(xFilePath);
        updateHashesUpwards(yFilePath);
    }

    // Right rotation
    void rightRotate(const string& yFilePath) {
        cout << "DEBUG: Performing right rotation on node with file path " << yFilePath << ".\n";
        Node y = readNode(yFilePath);
        if (y.left == "-1") {
            cout << "DEBUG: Right rotation not possible as left child is -1.\n";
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
            cout << "DEBUG: Updated parent of x's right child (" << xRight.key << ") to " << y.key << ".\n";
        }

        // Link x's parent to y's parent
        x.parent = y.parent;
        if (y.parent != "-1") {
            Node parent = readNode(y.parent);
            if (parent.left == yFilePath) {
                parent.left = xFilePath;
                cout << "DEBUG: x (" << x.key << ") is now the left child of parent (" << parent.key << ").\n";
            }
            else if (parent.right == yFilePath) {
                parent.right = xFilePath;
                cout << "DEBUG: x (" << x.key << ") is now the right child of parent (" << parent.key << ").\n";
            }
            writeNode(y.parent, parent);
        }
        else {
            // y was root, update tree_structure.txt to x
            ofstream outTree(treeFile, ios::trunc);
            if (!outTree.is_open()) {
                cout << "Failed to open tree_structure.txt for writing.\n";
                return;
            }
            outTree << xFilePath;
            outTree.close();
            cout << "DEBUG: Updated tree_structure.txt to new root x (" << x.key << ").\n";
        }

        // Put y on x's right
        x.right = yFilePath;
        y.parent = xFilePath;
        writeNode(yFilePath, y);
        writeNode(xFilePath, x);
        cout << "DEBUG: Right rotation complete. x (" << x.key << ") is now the parent of y (" << y.key << ").\n";

        // Update hashes after rotation
        updateHashesUpwards(yFilePath);
        updateHashesUpwards(xFilePath);
    }

    // Insert function with duplicate key handling
    void insert(int key, const string& data) {
        cout << "DEBUG: Inserting key " << key << " with data \"" << data << "\".\n";

        ifstream tf(treeFile);
        string rootFilePath = "-1";
        if (tf.is_open()) {
            getline(tf, rootFilePath);
            tf.close();
        }
        else {
            cout << "Failed to open tree_structure.txt.\n";
            return;
        }

        if (rootFilePath == "-1") {
            // Tree is empty, insert as root
            string newRootPath = baseDir + "RBTreeNode " + to_string(key) + ".txt";
            Node newRoot(key, "black", data, "-1", "-1", "-1");
            newRoot.hash = computeNodeHash(newRoot);
            writeNode(newRootPath, newRoot);

            ofstream outTree(treeFile, ios::trunc);
            if (!outTree.is_open()) {
                cout << "Failed to open tree_structure.txt for writing.\n";
                return;
            }
            outTree << newRootPath;
            outTree.close();

            cout << "DEBUG: Inserted root node with key " << key << ".\n";
            return;
        }

        // Check if the key already exists
        string existingNodePath = baseDir + "RBTreeNode " + to_string(key) + ".txt";
        ifstream existingNodeFile(existingNodePath);
        if (existingNodeFile.is_open()) {
            // Duplicate key found, append data
            existingNodeFile.close();
            Node existingNode = readNode(existingNodePath);
            existingNode.data += " | " + data; // Append with a separator
            existingNode.hash = computeNodeHash(existingNode);
            writeNode(existingNodePath, existingNode);
            cout << "DEBUG: Duplicate key " << key << " detected. Appended data to existing node.\n";

            // Update hashes upwards from parent
            updateHashesUpwards(existingNode.parent);
            return;
        }

        // Traverse the tree to find the insertion point
        Node currentNode = readNode(rootFilePath);
        string currentFilePath = rootFilePath;
        string side = "";
        int traversalSteps = 0;
        unordered_set<string> visitedNodesDuringTraversal;

        while (true) {
            traversalSteps++;
            if (traversalSteps > 1000) { // Arbitrary limit to prevent infinite loops
                cout << "ERROR: Traversal exceeded maximum steps. Possible cycle detected.\n";
                return;
            }

            if (visitedNodesDuringTraversal.find(currentFilePath) != visitedNodesDuringTraversal.end()) {
                cout << "ERROR: Detected cycle during traversal at node file: " << currentFilePath << "\n";
                return;
            }
            visitedNodesDuringTraversal.insert(currentFilePath);

            cout << "DEBUG: Traversal Step " << traversalSteps << " - Current Node Key: " << currentNode.key << "\n";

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

        // Insert the new node
        string newNodePath = baseDir + "RBTreeNode " + to_string(key) + ".txt";
        Node newNode(key, "red", data, currentFilePath, "-1", "-1");
        newNode.hash = computeNodeHash(newNode);
        writeNode(newNodePath, newNode);

        // Update parent node's left or right child with new node's file path
        updateParentChild(currentFilePath, newNodePath, side);

        cout << "DEBUG: Inserted node with key " << key << " as " << side << " child of key " << currentNode.key << ".\n";

        // Balance the tree starting from the newly inserted node
        balanceInsert(newNodePath, key);

        // Update hashes upwards from the new node's parent
        updateHashesUpwards(newNode.parent);
    }

    // Helper function to update hashes upwards from a given node
    void updateHashesUpwards(const string& nodeFilePath) {
        if (nodeFilePath == "-1") return;

        Node node = readNode(nodeFilePath);
        string oldHash = node.hash;
        node.hash = computeNodeHash(node);
        writeNode(nodeFilePath, node);

        if (node.hash != oldHash && node.parent != "-1") {
            updateHashesUpwards(node.parent);
        }
    }

    // Helper function to find the minimum node in a subtree
    string findMin(const string& nodeFilePath) {
        string currentPath = nodeFilePath;
        Node currentNode = readNode(currentPath);
        while (currentNode.left != "-1") {
            currentPath = currentNode.left;
            currentNode = readNode(currentPath);
        }
        return currentPath;
    }

    // Helper function to fix up the tree after insertion to maintain Red-Black properties
    void balanceInsert(string nodeFilePath, int key) {
        cout << "DEBUG: Starting balanceInsert for node with key " << key << ".\n";
        Node node = readNode(nodeFilePath);

        int iteration = 0;
        const int MAX_ITERATIONS = 1000;
        while (node.parent != "-1") {
            if (++iteration > MAX_ITERATIONS) {
                cout << "ERROR: balanceInsert exceeded maximum iterations. Possible loop.\n";
                break;
            }

            Node parent = readNode(node.parent);
            if (parent.color == "black") {
                cout << "DEBUG: Parent node " << parent.key << " is black. No balancing needed.\n";
                break;
            }

            if (parent.parent == "-1") {
                parent.color = "black";
                writeNode(node.parent, parent);
                cout << "DEBUG: Parent " << parent.key << " was root and is now black.\n";
                break;
            }

            Node grandParent = readNode(parent.parent);
            bool isParentLeft = (grandParent.left == parent.parent);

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
                cout << "DEBUG: Case 1 - Recolored parent and uncle to black, grandparent to red.\n";
                node = grandParent;
            }
            else {
                // Uncle is black
                if (isParentLeft) {
                    if (key > parent.key) {
                        // Case 2: Node is right child
                        cout << "DEBUG: Case 2 - Node " << key << " is right child, performing left rotation on parent " << parent.key << ".\n";
                        leftRotate(parent.parent);
                        parent = readNode(node.parent); // Update parent after rotation
                    }
                    // Case 3: Node is left child
                    parent.color = "black";
                    grandParent.color = "red";
                    writeNode(node.parent, parent);
                    writeNode(parent.parent, grandParent);
                    cout << "DEBUG: Case 3 - Recolored parent to black and grandparent to red.\n";
                    rightRotate(parent.parent);
                }
                else {
                    if (key < parent.key) {
                        // Case 2: Node is left child
                        cout << "DEBUG: Case 2 - Node " << key << " is left child, performing right rotation on parent " << parent.key << ".\n";
                        rightRotate(parent.parent);
                        parent = readNode(node.parent); // Update parent after rotation
                    }
                    // Case 3: Node is right child
                    parent.color = "black";
                    grandParent.color = "red";
                    writeNode(node.parent, parent);
                    writeNode(parent.parent, grandParent);
                    cout << "DEBUG: Case 3 - Recolored parent to black and grandparent to red.\n";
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
                cout << "DEBUG: Root node " << root.key << " recolored to black.\n";

                // Recompute root hash
                root.hash = computeNodeHash(root);
                writeNode(rootFilePath, root);
            }
        }

        cout << "DEBUG: balanceInsert completed for node with key " << key << ".\n";
    }

    // Helper function to fix up the tree after deletion to maintain Red-Black properties
    void fixDelete(string xPath, string xParentPath) {
        cout << "DEBUG: Starting fixDelete.\n";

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
            cout << "DEBUG: Root node " << root.key << " recolored to black.\n";

            // Recompute root hash
            root.hash = computeNodeHash(root);
            writeNode(rootFilePath, root);
        }
    }

    cout << "DEBUG: fixDelete completed.\n";

    // Update hashes upwards from xParentPath
    if (xParentPath != "-1") {
        updateHashesUpwards(xParentPath);
    }
}

// Remove a node from the tree and rebalance
void remove(int key) {

    cout << "DEBUG: Removing key " << key << ".\n";

    // Read the root file path from tree_structure.txt
    ifstream tf(treeFile);
    string rootFilePath = "-1";
    if (tf.is_open()) {
        getline(tf, rootFilePath);
        tf.close();
    }
    else {
        cout << "Failed to open tree_structure.txt.\n";
        return;
    }

    if (rootFilePath == "-1") {
        cout << "The tree is empty.\n";
        return;
    }

    // Construct the node file path
    string nodeFilePath = baseDir + "RBTreeNode " + to_string(key) + ".txt";
    ifstream nodeFile(nodeFilePath);
    if (!nodeFile.is_open()) {
        cout << "Key " << key << " does not exist in the tree.\n";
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
            cout << "ERROR: Traversal exceeded maximum steps. Possible cycle detected.\n";
            return;
        }

        if (visitedNodesDuringTraversal.find(currentFilePath) != visitedNodesDuringTraversal.end()) {
            cout << "ERROR: Detected cycle during traversal at node file: " << currentFilePath << "\n";
            return;
        }
        visitedNodesDuringTraversal.insert(currentFilePath);

        cout << "DEBUG: Traversal Step " << traversalSteps << " - Current Node Key: " << currentNode.key << "\n";

        if (key < currentNode.key) {
            if (currentNode.left == "-1") {
                cout << "Key " << key << " does not exist in the tree.\n";
                return;
            }
            else {
                currentFilePath = currentNode.left;
                currentNode = readNode(currentFilePath);
            }
        }
        else if (key > currentNode.key) {
            if (currentNode.right == "-1") {
                cout << "Key " << key << " does not exist in the tree.\n";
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

        // Swap key, data, and color with successor
        swap(nodeToDelete.key, successor.key);
        swap(nodeToDelete.data, successor.data);
        swap(nodeToDelete.color, successor.color);

        // Write the swapped data back to the files
        writeNode(currentFilePath, nodeToDelete);
        writeNode(successorPath, successor);

        // Now, delete the successor node which has at most one child
        remove(successor.key);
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
            cout << "DEBUG: Updated left child of node " << parent.key << " to " << ((childPath != "-1") ? to_string(child.key) : "-1") << ".\n";
        }
        else {
            parent.right = childPath;
            cout << "DEBUG: Updated right child of node " << parent.key << " to " << ((childPath != "-1") ? to_string(child.key) : "-1") << ".\n";
        }
        writeNode(nodeToDelete.parent, parent);
    }
    else {
        // Node is root
        ofstream outTree(treeFile, ios::trunc);
        if (!outTree.is_open()) {
            cout << "Failed to open tree_structure.txt for writing.\n";
            return;
        }
        outTree << childPath;
        outTree.close();
        cout << "DEBUG: Updated tree_structure.txt to new root (" << ((childPath != "-1") ? to_string(child.key) : "-1") << ").\n";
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
    if (remove(nodeFilePath.c_str()) != 0) {
        perror("Error deleting node file");
    }
    else {
        cout << "DEBUG: Deleted node file: " << nodeFilePath << "\n";
    }

    // Update hashes upwards from the parent
    if (nodeToDelete.parent != "-1") {
        updateHashesUpwards(nodeToDelete.parent);
    }
}

// Helper function to fix up the tree after deletion to maintain Red-Black properties
void fixDelete(string xPath, string xParentPath) {
    cout << "DEBUG: Starting fixDelete.\n";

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
            cout << "DEBUG: Root node " << root.key << " recolored to black.\n";

            // Recompute root hash
            root.hash = computeNodeHash(root);
            writeNode(rootFilePath, root);
        }
    }

    cout << "DEBUG: fixDelete completed.\n";

    // Update hashes upwards from xParentPath
    if (xParentPath != "-1") {
        updateHashesUpwards(xParentPath);
    }
}

// Remove a node from the tree and rebalance
void deleteNode(int key) {

    cout << "DEBUG: Removing key " << key << ".\n";

    // Read the root file path from tree_structure.txt
    ifstream tf(treeFile);
    string rootFilePath = "-1";
    if (tf.is_open()) {
        getline(tf, rootFilePath);
        tf.close();
    }
    else {
        cout << "Failed to open tree_structure.txt.\n";
        return;
    }

    if (rootFilePath == "-1") {
        cout << "The tree is empty.\n";
        return;
    }

    // Construct the node file path
    string nodeFilePath = baseDir + "RBTreeNode " + to_string(key) + ".txt";
    ifstream nodeFile(nodeFilePath);
    if (!nodeFile.is_open()) {
        cout << "Key " << key << " does not exist in the tree.\n";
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
            cout << "ERROR: Traversal exceeded maximum steps. Possible cycle detected.\n";
            return;
        }

        if (visitedNodesDuringTraversal.find(currentFilePath) != visitedNodesDuringTraversal.end()) {
            cout << "ERROR: Detected cycle during traversal at node file: " << currentFilePath << "\n";
            return;
        }
        visitedNodesDuringTraversal.insert(currentFilePath);

        cout << "DEBUG: Traversal Step " << traversalSteps << " - Current Node Key: " << currentNode.key << "\n";

        if (key < currentNode.key) {
            if (currentNode.left == "-1") {
                cout << "Key " << key << " does not exist in the tree.\n";
                return;
            }
            else {
                currentFilePath = currentNode.left;
                currentNode = readNode(currentFilePath);
            }
        }
        else if (key > currentNode.key) {
            if (currentNode.right == "-1") {
                cout << "Key " << key << " does not exist in the tree.\n";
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

        // Swap key, data, and color with successor
        swap(nodeToDelete.key, successor.key);
        swap(nodeToDelete.data, successor.data);
        swap(nodeToDelete.color, successor.color);

        // Write the swapped data back to the files
        writeNode(currentFilePath, nodeToDelete);
        writeNode(successorPath, successor);

        // Now, delete the successor node which has at most one child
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
            cout << "DEBUG: Updated left child of node " << parent.key << " to " << ((childPath != "-1") ? to_string(child.key) : "-1") << ".\n";
        }
        else {
            parent.right = childPath;
            cout << "DEBUG: Updated right child of node " << parent.key << " to " << ((childPath != "-1") ? to_string(child.key) : "-1") << ".\n";
        }
        writeNode(nodeToDelete.parent, parent);
    }
    else {
        // Node is root
        ofstream outTree(treeFile, ios::trunc);
        if (!outTree.is_open()) {
            cout << "Failed to open tree_structure.txt for writing.\n";
            return;
        }
        outTree << childPath;
        outTree.close();
        cout << "DEBUG: Updated tree_structure.txt to new root (" << ((childPath != "-1") ? to_string(child.key) : "-1") << ").\n";
    }

    if (childPath != "-1") {
        child.parent = nodeToDelete.parent;
        writeNode(childPath, child);
    }

    // If the node to delete is black, fix up the tree
    if (nodeToDelete.color == "black") {
        fixDelete(childPath, nodeToDelete.parent);
    }


    // Update hashes upwards from the parent
    if (nodeToDelete.parent != "-1") {
        updateHashesUpwards(nodeToDelete.parent);
    }
}

// Insert a new record into the tree
void insertRecord(int key, const string& data) {
    insert(key, data);
}

// Remove a node from the tree
void removeNode(int key) {
    deleteNode(key);
}

// Update records based on condition
// conditionColumn: index of the column to check (0-based)
// conditionValue: value to match in the conditionColumn
// updateColumn: index of the column to update (0-based)
// newValue: new value to set in the updateColumn
bool updateNode(int key, int conditionColumn, const string& conditionValue, int updateColumn, const string& newValue) {
    string nodeFilePath = baseDir + "RBTreeNode " + to_string(key) + ".txt";
    ifstream nodeFile(nodeFilePath);
    if (!nodeFile.is_open()) {
        cout << "DEBUG: No node found with key " << key << ".\n";
        return false;
    }
    nodeFile.close();

    Node node = readNode(nodeFilePath);
    vector<vector<string>> records = parseData(node.data);
    bool updated = false;

    for (auto& record : records) {
        if (conditionColumn >= 0 && conditionColumn < (int)record.size()) {
            if (record[conditionColumn] == conditionValue) {
                if (updateColumn >= 0 && updateColumn < (int)record.size()) {
                    record[updateColumn] = newValue;
                    updated = true;
                    cout << "DEBUG: Updated record with key " << key << ".\n";
                    // If only updating the first occurrence, uncomment the next line
                    // break;
                }
            }
        }
    }

    if (updated) {
        node.data = serializeData(records);
        node.hash = computeNodeHash(node);
        writeNode(nodeFilePath, node);
        updateHashesUpwards(node.parent);
        return true;
    }
    else {
        cout << "DEBUG: No matching records found to update.\n";
        return false;
    }
}

// Update records based on condition
// conditionColumn: index of the column to check (0-based)
// conditionValue: value to match in the conditionColumn
// updateColumn: index of the column to update (0-based)
// newValue: new value to set in the updateColumn
bool deleteRecords(int key, int conditionColumn, const string& conditionValue, bool deleteAll = true) {
    string nodeFilePath = baseDir + "RBTreeNode " + to_string(key) + ".txt";
    ifstream nodeFile(nodeFilePath);
    if (!nodeFile.is_open()) {
        cout << "DEBUG: No node found with key " << key << ".\n";
        return false;
    }
    nodeFile.close();

    Node node = readNode(nodeFilePath);
    vector<vector<string>> records = parseData(node.data);
    bool deleted = false;

    // Use a lambda to determine if a record matches the condition
    auto condition = [&](const vector<string>& record) -> bool {
        if (conditionColumn >= 0 && conditionColumn < (int)record.size()) {
            return record[conditionColumn] == conditionValue;
        }
        return false;
        };

    // Iterate and remove matching records
    vector<vector<string>> updatedRecords;
    bool firstDeletionDone = false;

    for (auto& record : records) {
        if (condition(record)) {
            deleted = true;
            cout << "DEBUG: Deleted record with key " << key << ".\n";
            if (!deleteAll) {
                if (!firstDeletionDone) {
                    firstDeletionDone = true;
                    continue; // Skip adding this record to updatedRecords
                }
            }
            // If deleteAll is true, continue removing all matching records
            continue; // Skip adding this record to updatedRecords
        }
        updatedRecords.push_back(record);
    }

    if (deleted) {
        node.data = serializeData(updatedRecords);
        node.hash = computeNodeHash(node);
        writeNode(nodeFilePath, node);
        updateHashesUpwards(node.parent);
        // If node has no records left, remove the node
        if (node.data.empty()) {
            removeNode(key);
        }
        return true;
    }
    else {
        cout << "DEBUG: No matching records found to delete.\n";
        return false;
    }
}

// Update node function (alias for updateNode)
bool updateRecords(int key, int conditionColumn, const string& conditionValue, int updateColumn, const string& newValue) {
    return updateNode(key, conditionColumn, conditionValue, updateColumn, newValue);
}

// Delete records function (alias for deleteRecords)
bool deleteNode(int key, int conditionColumn, const string& conditionValue, bool deleteAll = true) {
    return deleteRecords(key, conditionColumn, conditionValue, deleteAll);
}

// Helper function to parse data into records and fields
vector<vector<string>> parseData(const string& data) {
    vector<vector<string>> records;
    stringstream ss(data);
    string recordStr;
    while (getline(ss, recordStr, '|')) {
        // Trim spaces
        size_t start = recordStr.find_first_not_of(" \t");
        size_t end = recordStr.find_last_not_of(" \t");
        if (start == string::npos || end == string::npos) continue;
        string trimmedLine = recordStr.substr(start, end - start + 1);

        vector<string> fields;
        stringstream recordStream(trimmedLine);
        string field;
        while (getline(recordStream, field, ',')) {
            // Trim spaces
            field.erase(0, field.find_first_not_of(" \t"));
            field.erase(field.find_last_not_of(" \t") + 1);
            fields.push_back(field);
        }
        records.push_back(fields);
    }
    return records;
}

// Helper function to serialize records and fields back to data string
string serializeData(const vector<vector<string>>& records) {
    string data = "";
    for (size_t i = 0; i < records.size(); ++i) {
        for (size_t j = 0; j < records[i].size(); ++j) {
            data += records[i][j];
            if (j < records[i].size() - 1) {
                data += ",";
            }
        }
        if (i < records.size() - 1) {
            data += " | ";
        }
    }
    return data;
}

// Helper function to find the minimum node in a subtree
string findMinRecursively(const string& nodeFilePath) {
    string currentPath = nodeFilePath;
    Node currentNode = readNode(currentPath);
    while (currentNode.left != "-1") {
        currentPath = currentNode.left;
        currentNode = readNode(currentPath);
    }
    return currentPath;
}

// Helper function to fix up the tree after deletion to maintain Red-Black properties
// Already implemented above as fixDelete()

// Helper function to compute hash recursively (used for integrity verification)
string computeHashRecursively(const string& nodeFilePath) {
    if (nodeFilePath == "-1") {
        return "";
    }

    Node node = readNode(nodeFilePath);

    string toHash = to_string(node.key) + node.color + node.data;

    if (node.left != "-1") {
        toHash += computeHashRecursively(node.left);
    }
    if (node.right != "-1") {
        toHash += computeHashRecursively(node.right);
    }

    string computedHash = generateSHA256(toHash);

    // Compare computed hash with stored hash
    if (computedHash != node.hash) {
        cout << "DEBUG: Hash mismatch at node key " << node.key << ".\n";
    }

    return computedHash;
}

// Function to verify the integrity of the tree by comparing computed hashes with stored hashes
bool verifyIntegrity() {
    cout << "\n--- Verifying Tree Integrity ---\n";

    ifstream tf(treeFile);
    string rootFilePath = "-1";
    if (tf.is_open()) {
        getline(tf, rootFilePath);
        tf.close();
    }
    else {
        cout << "Failed to open tree_structure.txt.\n";
        return false;
    }

    if (rootFilePath == "-1") {
        cout << "The tree is empty. Integrity verified.\n";
        cout << "--- End of Verification ---\n";
        return true;
    }

    // Compute the hash starting from the root
    string computedRootHash = computeHashRecursively(rootFilePath);

    // Read the stored root hash
    Node root = readNode(rootFilePath);
    string storedRootHash = root.hash;

    cout << "Computed Root Hash: " << computedRootHash << "\n";
    cout << "Stored Root Hash: " << storedRootHash << "\n";

    if (computedRootHash == storedRootHash) {
        cout << "DEBUG: Tree integrity verified. No corruption detected.\n";
        cout << "--- End of Verification ---\n";
        return true;
    }
    else {
        cout << "DEBUG: Tree integrity compromised. Corruption detected.\n";
        cout << "--- End of Verification ---\n";
        return false;
    }
}

// Function to compute the hash of a node
string computeNodeHashWrapper(const Node& node) {
    return computeNodeHash(node);
}

// Function to perform BFS Traversal of the tree
void bfsTraversal() {
    cout << "\n--- BFS Traversal of Red-Black Tree ---\n";

    ifstream tf(treeFile);
    string rootFilePath = "-1";
    if (tf.is_open()) {
        getline(tf, rootFilePath);
        tf.close();
    }
    else {
        cout << "Failed to open tree_structure.txt.\n";
        return;
    }

    if (rootFilePath == "-1") {
        cout << "The tree is empty.\n";
        return;
    }

    queue<string> q;
    q.push(rootFilePath);

    while (!q.empty()) {
        string currentFilePath = q.front();
        q.pop();

        Node currentNode = readNode(currentFilePath);
        cout << "Key: " << currentNode.key << " | Color: " << currentNode.color << " | Hash: " << currentNode.hash << "\n";
        cout << "    Data: " << currentNode.data << "\n";

        if (currentNode.left != "-1") {
            q.push(currentNode.left);
        }
        if (currentNode.right != "-1") {
            q.push(currentNode.right);
        }
    }

    cout << "--- End of BFS Traversal ---\n";
}

// Function to perform In-Order Traversal of the tree
void performInOrderTraversal() {
    cout << "\n--- In-Order Traversal of Red-Black Tree ---\n";

    ifstream tf(treeFile);
    string rootFilePath = "-1";
    if (tf.is_open()) {
        getline(tf, rootFilePath);
        tf.close();
    }

    if (rootFilePath == "-1") {
        cout << "The tree is empty.\n";
        return;
    }

    // Iterative in-order traversal using a stack
    stack<string> stackNodes;
    string currentFilePath = rootFilePath;

    while (!stackNodes.empty() || currentFilePath != "-1") {
        while (currentFilePath != "-1") {
            stackNodes.push(currentFilePath);
            Node currentNode = readNode(currentFilePath);
            currentFilePath = currentNode.left;
        }

        currentFilePath = stackNodes.top();
        stackNodes.pop();

        Node node = readNode(currentFilePath);
        cout << "Key: " << node.key << " | Color: " << node.color << " | Hash: " << node.hash << "\n";
        cout << "    Data: " << node.data << "\n";

        currentFilePath = node.right;
    }

    cout << "--- End of In-Order Traversal ---\n";
}

// Function to validate tree structure for cycles and correct node count
bool validateTree() {
    cout << "\n--- Validating Red-Black Tree Structure ---\n";

    ifstream tf(treeFile);
    string rootFilePath = "-1";
    if (tf.is_open()) {
        getline(tf, rootFilePath);
        tf.close();
    }
    else {
        cout << "Failed to open tree_structure.txt.\n";
        return false;
    }

    if (rootFilePath == "-1") {
        cout << "The tree is empty.\n";
        cout << "--- End of Validation ---\n";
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
            cout << "Cycle detected or multiple parents for node file: " << currentFilePath << endl;
            isValid = false;
            break;
        }

        visited.insert(currentFilePath);

        Node currentNode = readNode(currentFilePath);

        if (currentNode.left != "-1") q.push(currentNode.left);
        if (currentNode.right != "-1") q.push(currentNode.right);
    }

    if (isValid) {
        cout << "DEBUG: Tree structure validation successful. No cycles or multiple parent references detected.\n";
    }
    else {
        cout << "DEBUG: Tree structure validation failed.\n";
    }
    cout << "--- End of Validation ---\n";

    return isValid;
}

// Function to store tree structure (optional, can be used to save current structure to a file)
void storeTreeStructure() {
    cout << "\n--- Storing Tree Structure ---\n";
    // Implementation can be similar to BFS Traversal if needed
    // For simplicity, this function is left as a placeholder
    cout << "--- Tree Structure Stored ---\n";
}

// Function to compute the hash of a node and update its hash
string computeNodeHash(const Node& node);

public:
    // Constructor: Initializes file paths and ensures necessary files exist
    RedBlackTree(string directoryPath) {
        baseDir = directoryPath;
        // Ensure baseDir ends with '/' or '\\'
        if (baseDir.back() != '/' && baseDir.back() != '\\') {
            baseDir += '/';
        }
        treeFile = baseDir + "tree_structure.txt";

        // Initialize tree_structure.txt if it does not exist
        ifstream tf(treeFile);
        if (!tf.is_open()) {
            ofstream newTreeFile(treeFile, ios::trunc);
            newTreeFile << "-1"; // Indicates the tree is empty initially
            newTreeFile.close();
            cout << "Initialized tree_structure.txt as empty.\n";
        }
        tf.close();
    }

    // Function to verify the integrity of the tree
    bool verifyIntegrity();

    // Function to perform BFS Traversal
    void performBFSTraversal() {
        bfsTraversal();
    }

    // Function to perform In-Order Traversal
    void performInOrderTraversal();

    // Function to validate tree structure
    bool validateTreeStructure() {
        return validateTree();
    }

    // Function to store tree structure
    void storeTree() {
        storeTreeStructure();
    }

    // Function to insert a record
    void insertRecord(int key, const string& data);

    // Function to remove a node
    void removeNode(int key);

    // Function to update a node
    bool updateNode(int key, int conditionColumn, const string& conditionValue, int updateColumn, const string& newValue);

    // Function to delete records based on condition
    bool deleteNode(int key, int conditionColumn, const string& conditionValue, bool deleteAll = true);
};

#endif // RBTREE_H
