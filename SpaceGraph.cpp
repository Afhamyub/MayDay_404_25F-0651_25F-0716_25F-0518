// ============================================================================
// SpaceGraph.cpp
// Module 6 : Airspace Network
// ============================================================================
#include "SpaceGraph.h"
#include <iostream>

using namespace std;

SpaceGraph::SpaceGraph()
{
    capacity = 8;
    sectorCount = 0;

    sectorNames = new string[capacity];
    adjacencyList = new AdjNode * [capacity];
    adjacencyMatrix = new int* [capacity];
    for (int i = 0; i < capacity; i++)
    {
        adjacencyList[i] = 0;
        adjacencyMatrix[i] = new int[capacity];
        for (int j = 0; j < capacity; j++)
        {
            adjacencyMatrix[i][j] = 0;
        }
    }
}

SpaceGraph::~SpaceGraph()
{
    for (int i = 0; i < capacity; i++)
    {
        AdjNode* walk = adjacencyList[i];
        while (walk != 0)
        {
            AdjNode* dead = walk;
            walk = walk->next;
            delete dead;
        }
        delete[] adjacencyMatrix[i];
    }
    delete[] adjacencyList;
    delete[] adjacencyMatrix;
    delete[] sectorNames;
}

// Double every representation when the airspace grows (new sectors can be
// added at run time without rewriting the engine).
void SpaceGraph::grow()
{
    int newCapacity = capacity * 2;

    string* names = new string[newCapacity];
    AdjNode** lists = new AdjNode * [newCapacity];
    int** matrix = new int* [newCapacity];

    for (int i = 0; i < newCapacity; i++)
    {
        lists[i] = 0;
        matrix[i] = new int[newCapacity];
        for (int j = 0; j < newCapacity; j++)
        {
            matrix[i][j] = 0;
        }
    }
    for (int i = 0; i < sectorCount; i++)
    {
        names[i] = sectorNames[i];
        lists[i] = adjacencyList[i];
        for (int j = 0; j < sectorCount; j++)
        {
            matrix[i][j] = adjacencyMatrix[i][j];
        }
    }
    for (int i = 0; i < capacity; i++)
    {
        delete[] adjacencyMatrix[i];
    }
    delete[] adjacencyMatrix;
    delete[] adjacencyList;
    delete[] sectorNames;

    sectorNames = names;
    adjacencyList = lists;
    adjacencyMatrix = matrix;
    capacity = newCapacity;
}

string SpaceGraph::toLower(const string& text)
{
    string lower = text;
    for (int i = 0; i < (int)lower.length(); i++)
    {
        if (lower[i] >= 'A' && lower[i] <= 'Z')
        {
            lower[i] = (char)(lower[i] - 'A' + 'a');
        }
    }
    return lower;
}

// Register a sector. An already known name keeps its index.
int SpaceGraph::addSector(const string& name)
{
    int existing = findSector(name);
    if (existing >= 0)
    {
        return existing;
    }
    if (sectorCount == capacity)
    {
        grow();
    }
    sectorNames[sectorCount] = name;
    adjacencyList[sectorCount] = 0;
    sectorCount++;
    return sectorCount - 1;
}

// Corridors are flown in both directions, so both representations are updated
// symmetrically.
void SpaceGraph::addCorridor(const string& fromName, const string& toName,
                             int weightTicks)
{
    int from = addSector(fromName);
    int to = addSector(toName);
    if (from < 0 || to < 0 || from == to)
    {
        cout << "Error: Invalid corridor, it was not added." << endl;
        return;
    }
    if (weightTicks <= 0)
    {
        weightTicks = 1;
    }

    AdjNode* forward = new AdjNode;
    forward->to = to;
    forward->weight = weightTicks;
    forward->next = adjacencyList[from];
    adjacencyList[from] = forward;

    AdjNode* backward = new AdjNode;
    backward->to = from;
    backward->weight = weightTicks;
    backward->next = adjacencyList[to];
    adjacencyList[to] = backward;

    adjacencyMatrix[from][to] = weightTicks;
    adjacencyMatrix[to][from] = weightTicks;
}

