// ============================================================================
// RadarMST.h
// Module 9 : Minimum Radar Coverage  (Phase 3 - Graphs & Algorithms)
//
// Kruskal's algorithm with a hand written union-find and a hand written edge
// sort (no library sort). The resulting tree is the cheapest set of corridors
// that keeps every sector connected to the Control Tower, i.e. the minimum
// radar coverage report the tower files at mission end.
// ============================================================================
#ifndef RADARMST_H
#define RADARMST_H

#include "SpaceGraph.h"

// One candidate corridor of the airspace.
struct Edge
{
    int from;
    int to;
    int weight;
};

class RadarMST
{
private:
    SpaceGraph* graph;
    Edge* treeEdges;      // corridors chosen for the spanning tree
    int treeEdgeCount;
    int totalCost;
    bool computed;

    // ---- union-find --------------------------------------------------------
    int* parent;
    int* setRank;
    void makeSets(int count);
    int findSet(int item);
    bool unionSets(int a, int b);
    void releaseSets();

    // Insertion sort over the edge array, ascending by weight.
    void sortEdges(Edge* edges, int count) const;

    // Count the sectors reachable from sector 0 using only the given edges.
    int countConnected(Edge* edges, int count, int skipIndex) const;

public:
    RadarMST(SpaceGraph* airspace);
    ~RadarMST();

    void computeMST();           // Kruskal over the whole airspace
    void displayMST() const;     // selected corridors and total cost
    void verifyConnectivity();   // removing any tree edge disconnects it
};

#endif
