// ============================================================================
// BSTflight.h
// Module 4 : Flight Manifest  (Phase 2 - Searchable Structures)
//
// A binary search tree keyed by callsign. It gives the tower an ordered
// manifest (alphabetical listing and prefix queries) which a hash table
// cannot provide.
// ============================================================================
#ifndef BSTFLIGHT_H
#define BSTFLIGHT_H

#include "Registration.h"

struct BSTNode
{
    Flight* flight;
    BSTNode* left;
    BSTNode* right;
};

class BSTflight
{
private:
    BSTNode* root;

    BSTNode* insertNode(BSTNode* node, Flight* flight);
    BSTNode* searchNode(BSTNode* node, const std::string& callsign) const;
    BSTNode* removeNode(BSTNode* node, const std::string& callsign, bool& removed);
    BSTNode* findMinNode(BSTNode* node) const;
    void inorderPrint(BSTNode* node) const;
    int heightOf(BSTNode* node) const;
    void destroy(BSTNode* node);

public:
    BSTflight();
    ~BSTflight();

    void insert(Flight* flight);
    Flight* search(const std::string& callsign) const;
    bool remove(const std::string& callsign);
    void inorderTraversal() const;      // prints all flights alphabetically
    int height() const;
    void destroyTree();
};

#endif
