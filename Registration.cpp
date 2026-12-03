// ============================================================================
// Registration.cpp
// Module 1 : Aircraft and Crew Registry
// ============================================================================
#include "Registration.h"
#include <iostream>

using namespace std;

// ===========================================================================
//                           FlightHashTable
// ===========================================================================

// Allocate the array and mark every slot empty.
FlightHashTable::FlightHashTable()
{
    tableSize = TABLE_SIZE;
    table = new Flight * [tableSize];
    slotState = new int[tableSize];
    for (int i = 0; i < tableSize; i++)
    {
        table[i] = 0;
        slotState[i] = SLOT_EMPTY;
    }
    itemCount = 0;
    collisionCount = 0;
    longestProbe = 0;
}

// Release only the arrays. The flight records themselves are owned by the
// registry list, so they must not be deleted twice.
FlightHashTable::~FlightHashTable()
{
    delete[] table;
    delete[] slotState;
}

// Weighted character sum folded into the table size. The multiplier 31 keeps
// callsigns that share a prefix (BB-876 / BB-876) far apart.
int FlightHashTable::hashFunction(const string& callsign) const
{
    unsigned long sum = 0;
    for (int i = 0; i < (int)callsign.length(); i++)
    {
        sum = (sum * 31 + (unsigned char)callsign[i]) % (unsigned long)tableSize;
    }
    return (int)sum;
}

// Insert with linear probing. A duplicate callsign overwrites the old pointer.
void FlightHashTable::insert(const string& callsign, Flight* flight)
{
    if (itemCount >= tableSize)
    {
        cout << "Error: hash table is full, cannot index " << callsign << endl;
        return;
    }

    int start = hashFunction(callsign);
    int probe = 0;
    while (probe < tableSize)
    {
        int index = (start + probe) % tableSize;

        if (slotState[index] == SLOT_USED && table[index] != 0 &&
            table[index]->callsign == callsign)
        {
            table[index] = flight;          // same callsign, refresh pointer
            return;
        }
        if (slotState[index] != SLOT_USED)
        {
            table[index] = flight;
            slotState[index] = SLOT_USED;
            itemCount++;
            if (probe > longestProbe)
            {
                longestProbe = probe;
            }
            return;
        }
        collisionCount++;                    // slot busy, keep probing
        probe++;
    }
    cout << "Error: unable to index flight " << callsign << endl;
}

// Linear probe until the callsign is found or an empty slot is reached.
Flight* FlightHashTable::find(const string& callsign) const
{
    int start = hashFunction(callsign);
    for (int probe = 0; probe < tableSize; probe++)
    {
        int index = (start + probe) % tableSize;
        if (slotState[index] == SLOT_EMPTY)
        {
            return 0;                        // never stored, stop early
        }
        if (slotState[index] == SLOT_USED && table[index] != 0 &&
            table[index]->callsign == callsign)
        {
            return table[index];
        }
    }
    return 0;
}

// Removal leaves a tombstone so that later probe chains are not broken.
bool FlightHashTable::remove(const string& callsign)
{
    int start = hashFunction(callsign);
    for (int probe = 0; probe < tableSize; probe++)
    {
        int index = (start + probe) % tableSize;
        if (slotState[index] == SLOT_EMPTY)
        {
            return false;
        }
        if (slotState[index] == SLOT_USED && table[index] != 0 &&
            table[index]->callsign == callsign)
        {
            table[index] = 0;
            slotState[index] = SLOT_DELETED;
            itemCount--;
            return true;
        }
    }
    return false;
}

// Load factor, collisions and longest probe chain.
void FlightHashTable::displayStats() const
{
    double load = (double)itemCount / (double)tableSize;
    cout << "+----------------------------------------------------------+" << endl;
    cout << "|  HASH TABLE (linear probing) STATISTICS                  |" << endl;
    cout << "+----------------------------------------------------------+" << endl;
    cout << "   Table size (prime)   : " << tableSize << endl;
    cout << "   Stored flights       : " << itemCount << endl;
    cout << "   Load factor          : " << load << endl;
    cout << "   Collisions on insert : " << collisionCount << endl;
    cout << "   Longest probe chain  : " << longestProbe << endl;
    cout << "+----------------------------------------------------------+" << endl;
}

// ===========================================================================
//                             Registration
// ===========================================================================

Registration::Registration()
{
    flightHead = 0;
    flightTail = 0;
    crewHead = 0;
    flightCount = 0;
}

// Free every dynamically allocated flight and crew record.
Registration::~Registration()
{
    Flight* f = flightHead;
    while (f != 0)
    {
        Flight* dead = f;
        f = f->next;
        delete[] dead->route;
        delete dead;
    }
    Crew* c = crewHead;
    while (c != 0)
    {
        Crew* dead = c;
        c = c->next;
        delete dead;
    }
    flightHead = 0;
    flightTail = 0;
    crewHead = 0;
}

