// ============================================================================
// EmergencyLanding.h
// Module 2 : Landing & Emergency Dispatch  (Phase 1 - Linear Structures)
//
// Normal arrivals are processed FIFO through a custom circular-array queue.
// Emergency arrivals are dispatched through a custom array based min-heap that
// compares priorityLevel first and arrivalTick second (earlier flight wins on
// a tie).
// ============================================================================
#ifndef EMERGENCYLANDING_H
#define EMERGENCYLANDING_H

#include "Registration.h"

class EmergencyLanding
{
private:
    // ---- normal arrivals : circular array queue ---------------------------
    Flight** queueData;
    int queueCapacity;
    int queueFront;
    int queueRear;
    int queueCount;

    // ---- emergency arrivals : min-heap ------------------------------------
    Flight** heapData;
    int heapCapacity;
    int heapCount;

    void growQueue();
    void growHeap();

    // True when flight a must be dispatched before flight b.
    bool hasHigherPriority(Flight* a, Flight* b) const;
    void heapifyUp(int index);
    void heapifyDown(int index);
    void swapNodes(int i, int j);

public:
    EmergencyLanding();
    ~EmergencyLanding();

    // ---- queue operations --------------------------------------------------
    void enqueueNormal(Flight* flight);
    Flight* dequeueNormal();
    Flight* frontNormal() const;
    bool isEmptyNormal() const;
    void displayNormalQueue() const;

    // ---- heap operations ---------------------------------------------------
    void insertEmergency(Flight* flight);
    Flight* extractMin();
    Flight* peekMin() const;
    bool isEmptyHeap() const;
    void displayHeap() const;

    // Normal queue first, otherwise the highest priority emergency.
    Flight* processNextLanding();

    int getEmergencyCount() const;

    // Drop a flight that has landed or crashed from both structures.
    void removeFlight(const std::string& callsign);
};

#endif
