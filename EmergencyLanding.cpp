// ============================================================================
// EmergencyLanding.cpp
// Module 2 : Landing & Emergency Dispatch
// ============================================================================
#include "EmergencyLanding.h"
#include <iostream>

using namespace std;

EmergencyLanding::EmergencyLanding()
{
    queueCapacity = 16;
    queueData = new Flight * [queueCapacity];
    for (int i = 0; i < queueCapacity; i++)
    {
        queueData[i] = 0;
    }
    queueFront = 0;
    queueRear = -1;
    queueCount = 0;

    heapCapacity = 16;
    heapData = new Flight * [heapCapacity];
    for (int i = 0; i < heapCapacity; i++)
    {
        heapData[i] = 0;
    }
    heapCount = 0;
}

// Only the arrays belong to this class, the flight records belong to Module 1.
EmergencyLanding::~EmergencyLanding()
{
    delete[] queueData;
    delete[] heapData;
}

// Double the circular queue, copying the elements in logical order.
void EmergencyLanding::growQueue()
{
    int newCapacity = queueCapacity * 2;
    Flight** bigger = new Flight * [newCapacity];
    for (int i = 0; i < queueCount; i++)
    {
        bigger[i] = queueData[(queueFront + i) % queueCapacity];
    }
    for (int i = queueCount; i < newCapacity; i++)
    {
        bigger[i] = 0;
    }
    delete[] queueData;
    queueData = bigger;
    queueCapacity = newCapacity;
    queueFront = 0;
    queueRear = queueCount - 1;
}

void EmergencyLanding::growHeap()
{
    int newCapacity = heapCapacity * 2;
    Flight** bigger = new Flight * [newCapacity];
    for (int i = 0; i < heapCount; i++)
    {
        bigger[i] = heapData[i];
    }
    for (int i = heapCount; i < newCapacity; i++)
    {
        bigger[i] = 0;
    }
    delete[] heapData;
    heapData = bigger;
    heapCapacity = newCapacity;
}

// ---------------------------------------------------------------------------
//                           Normal arrivals (queue)
// ---------------------------------------------------------------------------
void EmergencyLanding::enqueueNormal(Flight* flight)
{
    if (flight == 0)
    {
        return;
    }
    if (queueCount == queueCapacity)
    {
        growQueue();
    }
    queueRear = (queueRear + 1) % queueCapacity;
    queueData[queueRear] = flight;
    queueCount++;
}

Flight* EmergencyLanding::dequeueNormal()
{
    if (queueCount == 0)
    {
        return 0;
    }
    Flight* f = queueData[queueFront];
    queueData[queueFront] = 0;
    queueFront = (queueFront + 1) % queueCapacity;
    queueCount--;
    return f;
}

Flight* EmergencyLanding::frontNormal() const
{
    if (queueCount == 0)
    {
        return 0;
    }
    return queueData[queueFront];
}

bool EmergencyLanding::isEmptyNormal() const
{
    return queueCount == 0;
}

void EmergencyLanding::displayNormalQueue() const
{
    cout << "   NORMAL ARRIVAL QUEUE (FIFO) : " << queueCount << " flight(s)" << endl;
    if (queueCount == 0)
    {
        cout << "      <empty>" << endl;
        return;
    }
    for (int i = 0; i < queueCount; i++)
    {
        Flight* f = queueData[(queueFront + i) % queueCapacity];
        cout << "      " << (i + 1) << ". " << f->callsign << " -> "
             << f->assignedRunway << " (arrival tick " << f->arrivalTick
             << ", fuel " << f->fuelRemaining << ")" << endl;
    }
}

// ---------------------------------------------------------------------------
//                        Emergency arrivals (min-heap)
// ---------------------------------------------------------------------------

// Lower priorityLevel first, then the earlier arrivalTick.
bool EmergencyLanding::hasHigherPriority(Flight* a, Flight* b) const
{
    if (a->priorityLevel != b->priorityLevel)
    {
        return a->priorityLevel < b->priorityLevel;
    }
    return a->arrivalTick < b->arrivalTick;
}

