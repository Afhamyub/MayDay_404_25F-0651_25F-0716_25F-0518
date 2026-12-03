// ============================================================================
// AVLflight.h
// Module 5 : Balanced Flight Index  (Phase 2 - Searchable Structures)
//
// The same callsign index as Module 4 but self balancing, so the height stays
// logarithmic even when callsigns arrive in alphabetical runs.
// ============================================================================
#ifndef AVLFLIGHT_H
#define AVLFLIGHT_H

#include "Registration.h"

struct AVLNode
{
    Flight* flight;
    AVLNode* left;
    AVLNode* right;
    int height;
};

class AVLflight
{
private:
    AVLNode* root;

    int nodeHeight(AVLNode* node) const;
    int balanceFactor(AVLNode* node) const;
    void refreshHeight(AVLNode* node);

    // ---- rotations (private helpers as required by the manual) ------------
    AVLNode* rotateLeft(AVLNode* node);
    AVLNode* rotateRight(AVLNode* node);
    AVLNode* rotateLeftRight(AVLNode* node);
    AVLNode* rotateRightLeft(AVLNode* node);

    AVLNode* insertNode(AVLNode* node, Flight* flight);
    AVLNode* removeNode(AVLNode* node, const std::string& callsign, bool& removed);
    AVLNode* rebalance(AVLNode* node);
    AVLNode* findMinNode(AVLNode* node) const;
    AVLNode* searchNode(AVLNode* node, const std::string& callsign) const;
    void inorderPrint(AVLNode* node) const;
    void destroy(AVLNode* node);

public:
    AVLflight();
    ~AVLflight();

    void insert(Flight* flight);
    Flight* search(const std::string& callsign) const;
    bool remove(const std::string& callsign);
    void inorderTraversal() const;
    int height() const;
    void destroyTree();
};

#endif
