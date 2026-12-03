// ============================================================================
// Registration.h
// Module 1 : Aircraft and Crew Registry  (Phase 1 - Linear Structures)
//
// Holds the two record types of the game (Flight and Crew), the singly linked
// list that owns every active flight, and the custom hash table (linear
// probing) that gives the CRO near-instant lookup by callsign.
// ============================================================================
#ifndef REGISTRATION_H
#define REGISTRATION_H

#include <string>

// ---------------------------------------------------------------------------
// Flight status values used by the simulation (Module 10)
// ---------------------------------------------------------------------------
const int ST_ACTIVE = 0;   // in its sector, holding, no landing clearance yet
const int ST_CLEARED = 1;  // cleared for a runway, moving along its route
const int ST_LANDED = 2;   // landed safely (removed from every structure)
const int ST_CRASHED = 3;  // crashed (fuel out or forced crash)
const int ST_RESOLVED = 4; // hostile aircraft cleared / intercepted

// Priority levels (1 = most urgent) exactly as given in Table 7
const int PR_WAR = 1;
const int PR_HIJACK = 2;
const int PR_CYBER = 3;
const int PR_MISSING = 4;
const int PR_FUEL = 5;
const int PR_MEDICAL = 6;
const int PR_WEATHER = 7;
const int PR_MECHANICAL = 8;
const int PR_NORMAL = 9;

// Size of the hash table. Must stay a prime number.
const int TABLE_SIZE = 101;

// ---------------------------------------------------------------------------
// One flight record. The singly linked list node is the record itself, so the
// registry is the single owner of all flight data during a game.
// ---------------------------------------------------------------------------
struct Flight
{
    // ---- record fields required by Module 1 --------------------------------
    std::string callsign;
    std::string aircraftType;
    std::string airline;
    std::string origin;        // From
    std::string destination;    // To
    int passengerCount;
    int fuelRemaining;          // measured in ticks
    std::string currentSector;
    std::string assignedRunway;
    int arrivalTick;
    int priorityLevel;

    // ---- simulation state needed by the game loop --------------------------
    int status;                 // ST_* value above
    int emergencyTick;          // tick on which the current emergency started
    int escalationWindow;       // ticks allowed before the emergency fails
    std::string threatName;     // hijacker / hostile group label (Table 5)
    int* route;                 // sector indices from current sector to runway
    int routeLength;            // number of sectors stored in route
    int routeIndex;             // index of the sector the flight is sitting in
    int edgeTicksLeft;          // ticks still to burn on the current corridor

    Flight* next;               // next node of the singly linked list
};

// ---------------------------------------------------------------------------
// One crew record.
// ---------------------------------------------------------------------------
struct Crew
{
    std::string employeeID;
    std::string name;
    std::string role;           // Pilot / Co-Pilot / Cabin Crew ...
    std::string assignedCallsign;
    Crew* next;
};

// ---------------------------------------------------------------------------
// Custom hash table with LINEAR PROBING (no chaining).
// Every slot of the table array is either empty, occupied or a tombstone.
// ---------------------------------------------------------------------------
class FlightHashTable
{
private:
    static const int SLOT_EMPTY = 0;
    static const int SLOT_USED = 1;
    static const int SLOT_DELETED = 2;   // tombstone, probing continues over it

    Flight** table;       // array of flight pointers, one per slot
    int* slotState;       // state of every slot
    int tableSize;        // prime table size
    int itemCount;        // number of stored flights
    int collisionCount;   // total collisions seen while inserting
    int longestProbe;     // longest probe chain seen while inserting

    // Hash function: weighted sum of the characters of the callsign.
    int hashFunction(const std::string& callsign) const;

public:
    FlightHashTable();
    ~FlightHashTable();

    void insert(const std::string& callsign, Flight* flight);
    Flight* find(const std::string& callsign) const;
    bool remove(const std::string& callsign);          // leaves a tombstone
    void displayStats() const;      // load factor, collisions, probe chain
};

// ---------------------------------------------------------------------------
// Module 1 class : the aircraft and crew registry.
// ---------------------------------------------------------------------------
class Registration
{
private:
    Flight* flightHead;   // head of the singly linked list of flights
    Flight* flightTail;   // tail pointer so addFlight() inserts in O(1)
    Crew* crewHead;       // head of the singly linked list of crew records
    int flightCount;
    FlightHashTable table;

public:
    Registration();
    ~Registration();

    // ---- flight list operations -------------------------------------------
    Flight* createFlight(const std::string& callsign, const std::string& type,
                         const std::string& airline, const std::string& origin,
                         const std::string& destination, int passengers,
                         int fuel, const std::string& sector,
                         const std::string& runway, int priority,
                         int arrivalTick);
    void addFlight(Flight* flight);                 // insert at tail + hash
    bool removeFlight(const std::string& callsign); // list + hash removal
    void updateAllFlights();                        // one tick of fuel burn
    void displayAllFlights() const;
    Flight* findFlight(const std::string& callsign) const;  // via hash table

    // ---- crew list operations ---------------------------------------------
    void addCrew(const std::string& employeeID, const std::string& name,
                 const std::string& role, const std::string& callsign);
    void displayAllCrew() const;
    std::string getPilotName(const std::string& callsign) const;

    // ---- accessors used by the game engine --------------------------------
    Flight* getHead() const;
    int getFlightCount() const;
    void displayHashStats() const;
};

#endif