// Allocate one flight record with its simulation fields reset.
Flight* Registration::createFlight(const string& callsign, const string& type,
                                   const string& airline, const string& origin,
                                   const string& destination, int passengers,
                                   int fuel, const string& sector,
                                   const string& runway, int priority,
                                   int arrivalTick)
{
    Flight* f = new Flight;
    f->callsign = callsign;
    f->aircraftType = type;
    f->airline = airline;
    f->origin = origin;
    f->destination = destination;
    f->passengerCount = passengers;
    f->fuelRemaining = fuel;
    f->currentSector = sector;
    f->assignedRunway = runway;
    f->priorityLevel = priority;
    f->arrivalTick = arrivalTick;

    f->status = ST_ACTIVE;
    f->emergencyTick = arrivalTick;
    f->escalationWindow = 0;
    f->threatName = "";
    f->route = 0;
    f->routeLength = 0;
    f->routeIndex = 0;
    f->edgeTicksLeft = 0;
    f->next = 0;
    return f;
}

// Insert at the tail of the singly linked list and index it in the hash table.
void Registration::addFlight(Flight* flight)
{
    if (flight == 0)
    {
        return;
    }
    flight->next = 0;
    if (flightHead == 0)
    {
        flightHead = flight;
        flightTail = flight;
    }
    else
    {
        flightTail->next = flight;
        flightTail = flight;
    }
    flightCount++;
    table.insert(flight->callsign, flight);
}

// Remove from the list and from the hash table, then free the record.
bool Registration::removeFlight(const string& callsign)
{
    Flight* current = flightHead;
    Flight* previous = 0;
    while (current != 0 && current->callsign != callsign)
    {
        previous = current;
        current = current->next;
    }
    if (current == 0)
    {
        return false;
    }
    if (previous == 0)
    {
        flightHead = current->next;
    }
    else
    {
        previous->next = current->next;
    }
    if (current == flightTail)
    {
        flightTail = previous;
    }
    table.remove(callsign);
    delete[] current->route;
    delete current;
    flightCount--;
    return true;
}

// One tick of fuel burn for every flight still in the air.
void Registration::updateAllFlights()
{
    Flight* f = flightHead;
    while (f != 0)
    {
        if ((f->status == ST_ACTIVE || f->status == ST_CLEARED) &&
            f->fuelRemaining > 0)
        {
            int before = f->fuelRemaining;
            f->fuelRemaining--;
            cout << "  " << f->callsign << " fuel " << before << " -> "
                 << f->fuelRemaining << endl;
        }
        f = f->next;
    }
}

// Print the whole registry.
void Registration::displayAllFlights() const
{
    cout << "+----------------------------------------------------------+" << endl;
    cout << "|  FLIGHT RECORDS (singly linked list)                     |" << endl;
    cout << "+----------------------------------------------------------+" << endl;
    if (flightHead == 0)
    {
        cout << "   No active flights in the registry." << endl;
    }
    Flight* f = flightHead;
    while (f != 0)
    {
        cout << "   " << f->callsign << " | " << f->aircraftType << " | "
             << f->airline << " | " << f->origin << " -> " << f->destination
             << endl;
        cout << "      Pax " << f->passengerCount << " | Fuel "
             << f->fuelRemaining << " | Sector " << f->currentSector
             << " | Runway " << f->assignedRunway << " | Priority "
             << f->priorityLevel << " | Arrival tick " << f->arrivalTick << endl;
        cout << "      Pilot " << getPilotName(f->callsign) << endl;
        f = f->next;
    }
    cout << "+----------------------------------------------------------+" << endl;
}

// Lookup by callsign through the hash table (near-instant).
Flight* Registration::findFlight(const string& callsign) const
{
    return table.find(callsign);
}

// Append one crew record.
void Registration::addCrew(const string& employeeID, const string& name,
                           const string& role, const string& callsign)
{
    Crew* c = new Crew;
    c->employeeID = employeeID;
    c->name = name;
    c->role = role;
    c->assignedCallsign = callsign;
    c->next = 0;

    if (crewHead == 0)
    {
        crewHead = c;
    }
    else
    {
        Crew* walk = crewHead;
        while (walk->next != 0)
        {
            walk = walk->next;
        }
        walk->next = c;
    }
}

void Registration::displayAllCrew() const
{
    cout << "+----------------------------------------------------------+" << endl;
    cout << "|  CREW MEMBERS                                            |" << endl;
    cout << "+----------------------------------------------------------+" << endl;
    if (crewHead == 0)
    {
        cout << "   No crew records loaded." << endl;
    }
    Crew* c = crewHead;
    while (c != 0)
    {
        cout << "   " << c->employeeID << " | " << c->name << " | " << c->role
             << " | " << c->assignedCallsign << endl;
        c = c->next;
    }
    cout << "+----------------------------------------------------------+" << endl;
}

// Pilot in command of a flight, used on the radar display and command log.
string Registration::getPilotName(const string& callsign) const
{
    Crew* c = crewHead;
    while (c != 0)
    {
        if (c->assignedCallsign == callsign)
        {
            if (c->role.find("Captain") != string::npos ||
                c->role.find("Pilot") != string::npos)
            {
                return c->name;
            }
        }
        c = c->next;
    }
    return "Unassigned";
}

Flight* Registration::getHead() const
{
    return flightHead;
}

int Registration::getFlightCount() const
{
    return flightCount;
}

void Registration::displayHashStats() const
{
    table.displayStats();
}