void EmergencyLanding::swapNodes(int i, int j)
{
    Flight* temp = heapData[i];
    heapData[i] = heapData[j];
    heapData[j] = temp;
}

void EmergencyLanding::heapifyUp(int index)
{
    while (index > 0)
    {
        int parent = (index - 1) / 2;
        if (hasHigherPriority(heapData[index], heapData[parent]))
        {
            swapNodes(index, parent);
            index = parent;
        }
        else
        {
            return;
        }
    }
}

void EmergencyLanding::heapifyDown(int index)
{
    while (true)
    {
        int left = 2 * index + 1;
        int right = 2 * index + 2;
        int best = index;

        if (left < heapCount && hasHigherPriority(heapData[left], heapData[best]))
        {
            best = left;
        }
        if (right < heapCount && hasHigherPriority(heapData[right], heapData[best]))
        {
            best = right;
        }
        if (best == index)
        {
            return;
        }
        swapNodes(index, best);
        index = best;
    }
}

void EmergencyLanding::insertEmergency(Flight* flight)
{
    if (flight == 0)
    {
        return;
    }
    if (heapCount == heapCapacity)
    {
        growHeap();
    }
    heapData[heapCount] = flight;
    heapCount++;
    heapifyUp(heapCount - 1);
}

Flight* EmergencyLanding::extractMin()
{
    if (heapCount == 0)
    {
        return 0;
    }
    Flight* top = heapData[0];
    heapData[0] = heapData[heapCount - 1];
    heapData[heapCount - 1] = 0;
    heapCount--;
    if (heapCount > 0)
    {
        heapifyDown(0);
    }
    return top;
}

Flight* EmergencyLanding::peekMin() const
{
    if (heapCount == 0)
    {
        return 0;
    }
    return heapData[0];
}

bool EmergencyLanding::isEmptyHeap() const
{
    return heapCount == 0;
}

void EmergencyLanding::displayHeap() const
{
    cout << "   EMERGENCY DISPATCH MIN-HEAP : " << heapCount << " flight(s)" << endl;
    if (heapCount == 0)
    {
        cout << "      <empty>" << endl;
        return;
    }
    for (int i = 0; i < heapCount; i++)
    {
        Flight* f = heapData[i];
        cout << "      [" << i << "] " << f->callsign << " priority "
             << f->priorityLevel << " arrival tick " << f->arrivalTick
             << " -> " << f->assignedRunway << endl;
    }
}

// Normal queue is served first, otherwise the most urgent emergency.
Flight* EmergencyLanding::processNextLanding()
{
    if (!isEmptyNormal())
    {
        return dequeueNormal();
    }
    return extractMin();
}

int EmergencyLanding::getEmergencyCount() const
{
    return heapCount;
}

// Compact both structures so a landed or crashed flight is never dispatched.
void EmergencyLanding::removeFlight(const string& callsign)
{
    // Rebuild the queue without the flight.
    int kept = 0;
    Flight** survivors = new Flight * [queueCapacity];
    for (int i = 0; i < queueCount; i++)
    {
        Flight* f = queueData[(queueFront + i) % queueCapacity];
        if (f != 0 && f->callsign != callsign)
        {
            survivors[kept] = f;
            kept++;
        }
    }
    for (int i = 0; i < kept; i++)
    {
        queueData[i] = survivors[i];
    }
    for (int i = kept; i < queueCapacity; i++)
    {
        queueData[i] = 0;
    }
    delete[] survivors;
    queueFront = 0;
    queueRear = kept - 1;
    queueCount = kept;

    // Rebuild the heap without the flight.
    int oldCount = heapCount;
    Flight** old = new Flight * [oldCount > 0 ? oldCount : 1];
    for (int i = 0; i < oldCount; i++)
    {
        old[i] = heapData[i];
    }
    heapCount = 0;
    for (int i = 0; i < oldCount; i++)
    {
        if (old[i] != 0 && old[i]->callsign != callsign)
        {
            insertEmergency(old[i]);
        }
    }
    delete[] old;
}
