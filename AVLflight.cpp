// ============================================================================
// AVLflight.cpp
// Module 5 : Balanced Flight Index
// ============================================================================
#include "AVLflight.h"
#include <iostream>

using namespace std;

AVLflight::AVLflight()
{
    root = 0;
}

AVLflight::~AVLflight()
{
    destroy(root);
    root = 0;
}

int AVLflight::nodeHeight(AVLNode* node) const
{
    if (node == 0)
    {
        return 0;
    }
    return node->height;
}

int AVLflight::balanceFactor(AVLNode* node) const
{
    if (node == 0)
    {
        return 0;
    }
    return nodeHeight(node->left) - nodeHeight(node->right);
}

void AVLflight::refreshHeight(AVLNode* node)
{
    if (node == 0)
    {
        return;
    }
    int leftHeight = nodeHeight(node->left);
    int rightHeight = nodeHeight(node->right);
    if (leftHeight > rightHeight)
    {
        node->height = leftHeight + 1;
    }
    else
    {
        node->height = rightHeight + 1;
    }
}

// ---------------------------------------------------------------------------
//                                rotations
// ---------------------------------------------------------------------------

// Single left rotation (fixes a right-right imbalance).
AVLNode* AVLflight::rotateLeft(AVLNode* node)
{
    AVLNode* pivot = node->right;
    node->right = pivot->left;
    pivot->left = node;
    refreshHeight(node);
    refreshHeight(pivot);
    return pivot;
}

// Single right rotation (fixes a left-left imbalance).
AVLNode* AVLflight::rotateRight(AVLNode* node)
{
    AVLNode* pivot = node->left;
    node->left = pivot->right;
    pivot->right = node;
    refreshHeight(node);
    refreshHeight(pivot);
    return pivot;
}

// Double rotation for a left-right imbalance.
AVLNode* AVLflight::rotateLeftRight(AVLNode* node)
{
    node->left = rotateLeft(node->left);
    return rotateRight(node);
}

// Double rotation for a right-left imbalance.
AVLNode* AVLflight::rotateRightLeft(AVLNode* node)
{
    node->right = rotateRight(node->right);
    return rotateLeft(node);
}

// Restore the AVL property at one node.
AVLNode* AVLflight::rebalance(AVLNode* node)
{
    refreshHeight(node);
    int balance = balanceFactor(node);

    if (balance > 1)
    {
        if (balanceFactor(node->left) >= 0)
        {
            return rotateRight(node);
        }
        return rotateLeftRight(node);
    }
    if (balance < -1)
    {
        if (balanceFactor(node->right) <= 0)
        {
            return rotateLeft(node);
        }
        return rotateRightLeft(node);
    }
    return node;
}

AVLNode* AVLflight::insertNode(AVLNode* node, Flight* flight)
{
    if (node == 0)
    {
        AVLNode* fresh = new AVLNode;
        fresh->flight = flight;
        fresh->left = 0;
        fresh->right = 0;
        fresh->height = 1;
        return fresh;
    }
    if (flight->callsign < node->flight->callsign)
    {
        node->left = insertNode(node->left, flight);
    }
    else if (flight->callsign > node->flight->callsign)
    {
        node->right = insertNode(node->right, flight);
    }
    else
    {
        node->flight = flight;
        return node;
    }
    return rebalance(node);
}

void AVLflight::insert(Flight* flight)
{
    if (flight == 0)
    {
        return;
    }
    root = insertNode(root, flight);
}

AVLNode* AVLflight::findMinNode(AVLNode* node) const
{
    while (node != 0 && node->left != 0)
    {
        node = node->left;
    }
    return node;
}

AVLNode* AVLflight::removeNode(AVLNode* node, const string& callsign,
                               bool& removed)
{
    if (node == 0)
    {
        return 0;
    }
    if (callsign < node->flight->callsign)
    {
        node->left = removeNode(node->left, callsign, removed);
    }
    else if (callsign > node->flight->callsign)
    {
        node->right = removeNode(node->right, callsign, removed);
    }
    else
    {
        removed = true;
        if (node->left == 0 || node->right == 0)
        {
            AVLNode* child = (node->left != 0) ? node->left : node->right;
            delete node;
            return child;
        }
        AVLNode* successor = findMinNode(node->right);
        node->flight = successor->flight;
        bool innerRemoved = false;
        node->right = removeNode(node->right, successor->flight->callsign,
                                 innerRemoved);
    }
    return rebalance(node);
}

bool AVLflight::remove(const string& callsign)
{
    bool removed = false;
    root = removeNode(root, callsign, removed);
    return removed;
}

AVLNode* AVLflight::searchNode(AVLNode* node, const string& callsign) const
{
    if (node == 0)
    {
        return 0;
    }
    if (callsign == node->flight->callsign)
    {
        return node;
    }
    if (callsign < node->flight->callsign)
    {
        return searchNode(node->left, callsign);
    }
    return searchNode(node->right, callsign);
}

Flight* AVLflight::search(const string& callsign) const
{
    AVLNode* found = searchNode(root, callsign);
    if (found == 0)
    {
        return 0;
    }
    return found->flight;
}

void AVLflight::inorderPrint(AVLNode* node) const
{
    if (node == 0)
    {
        return;
    }
    inorderPrint(node->left);
    cout << "   " << node->flight->callsign << " | node height "
         << node->height << " | runway " << node->flight->assignedRunway
         << " | priority " << node->flight->priorityLevel << endl;
    inorderPrint(node->right);
}

void AVLflight::inorderTraversal() const
{
    cout << "+----------------------------------------------------------+" << endl;
    cout << "|  BALANCED FLIGHT INDEX (AVL inorder)                     |" << endl;
    cout << "+----------------------------------------------------------+" << endl;
    if (root == 0)
    {
        cout << "   Index is empty." << endl;
    }
    inorderPrint(root);
    cout << "+----------------------------------------------------------+" << endl;
}

int AVLflight::height() const
{
    return nodeHeight(root);
}

void AVLflight::destroy(AVLNode* node)
{
    if (node == 0)
    {
        return;
    }
    destroy(node->left);
    destroy(node->right);
    delete node;
}

void AVLflight::destroyTree()
{
    destroy(root);
    root = 0;
}