// Used when a cyber attack is not countered in time: one corridor is removed
// from the graph.
bool SpaceGraph::removeCorridor(int from, int to)
{
    if (from < 0 || to < 0 || from >= sectorCount || to >= sectorCount)
    {
        return false;
    }
    if (adjacencyMatrix[from][to] == 0)
    {
        return false;
    }
    adjacencyMatrix[from][to] = 0;
    adjacencyMatrix[to][from] = 0;

    for (int pass = 0; pass < 2; pass++)
    {
        int source = (pass == 0) ? from : to;
        int target = (pass == 0) ? to : from;
        AdjNode* walk = adjacencyList[source];
        AdjNode* previous = 0;
        while (walk != 0)
        {
            if (walk->to == target)
            {
                if (previous == 0)
                {
                    adjacencyList[source] = walk->next;
                }
                else
                {
                    previous->next = walk->next;
                }
                delete walk;
                break;
            }
            previous = walk;
            walk = walk->next;
        }
    }
    return true;
}

// Constant-time edge weight lookup for Dijkstra.
int SpaceGraph::getWeight(int from, int to) const
{
    if (from < 0 || to < 0 || from >= sectorCount || to >= sectorCount)
    {
        return 0;
    }
    return adjacencyMatrix[from][to];
}

void SpaceGraph::displayAdjacencyList() const
{
    cout << "+----------------------------------------------------------+" << endl;
    cout << "|  AIRSPACE NETWORK - ADJACENCY LIST                       |" << endl;
    cout << "+----------------------------------------------------------+" << endl;
    for (int i = 0; i < sectorCount; i++)
    {
        cout << "   " << sectorNames[i] << " :";
        AdjNode* walk = adjacencyList[i];
        if (walk == 0)
        {
            cout << " <no corridor>";
        }
        while (walk != 0)
        {
            cout << " -> " << sectorNames[walk->to] << "(" << walk->weight
                 << ")";
            walk = walk->next;
        }
        cout << endl;
    }
    cout << "+----------------------------------------------------------+" << endl;
}

void SpaceGraph::displayAdjacencyMatrix() const
{
    cout << "+----------------------------------------------------------+" << endl;
    cout << "|  AIRSPACE NETWORK - ADJACENCY MATRIX (ticks)              |" << endl;
    cout << "+----------------------------------------------------------+" << endl;
    cout << "        ";
    for (int j = 0; j < sectorCount; j++)
    {
        cout << "S" << j << "  ";
    }
    cout << endl;
    for (int i = 0; i < sectorCount; i++)
    {
        cout << "   S" << i << " : ";
        for (int j = 0; j < sectorCount; j++)
        {
            cout << " " << adjacencyMatrix[i][j] << "  ";
        }
        cout << "  " << sectorNames[i] << endl;
    }
    cout << "+----------------------------------------------------------+" << endl;
}

int SpaceGraph::getSectorCount() const
{
    return sectorCount;
}

// Exact match first, then case-insensitive prefix match in both directions so
// that short names from flights.txt ("Runway 04") resolve to the full sector
// label of airspace.txt ("Runway 04 (East)"), then a plain substring match so
// that a bare runway number ("17") also resolves to "Runway 17 (South)" as
// shown in the manual's sample output.
int SpaceGraph::findSector(const string& name) const
{
    if (name == "")
    {
        return -1;
    }
    for (int i = 0; i < sectorCount; i++)
    {
        if (sectorNames[i] == name)
        {
            return i;
        }
    }
    string wanted = toLower(name);
    for (int i = 0; i < sectorCount; i++)
    {
        string have = toLower(sectorNames[i]);
        if (have.length() >= wanted.length() &&
            have.compare(0, wanted.length(), wanted) == 0)
        {
            return i;
        }
        if (wanted.length() >= have.length() &&
            wanted.compare(0, have.length(), have) == 0)
        {
            return i;
        }
    }
    for (int i = 0; i < sectorCount; i++)
    {
        string have = toLower(sectorNames[i]);
        if (have.find(wanted) != string::npos)
        {
            return i;
        }
    }
    return -1;
}

string SpaceGraph::getSectorName(int index) const
{
    if (index < 0 || index >= sectorCount)
    {
        return "<unknown sector>";
    }
    return sectorNames[index];
}

AdjNode* SpaceGraph::getNeighbours(int index) const
{
    if (index < 0 || index >= sectorCount)
    {
        return 0;
    }
    return adjacencyList[index];
}

bool SpaceGraph::isRunway(int index) const
{
    if (index < 0 || index >= sectorCount)
    {
        return false;
    }
    string lower = toLower(sectorNames[index]);
    return lower.compare(0, 6, "runway") == 0;
}

// Only Runway 09 and Runway 12 are emergency capable (section 6.3).
bool SpaceGraph::isEmergencyRunway(int index) const
{
    if (!isRunway(index))
    {
        return false;
    }
    string name = sectorNames[index];
    return name.find("09") != string::npos || name.find("12") != string::npos;
}
