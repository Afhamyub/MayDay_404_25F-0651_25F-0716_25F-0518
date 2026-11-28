// ============================================================================
// RadarSweep.cpp
// Module 7 : Radar Sweep
// ============================================================================
#include "RadarSweep.h"
#include <iostream>

using namespace std;

// ===========================================================================
//                              SectorQueue
// ===========================================================================
SectorQueue::SectorQueue(int size)
{
    capacity = (size > 0) ? size + 1 : 2;
    data = new int[capacity];
    front = 0;
    rear = -1;
    count = 0;
}

SectorQueue::~SectorQueue()
{
    delete[] data;
}

void SectorQueue::enqueue(int value)
{
    if (count == capacity)
    {
        return;                 // BFS never needs more than one slot per sector
    }
    rear = (rear + 1) % capacity;
    data[rear] = value;
    count++;
}

int SectorQueue::dequeue()
{
    if (count == 0)
    {
        return -1;
    }
    int value = data[front];
    front = (front + 1) % capacity;
    count--;
    return value;
}

bool SectorQueue::isEmpty() const
{
    return count == 0;
}

// ===========================================================================
//                              SectorStack
// ===========================================================================
SectorStack::SectorStack(int size)
{
    capacity = (size > 0) ? size + 1 : 2;
    data = new int[capacity];
    topIndex = -1;
}

SectorStack::~SectorStack()
{
    delete[] data;
}

void SectorStack::push(int value)
{
    if (topIndex + 1 >= capacity)
    {
        return;
    }
    topIndex++;
    data[topIndex] = value;
}

int SectorStack::pop()
{
    if (topIndex < 0)
    {
        return -1;
    }
    int value = data[topIndex];
    topIndex--;
    return value;
}

bool SectorStack::isEmpty() const
{
    return topIndex < 0;
}

// ===========================================================================
//                              RadarSweep
// ===========================================================================
RadarSweep::RadarSweep(SpaceGraph* airspace)
{
    graph = airspace;
}

// Breadth first sweep: prints the sectors level by level using a custom queue.
int RadarSweep::bfsFrom(const string& sourceSector)
{
    int source = graph->findSector(sourceSector);
    if (source < 0)
    {
        cout << "Error: Unknown sector : " << sourceSector << endl;
        return 0;
    }
    int total = graph->getSectorCount();
    bool* visited = new bool[total];
    int* level = new int[total];
    for (int i = 0; i < total; i++)
    {
        visited[i] = false;
        level[i] = 0;
    }

    SectorQueue queue(total);
    visited[source] = true;
    queue.enqueue(source);
    int visitedCount = 0;
    int currentLevel = -1;

    cout << "   BFS radar sweep from " << graph->getSectorName(source) << " :"
         << endl;
    while (!queue.isEmpty())
    {
        int sector = queue.dequeue();
        visitedCount++;
        if (level[sector] != currentLevel)
        {
            currentLevel = level[sector];
            cout << endl << "      Level " << currentLevel << " : ";
        }
        cout << "[" << graph->getSectorName(sector) << "] ";

        AdjNode* walk = graph->getNeighbours(sector);
        while (walk != 0)
        {
            if (!visited[walk->to])
            {
                visited[walk->to] = true;
                level[walk->to] = level[sector] + 1;
                queue.enqueue(walk->to);
            }
            walk = walk->next;
        }
    }
    cout << endl << "      Sectors reached : " << visitedCount << " of "
         << total << endl;

    delete[] visited;
    delete[] level;
    return visitedCount;
}

// Depth first traversal using a custom stack of sector indices.
void RadarSweep::dfsFrom(const string& sourceSector)
{
    int source = graph->findSector(sourceSector);
    if (source < 0)
    {
        cout << "Error: Unknown sector : " << sourceSector << endl;
        return;
    }
    int total = graph->getSectorCount();
    bool* visited = new bool[total];
    for (int i = 0; i < total; i++)
    {
        visited[i] = false;
    }

    SectorStack stack(total * total + total);
    stack.push(source);

    cout << "   DFS sector traversal from " << graph->getSectorName(source)
         << " :" << endl << "      ";
    while (!stack.isEmpty())
    {
        int sector = stack.pop();
        if (visited[sector])
        {
            continue;
        }
        visited[sector] = true;
        cout << "[" << graph->getSectorName(sector) << "] ";

        AdjNode* walk = graph->getNeighbours(sector);
        while (walk != 0)
        {
            if (!visited[walk->to])
            {
                stack.push(walk->to);
            }
            walk = walk->next;
        }
    }
    cout << endl;
}

