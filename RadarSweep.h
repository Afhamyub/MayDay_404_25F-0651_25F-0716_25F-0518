// ============================================================================
// RadarSweep.h
// Module 7 : Radar Sweep  (Phase 3 - Graphs & Algorithms)
//
// BFS and DFS over the airspace graph, built on a dedicated custom queue and a
// custom stack of sector indices. Traversal is how the game checks
// connectivity and how every missing-flight search is served.
// ============================================================================
#ifndef RADARSWEEP_H
#define RADARSWEEP_H

#include "SpaceGraph.h"

// Custom queue of sector indices used by BFS.
class SectorQueue
{
private:
    int* data;
    int capacity;
    int front;
    int rear;
    int count;

public:
    SectorQueue(int size);
    ~SectorQueue();
    void enqueue(int value);
    int dequeue();
    bool isEmpty() const;
};

// Custom stack of sector indices used by DFS.
class SectorStack
{
private:
    int* data;
    int capacity;
    int topIndex;

public:
    SectorStack(int size);
    ~SectorStack();
    void push(int value);
    int pop();
    bool isEmpty() const;
};

class RadarSweep
{
private:
    SpaceGraph* graph;

public:
    RadarSweep(SpaceGraph* airspace);

    int bfsFrom(const std::string& sourceSector);   // prints order, returns count
    void dfsFrom(const std::string& sourceSector);  // prints depth-first order
    bool isReachable(const std::string& from, const std::string& to);
    bool searchMissingFlight(const std::string& lastKnownSector);

    // Sectors within a given number of hops of a source (hop count ignores
    // corridor weights), used for the 2-hop check around the Control Tower.
    void displayWithinHops(const std::string& sourceSector, int maxHops);
};

#endif
