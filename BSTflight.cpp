// ============================================================================
// BSTflight.cpp
// Module 4 : Flight Manifest
// ============================================================================
#include "BSTflight.h"
#include <iostream>

using namespace std;

BSTflight::BSTflight()
{
    root = 0;
}

BSTflight::~BSTflight()
{
    destroy(root);
    root = 0;
}

// Recursive insert keyed by callsign. Duplicates are ignored.
BSTNode* BSTflight::insertNode(BSTNode* node, Flight* flight)
{
    if (node == 0)
    {
        BSTNode* fresh = new BSTNode;
        fresh->flight = flight;
        fresh->left = 0;
        fresh->right = 0;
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
        node->flight = flight;      // same callsign, refresh the pointer
    }
    return node;
}

void BSTflight::insert(Flight* flight)
{
    if (flight == 0)
    {
        return;
    }
    root = insertNode(root, flight);
}

BSTNode* BSTflight::searchNode(BSTNode* node, const string& callsign) const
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

Flight* BSTflight::search(const string& callsign) const
{
    BSTNode* found = searchNode(root, callsign);
    if (found == 0)
    {
        return 0;
    }
    return found->flight;
}

BSTNode* BSTflight::findMinNode(BSTNode* node) const
{
    while (node != 0 && node->left != 0)
    {
        node = node->left;
    }
    return node;
}

// Standard BST deletion, used when a flight lands or crashes.
BSTNode* BSTflight::removeNode(BSTNode* node, const string& callsign,
                               bool& removed)
{
    if (node == 0)
    {
        return 0;
    }
    if (callsign < node->flight->callsign)
    {
        node->left = removeNode(node->left, callsign, removed);
        return node;
    }
    if (callsign > node->flight->callsign)
    {
        node->right = removeNode(node->right, callsign, removed);
        return node;
    }

    removed = true;
    if (node->left == 0 && node->right == 0)
    {
        delete node;
        return 0;
    }
    if (node->left == 0)
    {
        BSTNode* child = node->right;
        delete node;
        return child;
    }
    if (node->right == 0)
    {
        BSTNode* child = node->left;
        delete node;
        return child;
    }
    BSTNode* successor = findMinNode(node->right);
    node->flight = successor->flight;
    bool innerRemoved = false;
    node->right = removeNode(node->right, successor->flight->callsign,
                             innerRemoved);
    return node;
}

bool BSTflight::remove(const string& callsign)
{
    bool removed = false;
    root = removeNode(root, callsign, removed);
    return removed;
}

void BSTflight::inorderPrint(BSTNode* node) const
{
    if (node == 0)
    {
        return;
    }
    inorderPrint(node->left);
    cout << "   " << node->flight->callsign << " | "
         << node->flight->aircraftType << " | sector "
         << node->flight->currentSector << " | runway "
         << node->flight->assignedRunway << " | priority "
         << node->flight->priorityLevel << endl;
    inorderPrint(node->right);
}

void BSTflight::inorderTraversal() const
{
    cout << "+----------------------------------------------------------+" << endl;
    cout << "|  FLIGHT MANIFEST (BST inorder, alphabetical by callsign)  |" << endl;
    cout << "+----------------------------------------------------------+" << endl;
    if (root == 0)
    {
        cout << "   Manifest is empty." << endl;
    }
    inorderPrint(root);
    cout << "+----------------------------------------------------------+" << endl;
}

int BSTflight::heightOf(BSTNode* node) const
{
    if (node == 0)
    {
        return 0;
    }
    int leftHeight = heightOf(node->left);
    int rightHeight = heightOf(node->right);
    if (leftHeight > rightHeight)
    {
        return leftHeight + 1;
    }
    return rightHeight + 1;
}

int BSTflight::height() const
{
    return heightOf(root);
}

void BSTflight::destroy(BSTNode* node)
{
    if (node == 0)
    {
        return;
    }
    destroy(node->left);
    destroy(node->right);
    delete node;          // only the tree node, the flight record is Module 1
}

void BSTflight::destroyTree()
{
    destroy(root);
    root = 0;
}