// Connectivity test used for checks such as "is the Restricted Zone reachable
// from the last known sector of a missing flight".
bool RadarSweep::isReachable(const string& from, const string& to)
{
    int source = graph->findSector(from);
    int target = graph->findSector(to);
    if (source < 0 || target < 0)
    {
        cout << "Error: Unknown sector in reachability check." << endl;
        return false;
    }
    int total = graph->getSectorCount();
    bool* visited = new bool[total];
    for (int i = 0; i < total; i++)
    {
        visited[i] = false;
    }

    SectorQueue queue(total);
    visited[source] = true;
    queue.enqueue(source);
    bool found = false;
    while (!queue.isEmpty() && !found)
    {
        int sector = queue.dequeue();
        if (sector == target)
        {
            found = true;
            break;
        }
        AdjNode* walk = graph->getNeighbours(sector);
        while (walk != 0)
        {
            if (!visited[walk->to])
            {
                visited[walk->to] = true;
                queue.enqueue(walk->to);
            }
            walk = walk->next;
        }
    }
    delete[] visited;
    return found;
}

// BFS from the Control Tower to the last known sector of a missing flight.
// The path itself is printed so the CRO can see where the sweep went.
bool RadarSweep::searchMissingFlight(const string& lastKnownSector)
{
    int source = graph->findSector("Control Tower");
    int target = graph->findSector(lastKnownSector);
    if (source < 0)
    {
        cout << "Error: Control Tower is not on the airspace map." << endl;
        return false;
    }
    if (target < 0)
    {
        cout << "Error: Unknown last known sector : " << lastKnownSector
             << endl;
        return false;
    }

    int total = graph->getSectorCount();
    bool* visited = new bool[total];
    int* parent = new int[total];
    for (int i = 0; i < total; i++)
    {
        visited[i] = false;
        parent[i] = -1;
    }

    SectorQueue queue(total);
    visited[source] = true;
    queue.enqueue(source);
    bool found = false;

    cout << "   Running BFS from Control Tower..." << endl;
    while (!queue.isEmpty())
    {
        int sector = queue.dequeue();
        if (sector == target)
        {
            found = true;
            break;
        }
        AdjNode* walk = graph->getNeighbours(sector);
        while (walk != 0)
        {
            if (!visited[walk->to])
            {
                visited[walk->to] = true;
                parent[walk->to] = sector;
                queue.enqueue(walk->to);
            }
            walk = walk->next;
        }
    }

    if (found)
    {
        // Rebuild the path by walking the parent pointers backwards.
        int* path = new int[total];
        int length = 0;
        int walk = target;
        while (walk != -1)
        {
            path[length] = walk;
            length++;
            walk = parent[walk];
        }
        cout << "   Path: ";
        for (int i = length - 1; i >= 0; i--)
        {
            cout << graph->getSectorName(path[i]);
            if (i > 0)
            {
                cout << " -> ";
            }
        }
        cout << endl;
        delete[] path;
    }
    else
    {
        cout << "   No radar path from Control Tower to "
             << graph->getSectorName(target) << "." << endl;
    }

    delete[] visited;
    delete[] parent;
    return found;
}

// Every sector within maxHops hops of the source (level order, custom queue).
void RadarSweep::displayWithinHops(const string& sourceSector, int maxHops)
{
    int source = graph->findSector(sourceSector);
    if (source < 0)
    {
        cout << "Error: Unknown sector : " << sourceSector << endl;
        return;
    }
    int total = graph->getSectorCount();
    bool* visited = new bool[total];
    int* hops = new int[total];
    for (int i = 0; i < total; i++)
    {
        visited[i] = false;
        hops[i] = 0;
    }

    SectorQueue queue(total);
    visited[source] = true;
    queue.enqueue(source);

    cout << "   Sectors within " << maxHops << " hop(s) of "
         << graph->getSectorName(source) << " :" << endl << "      ";
    while (!queue.isEmpty())
    {
        int sector = queue.dequeue();
        if (sector != source && hops[sector] <= maxHops)
        {
            cout << "[" << graph->getSectorName(sector) << " : " << hops[sector]
                 << " hop] ";
        }
        if (hops[sector] >= maxHops)
        {
            continue;
        }
        AdjNode* walk = graph->getNeighbours(sector);
        while (walk != 0)
        {
            if (!visited[walk->to])
            {
                visited[walk->to] = true;
                hops[walk->to] = hops[sector] + 1;
                queue.enqueue(walk->to);
            }
            walk = walk->next;
        }
    }
    cout << endl;

    delete[] visited;
    delete[] hops;
}
