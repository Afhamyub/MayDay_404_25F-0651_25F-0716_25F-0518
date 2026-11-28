// ============================================================================
// SpaceGraph.h
// Module 6 : Airspace Network  (Phase 3 - Graphs & Algorithms)
//
// The airspace is a weighted graph: sectors and runways are vertices, corridors
// are edges, and an edge weight is the travel time in ticks. Both
// representations are built, as required:
//    1. adjacency list   - sparse, used by BFS / DFS / Prim and Kruskal
//    2. adjacency matrix - dense 2D dynamic array, used for O(1) edge lookup
//                          inside Dijkstra
// ============================================================================
#ifndef SPACEGRAPH_H
#define SPACEGRAPH_H

#include <string>

// One neighbour inside the adjacency list.
struct AdjNode
{
    int to;
    int weight;
    AdjNode* next;
};

class SpaceGraph
{
private:
    std::string* sectorNames;   // vertex labels
    AdjNode** adjacencyList;    // array of linked neighbour lists
    int** adjacencyMatrix;      // 2D dynamic array, 0 means "no corridor"
    int sectorCount;
    int capacity;

    void grow();                            // enlarge every representation
    static std::string toLower(const std::string& text);

public:
    SpaceGraph();
    ~SpaceGraph();

    int addSector(const std::string& name);                  // returns index
    void addCorridor(const std::string& from, const std::string& to,
                     int weightTicks);                       // both views
    bool removeCorridor(int from, int to);                   // cyber attack
    int getWeight(int from, int to) const;
    void displayAdjacencyList() const;
    void displayAdjacencyMatrix() const;
    int getSectorCount() const;

    // Name handling: exact match first, then a case-insensitive prefix match so
    // that "Runway 04" also resolves to "Runway 04 (East)".
    int findSector(const std::string& name) const;
    std::string getSectorName(int index) const;
    AdjNode* getNeighbours(int index) const;
    bool isRunway(int index) const;
    bool isEmergencyRunway(int index) const;     // only Runway 09 and 12
};

#endif
