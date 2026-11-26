// ============================================================================
// GameEngine.h
// Module 10 : Game Loop & UI  (Phase 4 - Integration)
//
// This module ties every other module into one playable loop: one iteration is
// one turn = one tick = 30 simulated seconds. It owns the registry, the
// dispatch structures, the command history, both trees, the airspace graph and
// all graph algorithms, plus the missing-flight roster (the separate missing-flights list).
// ============================================================================
#ifndef GAMEENGINE_H
#define GAMEENGINE_H

#include "Registration.h"
#include "EmergencyLanding.h"
#include "CommandHistory.h"
#include "BSTflight.h"
#include "AVLflight.h"
#include "SpaceGraph.h"
#include "RadarSweep.h"
#include "RouteFinder.h"
#include "RadarMST.h"
#include "LeaderBoard.h"

// ---------------------------------------------------------------------------
// One missing flight. Missing flights are NOT in the registry, the hash table,
// the BST or the AVL: they live in their own list and do not consume fuel.
// ---------------------------------------------------------------------------
struct MissingFlight
{
    std::string name;
    std::string lastKnownSector;
    int tickWindow;
    int credibilityThreshold;
    int spawnTick;
    bool located;
    MissingFlight* next;
};

// The missing roster: the separate list of flights lost from radar.
class MissingFlightList
{
private:
    MissingFlight* head;
    int count;

public:
    MissingFlightList();
    ~MissingFlightList();
    void add(const std::string& name, const std::string& sector, int window,
             int threshold, int spawnTick);
    MissingFlight* findBySector(const std::string& sector) const;
    MissingFlight* getHead() const;
    void display() const;
    int getPendingCount() const;
};

class GameEngine
{
private:
    // ---- modules ----------------------------------------------------------
    Registration registry;          // Module 1
    EmergencyLanding dispatch;      // Module 2
    CommandHistory history;         // Module 3
    BSTflight manifest;             // Module 4
    AVLflight flightIndex;          // Module 5
    SpaceGraph graph;               // Module 6
    RadarSweep* sweep;              // Module 7
    RouteFinder* router;            // Module 8
    RadarMST* radarTree;            // Module 9
    LeaderBoard board;              // Module 11
    ScenarioList scenario;
    MissingFlightList missingList;
    Rules rules;

    Flight* pendingHead;            // flights waiting for their arrival tick

    // ---- game state -------------------------------------------------------
    std::string croName;
    int tick;
    int actionsLeft;
    int credibility;
    bool gameOver;
    bool playerWon;
    bool returnedToMenu;
    std::string failureCause;

    // ---- score counters ---------------------------------------------------
    int flightsLanded;
    int emergenciesResolved;
    int crashCount;
    int hijackCount;
    int breachCount;
    int missingFoundCount;
    int warCounteredCount;

    // ---- cyber alert state ------------------------------------------------
    bool cyberActive;
    std::string cyberSector;
    std::string cyberGroup;
    int cyberTick;
    int cyberWindow;
    bool corridorDisabled;
    bool towerDegraded;

    // ---- helpers ----------------------------------------------------------
    static std::string readLine(const std::string& prompt);
    static int readNumber(const std::string& prompt);
    static int windowForPriority(int priority);
    static std::string priorityLabel(int priority);
    static std::string boxLine(const std::string& text, int width);

    void gainCredibility(int amount, const std::string& reason);
    void loseCredibility(int amount, const std::string& reason);
    int penaltyValue(int base) const;              // extra -5 if tower degraded
    void wrongCommand(const std::string& why);
    int routingCost() const;                       // 2 while the tower is degraded

    bool loadAllFiles();
    void askCroName();
    void gameLoop();
    void displayState() const;

    int handleAction(int choice);                  // returns actions consumed
    void advanceTick();
    void spawnScheduledFlights();
    void applyScenarioEvents();
    void dispatchFlight(Flight* flight);
    bool assignRoute(Flight* flight, const std::string& runwayName,
                     bool announce);
    void moveFlights();
    void landFlight(Flight* flight);
    void crashFlight(Flight* flight, const std::string& why);
    void removeFromAllStructures(const std::string& callsign);
    void escalateEmergencies();
    void escalateCyberAlert();
    void escalateMissingFlights();
    void triggerLose(const std::string& cause);
    void endGame();

    // Scenario event handlers
    void eventHijack(const std::string& target);
    void eventCyber(const std::string& target);
    void eventFuel(const std::string& target);
    void eventMissing(const std::string& target);
    void eventWar(const std::string& target);

    Flight* resolveTargetFlight(const std::string& callsign);

    // Menu actions kept in their own functions for readability
    int actionRegisterAircraft();
    int actionRegisterCrew();
    int actionSearchFlight();
    int actionAddNormalArrival();
    int actionAddEmergencyArrival();
    int actionProcessNextLanding();
    int actionClearFlight();
    int actionRerouteFlight();
    int actionInterceptAircraft();
    int actionEscalatePriority();
    int actionCounterCyber();
    int actionUndo();
    int actionBfsSweep();
    int actionDfsTraversal();
    int actionSearchMissing();
    int actionFastestRoute();
    int actionMinimumRadarCoverage();
    void actionCompareTreeHeights() const;

public:
    GameEngine();
    ~GameEngine();

    void newGame();      // loads the files, asks the CRO name and plays a game
};

#endif
