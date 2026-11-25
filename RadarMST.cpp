// ============================================================================
// RadarMST.cpp
// Module 9 : Minimum Radar Coverage
// ============================================================================
#include "RadarMST.h"
#include <iostream>

using namespace std;

RadarMST::RadarMST(SpaceGraph* airspace)
{
    graph = airspace;
    treeEdges = 0;
    treeEdgeCount = 0;
    totalCost = 0;
    computed = false;
    parent = 0;
    setRank = 0;
}

RadarMST::~RadarMST()
{
    delete[] treeEdges;
    releaseSets();
}

// ---------------------------------------------------------------------------
//                                union-find
// ---------------------------------------------------------------------------
void RadarMST::makeSets(int count)
{
    releaseSets();
    parent = new int[count];
    setRank = new int[count];
    for (int i = 0; i < count; i++)
    {
        parent[i] = i;
        setRank[i] = 0;
    }
}

void RadarMST::releaseSets()
{
    delete[] parent;
    delete[] setRank;
    parent = 0;
    setRank = 0;
}

// Find with path compression.
int RadarMST::findSet(int item)
{
    while (parent[item] != item)
    {
        parent[item] = parent[parent[item]];
        item = parent[item];
    }
    return item;
}

// Union by setRank. Returns false when both sectors are already connected.
bool RadarMST::unionSets(int a, int b)
{
    int rootA = findSet(a);
    int rootB = findSet(b);
    if (rootA == rootB)
    {
        return false;
    }
    if (setRank[rootA] < setRank[rootB])
    {
        parent[rootA] = rootB;
    }
    else if (setRank[rootB] < setRank[rootA])
    {
        parent[rootB] = rootA;
    }
    else
    {
        parent[rootB] = rootA;
        setRank[rootA]++;
    }
    return true;
}

// Insertion sort, ascending by corridor weight (written by hand, no std::sort).
void RadarMST::sortEdges(Edge* edges, int count) const
{
    for (int i = 1; i < count; i++)
    {
        Edge key = edges[i];
        int j = i - 1;
        while (j >= 0 && edges[j].weight > key.weight)
        {
            edges[j + 1] = edges[j];
            j--;
        }
        edges[j + 1] = key;
    }
}

// Kruskal's algorithm over every corridor of the airspace.
void RadarMST::computeMST()
{
    int total = graph->getSectorCount();
    if (total == 0)
    {
        cout << "Error: Airspace network is empty." << endl;
        return;
    }

    // Collect every corridor once (upper triangle of the adjacency matrix).
    int maxEdges = total * total;
    Edge* edges = new Edge[maxEdges];
    int edgeCount = 0;
    for (int i = 0; i < total; i++)
    {
        for (int j = i + 1; j < total; j++)
        {
            int weight = graph->getWeight(i, j);
            if (weight > 0)
            {
                edges[edgeCount].from = i;
                edges[edgeCount].to = j;
                edges[edgeCount].weight = weight;
                edgeCount++;
            }
        }
    }

    sortEdges(edges, edgeCount);
    makeSets(total);

    delete[] treeEdges;
    treeEdges = new Edge[total > 0 ? total : 1];
    treeEdgeCount = 0;
    totalCost = 0;

    for (int i = 0; i < edgeCount && treeEdgeCount < total - 1; i++)
    {
        if (unionSets(edges[i].from, edges[i].to))
        {
            treeEdges[treeEdgeCount] = edges[i];
            treeEdgeCount++;
            totalCost += edges[i].weight;
        }
    }
    computed = true;
    delete[] edges;

    cout << "   Kruskal complete : " << treeEdgeCount << " corridor(s) selected"
         << " out of " << edgeCount << " candidate(s)." << endl;
    if (treeEdgeCount < total - 1)
    {
        cout << "   Error: Airspace is not fully connected, the radar tree"
             << " covers only part of the map." << endl;
    }
}

void RadarMST::displayMST() const
{
    cout << "+----------------------------------------------------------+" << endl;
    cout << "|  MINIMUM RADAR COVERAGE (Minimum Spanning Tree)          |" << endl;
    cout << "+----------------------------------------------------------+" << endl;
    if (!computed)
    {
        cout << "   Error: Run the MST computation first." << endl;
        cout << "+----------------------------------------------------------+" << endl;
        return;
    }
    for (int i = 0; i < treeEdgeCount; i++)
    {
        cout << "   " << graph->getSectorName(treeEdges[i].from) << "  <->  "
             << graph->getSectorName(treeEdges[i].to) << "   ["
             << treeEdges[i].weight << " tick(s)]" << endl;
    }
    cout << "   Total radar coverage cost : " << totalCost << " tick(s)" << endl;
    cout << "+----------------------------------------------------------+" << endl;
}

// BFS-style count over the tree edges only, optionally skipping one of them.
int RadarMST::countConnected(Edge* edges, int count, int skipIndex) const
{
    int total = graph->getSectorCount();
    bool* visited = new bool[total];
    int* stack = new int[total];
    for (int i = 0; i < total; i++)
    {
        visited[i] = false;
    }

    int top = 0;
    stack[top] = 0;
    top++;
    visited[0] = true;
    int reached = 0;

    while (top > 0)
    {
        top--;
        int sector = stack[top];
        reached++;
        for (int i = 0; i < count; i++)
        {
            if (i == skipIndex)
            {
                continue;
            }
            int next = -1;
            if (edges[i].from == sector)
            {
                next = edges[i].to;
            }
            else if (edges[i].to == sector)
            {
                next = edges[i].from;
            }
            if (next >= 0 && !visited[next])
            {
                visited[next] = true;
                stack[top] = next;
                top++;
            }
        }
    }
    delete[] visited;
    delete[] stack;
    return reached;
}

// Demonstrate minimality: dropping any single tree corridor splits the airspace.
void RadarMST::verifyConnectivity()
{
    if (!computed)
    {
        cout << "Error: Run the MST computation first." << endl;
        return;
    }
    int total = graph->getSectorCount();
    cout << "   Connectivity proof (remove one corridor at a time) :" << endl;
    int fullReach = countConnected(treeEdges, treeEdgeCount, -1);
    cout << "      Complete radar tree reaches " << fullReach << " of " << total
         << " sector(s)." << endl;

    for (int i = 0; i < treeEdgeCount; i++)
    {
        int reached = countConnected(treeEdges, treeEdgeCount, i);
        cout << "      Without " << graph->getSectorName(treeEdges[i].from)
             << " <-> " << graph->getSectorName(treeEdges[i].to) << " : "
             << reached << " of " << total << " sector(s) covered";
        if (reached < fullReach)
        {
            cout << "  => network DISCONNECTED" << endl;
        }
        else
        {
            cout << "  => still connected" << endl;
        }
    }
}
