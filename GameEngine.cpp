// ============================================================================
// GameEngine.cpp
// Module 10 : Game Loop & UI
// ============================================================================
#include "GameEngine.h"
#include <iostream>
#include <sstream>
#include <cstdlib>
#include <ctime>

using namespace std;

// ---------------------------------------------------------------------------
// Threat actors (Table 5) and missing flights (Table 6). The game picks from
// these tables at random so that every session plays differently.
// ---------------------------------------------------------------------------
static const int HIJACKER_COUNT = 3;
static const char* HIJACKER_NAMES[HIJACKER_COUNT] =
    { "Dart Jet", "Overflow Jet", "Dangling Jet" };
static const char* HIJACKER_MOTIVES[HIJACKER_COUNT] =
    { "Political", "Criminal", "Unknown" };
static const int HIJACKER_WINDOWS[HIJACKER_COUNT] = { 2, 3, 2 };

static const int CYBER_COUNT = 3;
static const char* CYBER_NAMES[CYBER_COUNT] =
    { "Phantom Root", "Leak Air", "Crack Heap" };
static const char* CYBER_MOTIVES[CYBER_COUNT] =
    { "Radar Tempering", "Communication Jamming", "Control Tower Intrusion" };
static const int CYBER_WINDOWS[CYBER_COUNT] = { 2, 3, 1 };

static const int MISSING_COUNT = 4;
static const char* MISSING_NAMES[MISSING_COUNT] =
    { "MH370", "PK404", "FT739", "GA542" };
static const char* MISSING_SECTORS[MISSING_COUNT] =
    { "Restricted Zone", "Syntax Sector (West)", "Cache Fly (East)",
      "Air Segment (North)" };
static const int MISSING_WINDOWS[MISSING_COUNT] = { 6, 9, 13, 15 };
static const int MISSING_THRESHOLDS[MISSING_COUNT] = { 63, 54, 40, 38 };

// ===========================================================================
//                              MissingFlightList
// ===========================================================================
MissingFlightList::MissingFlightList()
{
    head = 0;
    count = 0;
}

MissingFlightList::~MissingFlightList()
{
    MissingFlight* walk = head;
    while (walk != 0)
    {
        MissingFlight* dead = walk;
        walk = walk->next;
        delete dead;
    }
    head = 0;
}

void MissingFlightList::add(const string& name, const string& sector, int window,
                      int threshold, int spawnTick)
{
    MissingFlight* node = new MissingFlight;
    node->name = name;
    node->lastKnownSector = sector;
    node->tickWindow = window;
    node->credibilityThreshold = threshold;
    node->spawnTick = spawnTick;
    node->located = false;
    node->next = head;          // newest missing flight first
    head = node;
    count++;
}

MissingFlight* MissingFlightList::findBySector(const string& sector) const
{
    MissingFlight* walk = head;
    while (walk != 0)
    {
        if (!walk->located && walk->lastKnownSector == sector)
        {
            return walk;
        }
        walk = walk->next;
    }
    return 0;
}

MissingFlight* MissingFlightList::getHead() const
{
    return head;
}

void MissingFlightList::display() const
{
    cout << "   MISSING FLIGHTS :" << endl;
    if (head == 0)
    {
        cout << "      <none>" << endl;
        return;
    }
    MissingFlight* walk = head;
    while (walk != 0)
    {
        cout << "      " << walk->name << " | last known " << walk->lastKnownSector
             << " | window " << walk->tickWindow << " tick(s) from tick "
             << walk->spawnTick << " | cred >= " << walk->credibilityThreshold
             << " | " << (walk->located ? "LOCATED" : "SEARCHING") << endl;
        walk = walk->next;
    }
}

int MissingFlightList::getPendingCount() const
{
    int pending = 0;
    MissingFlight* walk = head;
    while (walk != 0)
    {
        if (!walk->located)
        {
            pending++;
        }
        walk = walk->next;
    }
    return pending;
}

// ===========================================================================
//                              GameEngine
// ===========================================================================
GameEngine::GameEngine() : board("leaderboard.txt")
{
    sweep = 0;
    router = 0;
    radarTree = 0;
    pendingHead = 0;

    croName = "";
    tick = 0;
    actionsLeft = 2;
    LeaderBoard::defaultRules(rules);
    credibility = rules.startingCredibility;
    gameOver = false;
    playerWon = false;
    returnedToMenu = false;
    failureCause = "";

    flightsLanded = 0;
    emergenciesResolved = 0;
    crashCount = 0;
    hijackCount = 0;
    breachCount = 0;
    missingFoundCount = 0;
    warCounteredCount = 0;

    cyberActive = false;
    cyberSector = "";
    cyberGroup = "";
    cyberTick = 0;
    cyberWindow = 2;
    corridorDisabled = false;
    towerDegraded = false;
}

GameEngine::~GameEngine()
{
    delete sweep;
    delete router;
    delete radarTree;

    // Free the flights that never got the chance to arrive.
    Flight* walk = pendingHead;
    while (walk != 0)
    {
        Flight* dead = walk;
        walk = walk->next;
        delete[] dead->route;
        delete dead;
    }
    pendingHead = 0;
}

// ---------------------------------------------------------------------------
//                            console input helpers
// ---------------------------------------------------------------------------
string GameEngine::readLine(const string& prompt)
{
    cout << prompt;
    string line = "";
    getline(cin, line);
    return LeaderBoard::trim(line);
}

int GameEngine::readNumber(const string& prompt)
{
    string line = readLine(prompt);
    return LeaderBoard::toInt(line, -1);
}

// Escalation windows of Table 7.
int GameEngine::windowForPriority(int priority)
{
    if (priority == PR_WAR)
    {
        return 2;
    }
    if (priority == PR_HIJACK)
    {
        return 3;
    }
    if (priority == PR_CYBER)
    {
        return 3;
    }
    if (priority == PR_MISSING)
    {
        return 6;
    }
    if (priority == PR_FUEL)
    {
        return 5;
    }
    if (priority == PR_MEDICAL)
    {
        return 4;
    }
    if (priority == PR_WEATHER)
    {
        return 4;
    }
    if (priority == PR_MECHANICAL)
    {
        return 5;
    }
    return 8;                      // normal arrival
}

string GameEngine::priorityLabel(int priority)
{
    if (priority == PR_WAR)
    {
        return "WAR";
    }
    if (priority == PR_HIJACK)
    {
        return "HIJACK";
    }
    if (priority == PR_CYBER)
    {
        return "CYBER";
    }
    if (priority == PR_MISSING)
    {
        return "MISSING";
    }
    if (priority == PR_FUEL)
    {
        return "FUEL";
    }
    if (priority == PR_MEDICAL)
    {
        return "MEDICAL";
    }
    if (priority == PR_WEATHER)
    {
        return "WEATHER";
    }
    if (priority == PR_MECHANICAL)
    {
        return "MECHANICAL";
    }
    return "NORMAL";
}

// ---------------------------------------------------------------------------
//                             credibility
// ---------------------------------------------------------------------------

// Credibility starts at 100 and may rise up to 200 during the game.
void GameEngine::gainCredibility(int amount, const string& reason)
{
    credibility = credibility + amount;
    if (credibility > 200)
    {
        credibility = 200;
    }
    cout << "   " << reason << ". Credibility +" << amount << " -> "
         << credibility << "." << endl;
}

void GameEngine::loseCredibility(int amount, const string& reason)
{
    credibility = credibility - amount;
    if (credibility < 0)
    {
        credibility = 0;
    }
    cout << "   " << reason << ". Credibility -" << amount << " -> "
         << credibility << "." << endl;
    if (credibility == 0 && !gameOver)
    {
        triggerLose("Credibility reached zero");
    }
}

// While the Control Tower is degraded every penalty is 5 points harsher.
int GameEngine::penaltyValue(int base) const
{
    if (towerDegraded)
    {
        return base + 5;
    }
    return base;
}

void GameEngine::wrongCommand(const string& why)
{
    cout << "Error: " << why << endl;
    history.logCommand("Wrong command: " + why, "", tick);
    loseCredibility(penaltyValue(rules.wrongCommandPenalty), "Wrong command");
}

// Routing operations cost 2 actions once the tower has been degraded.
int GameEngine::routingCost() const
{
    if (towerDegraded)
    {
        return 2;
    }
    return 1;
}

// ---------------------------------------------------------------------------
//                                startup
// ---------------------------------------------------------------------------
bool GameEngine::loadAllFiles()
{
    cout << "Loading scenario..." << endl;
    board.loadRules("rules.txt", rules);
    credibility = rules.startingCredibility;

    board.loadAirspace("airspace.txt", graph);
    board.loadFlights("flights.txt", registry, manifest, flightIndex, 0,
                      pendingHead);
    board.loadCrew("crew.txt", registry);
    board.loadScenario("scenario.txt", scenario);

    sweep = new RadarSweep(&graph);
    router = new RouteFinder(&graph);
    radarTree = new RadarMST(&graph);

    if (graph.getSectorCount() == 0)
    {
        cout << "Error: The airspace network is empty, the game cannot"
             << " start." << endl;
        return false;
    }

    // Every flight already in the registry joins the queue or the heap.
    Flight* walk = registry.getHead();
    while (walk != 0)
    {
        walk->escalationWindow = windowForPriority(walk->priorityLevel);
        dispatchFlight(walk);
        walk = walk->next;
    }

    cout << registry.getFlightCount() << " flights active. " << rules.maxTicks
         << " ticks to survive." << endl;
    return true;
}

// Non-empty CRO name without spaces, underscore or dot may be used instead.
void GameEngine::askCroName()
{
    while (true)
    {
        string name = readLine("Enter CRO name: ");
        if (name.length() == 0)
        {
            cout << "Error: The CRO name cannot be empty." << endl;
            continue;
        }
        bool hasSpace = false;
        for (int i = 0; i < (int)name.length(); i++)
        {
            if (name[i] == ' ' || name[i] == '\t')
            {
                hasSpace = true;
            }
        }
        if (hasSpace)
        {
            cout << "Error: The CRO name cannot contain a space."
                 << " Use an underscore ( _ ) or a dot ( . ) instead." << endl;
            continue;
        }
        if (name.find('|') != string::npos)
        {
            cout << "Error: The CRO name cannot contain the | character."
                 << endl;
            continue;
        }
        croName = name;
        return;
    }
}

// Entry point of one complete game.
void GameEngine::newGame()
{
    if (!loadAllFiles())
    {
        return;
    }
    askCroName();
    gameLoop();
    endGame();
}

// ---------------------------------------------------------------------------
//                              dispatch helpers
// ---------------------------------------------------------------------------

// Normal arrivals go to the FIFO queue, emergencies to the min-heap.
void GameEngine::dispatchFlight(Flight* flight)
{
    if (flight == 0)
    {
        return;
    }
    if (flight->priorityLevel >= PR_NORMAL)
    {
        dispatch.enqueueNormal(flight);
    }
    else
    {
        dispatch.insertEmergency(flight);
    }
}

// Compute the corridor sequence to a runway with Dijkstra and attach it to the
// flight. Returns false when the runway cannot be reached.
bool GameEngine::assignRoute(Flight* flight, const string& runwayName,
                             bool announce)
{
    Route route = router->findFastestRoute(flight->currentSector, runwayName);
    if (!route.found || route.length < 2)
    {
        RouteFinder::releaseRoute(route);
        return false;
    }

    delete[] flight->route;
    flight->route = new int[route.length];
    for (int i = 0; i < route.length; i++)
    {
        flight->route[i] = route.sectors[i];
    }
    flight->routeLength = route.length;
    flight->routeIndex = 0;
    flight->edgeTicksLeft = graph.getWeight(flight->route[0], flight->route[1]);
    flight->assignedRunway = graph.getSectorName(
        route.sectors[route.length - 1]);
    flight->status = ST_CLEARED;

    if (announce)
    {
        router->printRoute(route);
    }
    RouteFinder::releaseRoute(route);
    return true;
}

// ---------------------------------------------------------------------------
//                                game loop
// ---------------------------------------------------------------------------
void GameEngine::gameLoop()
{
    tick = 1;
    while (!gameOver && tick <= rules.maxTicks)
    {
        actionsLeft = 2;

        cout << endl << "--- TICK " << tick << " / " << rules.maxTicks
             << " ---" << endl;
        spawnScheduledFlights();
        applyScenarioEvents();
        if (gameOver)
        {
            break;
        }
        displayState();

        while (actionsLeft > 0 && !gameOver && !returnedToMenu)
        {
            int choice = readNumber("Choice: ");
            if (choice == 23)
            {
                cout << "[End Turn - advancing to next tick]" << endl;
                break;
            }
            if (choice == 24)
            {
                cout << "   Exit to Main Menu counts as a LOSE result." << endl;
                returnedToMenu = true;
                triggerLose("CRO left the tower (exit to main menu)");
                break;
            }
            int spent = handleAction(choice);
            actionsLeft = actionsLeft - spent;
            if (actionsLeft <= 0)
            {
                cout << "   Both actions are used, the turn ends"
                     << " automatically." << endl;
            }
        }

        if (gameOver || returnedToMenu)
        {
            break;
        }
        advanceTick();
        tick++;
    }

    if (!gameOver)
    {
        playerWon = true;         // survived every tick with no failure
    }
}

// Pad a content string with spaces and close the box on the right so no
// line runs past the border, whatever width that border turns out to be.
std::string GameEngine::boxLine(const std::string& text, int width)
{
    std::string line = "|" + text;
    while ((int)line.length() < width + 1)
    {
        line += " ";
    }
    line += "|";
    return line;
}

// Current state of the airspace: radar, counts, fuel warnings, credibility.
// Every line is built as a string first so the box width can grow to fit the
// longest one (long sector/pilot names), instead of running past a fixed
// border.
void GameEngine::displayState() const
{
    int elapsed = (tick - 1) * 30;
    int minutes = elapsed / 60;
    int seconds = elapsed % 60;

    ostringstream headerStream;
    headerStream << "  TICK " << tick << " / " << rules.maxTicks
                 << "   |   Time: " << (minutes < 10 ? "0" : "") << minutes
                 << ":" << (seconds < 10 ? "0" : "") << seconds
                 << "   |   Actions: " << actionsLeft << "/2";
    std::string headerLine = headerStream.str();

    ostringstream croStream;
    croStream << "  CRO: " << croName << "   Credibility: " << credibility;
    std::string croLine = croStream.str();

    ostringstream countsStream;
    countsStream << "  Active Flights: " << registry.getFlightCount()
                 << "     Pending Emergencies: " << dispatch.getEmergencyCount()
                 << "     Missing: " << missingList.getPendingCount();
    std::string countsLine = countsStream.str();

    std::string cyberLine;
    if (cyberActive)
    {
        ostringstream s;
        s << "  CYBER ALERT active on " << cyberSector << " (" << cyberGroup
          << ")";
        cyberLine = s.str();
    }
    std::string corridorLine;
    if (corridorDisabled)
    {
        corridorLine = "  One corridor has been disabled by the cyber intrusion.";
    }
    std::string towerLine;
    if (towerDegraded)
    {
        towerLine = "  CONTROL TOWER DEGRADED: routing commands cost 2 actions.";
    }
    std::string radarHeader = "  RADAR";
    std::string noneLine = "  <no aircraft on radar>";

    const int MIN_WIDTH = 58;
    int width = MIN_WIDTH;
    if ((int)headerLine.length() > width)   width = (int)headerLine.length();
    if ((int)croLine.length() > width)      width = (int)croLine.length();
    if ((int)countsLine.length() > width)   width = (int)countsLine.length();
    if ((int)cyberLine.length() > width)    width = (int)cyberLine.length();
    if ((int)corridorLine.length() > width) width = (int)corridorLine.length();
    if ((int)towerLine.length() > width)    width = (int)towerLine.length();
    if ((int)radarHeader.length() > width)  width = (int)radarHeader.length();

    Flight* measure = registry.getHead();
    if (measure == 0 && (int)noneLine.length() > width)
    {
        width = (int)noneLine.length();
    }
    while (measure != 0)
    {
        ostringstream flightStream;
        flightStream << "  [" << measure->currentSector << "]  "
                     << measure->callsign << "  " << measure->aircraftType
                     << "  -> " << measure->assignedRunway << "  ("
                     << priorityLabel(measure->priorityLevel) << ", fuel "
                     << measure->fuelRemaining << ", "
                     << (measure->status == ST_CLEARED ? "cleared" : "holding")
                     << ")";
        std::string flightLine = flightStream.str();
        if ((int)flightLine.length() > width) width = (int)flightLine.length();

        ostringstream pilotStream;
        pilotStream << "      Pilot: " << registry.getPilotName(measure->callsign);
        if (measure->threatName != "")
        {
            pilotStream << "   Threat: " << measure->threatName;
        }
        std::string pilotLine = pilotStream.str();
        if ((int)pilotLine.length() > width) width = (int)pilotLine.length();

        if (measure->fuelRemaining <= 3)
        {
            ostringstream fuelStream;
            fuelStream << "      *** FUEL WARNING : " << measure->callsign
                       << " has " << measure->fuelRemaining
                       << " tick(s) of fuel ***";
            std::string fuelLine = fuelStream.str();
            if ((int)fuelLine.length() > width) width = (int)fuelLine.length();
        }
        measure = measure->next;
    }

    std::string border = "+" + std::string(width, '=') + "+";

    cout << border << endl;
    cout << boxLine(headerLine, width) << endl;
    cout << border << endl;
    cout << boxLine(croLine, width) << endl;
    cout << boxLine(countsLine, width) << endl;
    if (cyberActive)      cout << boxLine(cyberLine, width) << endl;
    if (corridorDisabled) cout << boxLine(corridorLine, width) << endl;
    if (towerDegraded)    cout << boxLine(towerLine, width) << endl;
    cout << border << endl;
    cout << boxLine(radarHeader, width) << endl;

    Flight* walk = registry.getHead();
    if (walk == 0)
    {
        cout << boxLine(noneLine, width) << endl;
    }
    while (walk != 0)
    {
        ostringstream flightStream;
        flightStream << "  [" << walk->currentSector << "]  " << walk->callsign
                     << "  " << walk->aircraftType << "  -> "
                     << walk->assignedRunway << "  ("
                     << priorityLabel(walk->priorityLevel) << ", fuel "
                     << walk->fuelRemaining << ", "
                     << (walk->status == ST_CLEARED ? "cleared" : "holding")
                     << ")";
        cout << boxLine(flightStream.str(), width) << endl;

        ostringstream pilotStream;
        pilotStream << "      Pilot: " << registry.getPilotName(walk->callsign);
        if (walk->threatName != "")
        {
            pilotStream << "   Threat: " << walk->threatName;
        }
        cout << boxLine(pilotStream.str(), width) << endl;

        if (walk->fuelRemaining <= 3)
        {
            ostringstream fuelStream;
            fuelStream << "      *** FUEL WARNING : " << walk->callsign
                       << " has " << walk->fuelRemaining
                       << " tick(s) of fuel ***";
            cout << boxLine(fuelStream.str(), width) << endl;
        }
        walk = walk->next;
    }
    cout << border << endl;
    // The game menu itself is loaded from gamemenu.txt (Module 11), and is
    // shown once per turn alongside the radar, not reprinted between the
    // two actions of that turn (see gameLoop()).
    board.displayTextFile("gamemenu.txt");
}

// ---------------------------------------------------------------------------
//                            menu dispatch
// ---------------------------------------------------------------------------
int GameEngine::handleAction(int choice)
{
    switch (choice)
    {
    case 1:  return actionRegisterAircraft();
    case 2:  return actionRegisterCrew();
    case 3:  return actionSearchFlight();
    case 4:  return actionAddNormalArrival();
    case 5:  return actionAddEmergencyArrival();
    case 6:  return actionProcessNextLanding();
    case 7:  return actionClearFlight();
    case 8:  return actionRerouteFlight();
    case 9:  return actionInterceptAircraft();
    case 10: return actionEscalatePriority();
    case 11: return actionCounterCyber();
    case 12: return actionUndo();
    case 13:
        // Free action: viewing pending arrivals does not consume a turn.
        dispatch.displayNormalQueue();
        dispatch.displayHeap();
        missingList.display();
        return 0;
    case 14:
        registry.displayAllCrew();
        return 0;
    case 15:
        registry.displayAllFlights();
        registry.displayHashStats();
        manifest.inorderTraversal();
        flightIndex.inorderTraversal();
        history.displayLastCommand();
        history.displayHistory(5);
        return 0;
    case 16:
        graph.displayAdjacencyList();
        graph.displayAdjacencyMatrix();
        return 0;
    case 17: return actionBfsSweep();
    case 18: return actionDfsTraversal();
    case 19: return actionSearchMissing();
    case 20: return actionFastestRoute();
    case 21: return actionMinimumRadarCoverage();
    case 22:
        actionCompareTreeHeights();
        return 0;
    default:
        wrongCommand("Invalid menu choice.");
        return 0;
    }
}

// [01] Register Aircraft
int GameEngine::actionRegisterAircraft()
{
    string callsign = readLine("Callsign: ");
    if (callsign.length() == 0)
    {
        wrongCommand("A callsign is required to register an aircraft.");
        return 1;
    }
    if (registry.findFlight(callsign) != 0)
    {
        wrongCommand("Callsign " + callsign + " is already registered.");
        return 1;
    }
    string type = readLine("Aircraft type: ");
    string airline = readLine("Airline: ");
    string origin = readLine("From: ");
    string destination = readLine("To: ");
    int passengers = readNumber("Passengers: ");
    int fuel = readNumber("Fuel (ticks): ");
    string sector = readLine("Current sector: ");
    string runway = readLine("Assigned runway: ");
    int priority = readNumber("Priority level (1-9): ");

    if (graph.findSector(sector) < 0)
    {
        wrongCommand("Sector " + sector + " is not on the airspace map.");
        return 1;
    }
    if (graph.findSector(runway) < 0)
    {
        wrongCommand("Runway " + runway + " is not on the airspace map.");
        return 1;
    }
    if (priority < 1 || priority > 9)
    {
        priority = PR_NORMAL;
        cout << "   Priority defaulted to 9 (Normal)." << endl;
    }
    if (passengers < 0)
    {
        passengers = 0;
    }
    if (fuel <= 0)
    {
        fuel = 10;
    }

    Flight* f = registry.createFlight(callsign, type, airline, origin,
                                      destination, passengers, fuel,
                                      graph.getSectorName(graph.findSector(sector)),
                                      graph.getSectorName(graph.findSector(runway)),
                                      priority, tick);
    f->escalationWindow = windowForPriority(priority);
    f->emergencyTick = tick;
    registry.addFlight(f);
    manifest.insert(f);
    flightIndex.insert(f);
    dispatchFlight(f);
    history.logCommand("Register aircraft", callsign, tick);
    cout << "   " << callsign << " registered, indexed and dispatched." << endl;
    return 1;
}

// [02] Register Crew Member
int GameEngine::actionRegisterCrew()
{
    string id = readLine("Employee ID: ");
    string name = readLine("Name: ");
    string role = readLine("Role: ");
    string callsign = readLine("Assigned callsign: ");
    if (id.length() == 0 || name.length() == 0)
    {
        wrongCommand("Employee ID and name are required.");
        return 1;
    }
    registry.addCrew(id, name, role, callsign);
    history.logCommand("Register crew member " + name, callsign, tick);
    cout << "   Crew member " << name << " added." << endl;
    return 1;
}

// [03] Search Flight by Call Sign (hash table lookup)
int GameEngine::actionSearchFlight()
{
    string callsign = readLine("Callsign: ");
    Flight* f = registry.findFlight(callsign);
    if (f == 0)
    {
        wrongCommand("No flight with callsign " + callsign + " on radar.");
        return 1;
    }
    cout << "   " << f->callsign << " | " << f->aircraftType << " | "
         << f->airline << " | " << f->origin << " -> " << f->destination << endl;
    cout << "   Pax " << f->passengerCount << " | Fuel " << f->fuelRemaining
         << " | Sector " << f->currentSector << " | Runway "
         << f->assignedRunway << " | " << priorityLabel(f->priorityLevel)
         << " | Pilot " << registry.getPilotName(f->callsign) << endl;
    history.logCommand("Search flight", callsign, tick);
    return 1;
}

// [04] Add Normal Arrival (manual testing)
int GameEngine::actionAddNormalArrival()
{
    string callsign = readLine("Callsign: ");
    Flight* f = registry.findFlight(callsign);
    if (f == 0)
    {
        wrongCommand("No flight with callsign " + callsign + " on radar.");
        return 1;
    }
    if (f->priorityLevel < PR_NORMAL)
    {
        wrongCommand(callsign + " carries an emergency, it cannot join the"
                     " normal queue.");
        return 1;
    }
    dispatch.enqueueNormal(f);
    history.logCommand("Add normal arrival", callsign, tick);
    cout << "   " << callsign << " queued as a normal arrival." << endl;
    return 1;
}

// [05] Add Emergency Arrival (manual testing)
int GameEngine::actionAddEmergencyArrival()
{
    string callsign = readLine("Callsign: ");
    Flight* f = registry.findFlight(callsign);
    if (f == 0)
    {
        wrongCommand("No flight with callsign " + callsign + " on radar.");
        return 1;
    }
    if (f->priorityLevel >= PR_NORMAL)
    {
        wrongCommand(callsign + " is a routine arrival, escalate it first.");
        return 1;
    }
    dispatch.insertEmergency(f);
    history.logCommand("Add emergency arrival", callsign, tick);
    cout << "   " << callsign << " inserted into the emergency heap ("
         << priorityLabel(f->priorityLevel) << ")." << endl;
    return 1;
}

// [06] Process Next Landing
int GameEngine::actionProcessNextLanding()
{
    Flight* f = dispatch.processNextLanding();
    if (f == 0)
    {
        cout << "Error: No arrival is waiting in the queue or the heap."
             << endl;
        return 0;
    }
    if (f->status == ST_LANDED || f->status == ST_CRASHED)
    {
        cout << "Error: " << f->callsign << " is no longer airborne."
             << endl;
        return 0;
    }
    cout << "   Next landing : " << f->callsign << " ("
         << priorityLabel(f->priorityLevel) << ") -> " << f->assignedRunway
         << endl;
    // Option 06 is not in the undoable list of the manual, so no snapshot.
    if (!assignRoute(f, f->assignedRunway, true))
    {
        wrongCommand(f->callsign + " cannot reach " + f->assignedRunway +
                     " from " + f->currentSector + ".");
        return 1;
    }
    int runwayIndex = graph.findSector(f->assignedRunway);
    if (f->priorityLevel < PR_NORMAL && !graph.isEmergencyRunway(runwayIndex))
    {
        loseCredibility(penaltyValue(rules.nonEmergencyRunwayPenalty),
                        "Emergency routed to a non-emergency runway");
    }
    cout << "CRO: \"" << f->callsign << ", cleared for landing "
         << f->assignedRunway << ".\"" << endl;
    cout << f->callsign << ": \"Wilco, cleared " << f->assignedRunway << ", "
         << f->callsign << ".\"" << endl;
    history.logCommand("Process next landing", f->callsign, tick);
    return 1;
}

// [07] Clear Flight for Runway
int GameEngine::actionClearFlight()
{
    string callsign = readLine("Callsign: ");
    Flight* f = registry.findFlight(callsign);
    if (f == 0)
    {
        wrongCommand("No flight with callsign " + callsign + " on radar.");
        return 1;
    }
    string runway = readLine("Runway: ");
    int runwayIndex = graph.findSector(runway);
    if (runwayIndex < 0 || !graph.isRunway(runwayIndex))
    {
        wrongCommand("Runway " + runway + " does not exist.");
        return routingCost();
    }

    history.pushSnapshot(f, "Clear flight for runway");
    if (!assignRoute(f, graph.getSectorName(runwayIndex), false))
    {
        wrongCommand(callsign + " cannot reach " +
                     graph.getSectorName(runwayIndex) + " from " +
                     f->currentSector + ".");
        return routingCost();
    }

    cout << "CRO: \"" << callsign << ", cleared for landing "
         << graph.getSectorName(runwayIndex) << ", vector via "
         << f->currentSector << ".\"" << endl;
    cout << callsign << ": \"Wilco, cleared "
         << graph.getSectorName(runwayIndex) << ", " << callsign << ".\""
         << endl;

    if (f->priorityLevel < PR_NORMAL && !graph.isEmergencyRunway(runwayIndex))
    {
        loseCredibility(penaltyValue(rules.nonEmergencyRunwayPenalty),
                        "Emergency cleared for a non-emergency runway");
    }

    // A hostile aircraft that is cleared out of the airspace ends the war event.
    if (f->priorityLevel == PR_WAR)
    {
        f->priorityLevel = PR_NORMAL;
        f->status = ST_RESOLVED;
        f->threatName = "";
        warCounteredCount++;
        emergenciesResolved++;
        removeFromAllStructures(callsign);
        gainCredibility(rules.warCounterGain, "War aircraft cleared");
    }
    history.logCommand("Clear flight for runway", callsign, tick);
    return routingCost();
}

// [08] Reroute Flight
int GameEngine::actionRerouteFlight()
{
    string callsign = readLine("Callsign: ");
    Flight* f = registry.findFlight(callsign);
    if (f == 0)
    {
        wrongCommand("No flight with callsign " + callsign + " on radar.");
        return 1;
    }
    string runway = readLine("Alternate runway: ");
    int runwayIndex = graph.findSector(runway);
    if (runwayIndex < 0 || !graph.isRunway(runwayIndex))
    {
        wrongCommand("Runway " + runway + " does not exist.");
        return routingCost();
    }
    if (graph.getSectorName(runwayIndex) == f->assignedRunway)
    {
        wrongCommand(callsign + " is already routed to " + f->assignedRunway +
                     ".");
        return routingCost();
    }

    history.pushSnapshot(f, "Reroute flight");
    if (!assignRoute(f, graph.getSectorName(runwayIndex), true))
    {
        wrongCommand(callsign + " cannot reach " +
                     graph.getSectorName(runwayIndex) + " from " +
                     f->currentSector + ".");
        return routingCost();
    }
    cout << "CRO: \"" << callsign << ", vector to "
         << graph.getSectorName(runwayIndex) << ".\"" << endl;
    cout << callsign << ": \"Wilco, " << callsign << ".\"" << endl;

    if (f->priorityLevel < PR_NORMAL && !graph.isEmergencyRunway(runwayIndex))
    {
        loseCredibility(penaltyValue(rules.nonEmergencyRunwayPenalty),
                        "Emergency rerouted to a non-emergency runway");
    }
    // A weather diversion is answered by a reroute.
    if (f->priorityLevel == PR_WEATHER)
    {
        f->priorityLevel = PR_NORMAL;
        f->escalationWindow = windowForPriority(PR_NORMAL);
        f->emergencyTick = tick;
        emergenciesResolved++;
        cout << "   Weather diversion resolved for " << callsign << "." << endl;
    }
    history.logCommand("Reroute flight", callsign, tick);
    return routingCost();
}

// [09] Intercept Aircraft (hijack and war event)
int GameEngine::actionInterceptAircraft()
{
    string target = readLine("Callsign or sector: ");
    Flight* f = registry.findFlight(target);

    // A hijacked aircraft is intercepted by callsign.
    if (f != 0 && f->priorityLevel == PR_HIJACK)
    {
        history.pushSnapshot(f, "Intercept hijack");
        cout << "CRO: \"Roger " << f->callsign << ", vector to Holding Pattern"
             << " Delta, intercept team standby.\"" << endl;
        cout << f->callsign << ": \"Wilco.\"" << endl;
        cout << "   Intercept team dispatched. HIJACK countered." << endl;
        f->priorityLevel = PR_NORMAL;
        f->escalationWindow = windowForPriority(PR_NORMAL);
        f->emergencyTick = tick;
        f->threatName = "";
        emergenciesResolved++;
        gainCredibility(rules.hijackCounterGain, "Hijack countered");
        history.logCommand("Intercept hijack", f->callsign, tick);
        return 1;
    }

    // Otherwise it is a war interception. Every hostile aircraft in the named
    // sector (or the sector of the named hostile) is intercepted in one action.
    int sectorIndex = -1;
    if (f != 0 && f->priorityLevel == PR_WAR)
    {
        sectorIndex = graph.findSector(f->currentSector);
    }
    else
    {
        sectorIndex = graph.findSector(target);
    }
    if (sectorIndex < 0)
    {
        wrongCommand("No hostile aircraft and no sector matches " + target +
                     ".");
        return 1;
    }

    string sectorName = graph.getSectorName(sectorIndex);
    int intercepted = 0;
    Flight* walk = registry.getHead();
    while (walk != 0)
    {
        Flight* nextFlight = walk->next;
        if (walk->priorityLevel == PR_WAR &&
            graph.findSector(walk->currentSector) == sectorIndex)
        {
            history.pushSnapshot(walk, "Intercept hostile aircraft");
            cout << walk->callsign << ": \"Tally, breaking off.\"" << endl;
            string callsign = walk->callsign;
            walk->priorityLevel = PR_NORMAL;
            walk->status = ST_RESOLVED;
            walk->threatName = "";
            history.logCommand("Intercept hostile aircraft", callsign, tick);
            removeFromAllStructures(callsign);
            intercepted++;
        }
        walk = nextFlight;
    }

    if (intercepted == 0)
    {
        wrongCommand("No hostile aircraft is present in " + sectorName + ".");
        return 1;
    }
    if (intercepted > 1)
    {
        cout << "   Both hostiles intercepted in one action. FURBALL countered."
             << endl;
    }
    else
    {
        cout << "   Hostile aircraft intercepted in " << sectorName << "."
             << endl;
    }
    warCounteredCount++;
    emergenciesResolved++;
    gainCredibility(rules.warCounterGain, "War aircraft intercepted");
    return 1;
}

// [10] Escalate Priority
int GameEngine::actionEscalatePriority()
{
    string callsign = readLine("Callsign: ");
    Flight* f = registry.findFlight(callsign);
    if (f == 0)
    {
        wrongCommand("No flight with callsign " + callsign + " on radar.");
        return 1;
    }
    if (f->priorityLevel < PR_NORMAL)
    {
        // Escalating a flight that already carries an emergency makes the
        // situation worse, which the manual counts as a wrong command.
        wrongCommand(callsign + " already carries a " +
                     priorityLabel(f->priorityLevel) +
                     " emergency, escalating it again is not allowed.");
        return 1;
    }
    int level = readNumber("New priority level (1-8): ");
    if (level < 1 || level > 8)
    {
        wrongCommand("The priority level must be between 1 and 8.");
        return 1;
    }

    history.pushSnapshot(f, "Escalate priority");
    f->priorityLevel = level;
    f->escalationWindow = windowForPriority(level);
    f->emergencyTick = tick;
    dispatch.removeFlight(callsign);
    dispatch.insertEmergency(f);
    cout << "   " << callsign << " escalated to " << priorityLabel(level)
         << " (level " << level << "), window " << f->escalationWindow
         << " tick(s)." << endl;
    history.logCommand("Escalate priority", callsign, tick);
    return 1;
}

// [11] Counter Cyber Attack
int GameEngine::actionCounterCyber()
{
    string sector = readLine("Sector: ");
    if (!cyberActive)
    {
        wrongCommand("There is no active cyber alert to counter.");
        return 1;
    }
    int given = graph.findSector(sector);
    int affected = graph.findSector(cyberSector);
    if (given < 0 || given != affected)
    {
        wrongCommand("The cyber intrusion is not in " + sector + ".");
        return 1;
    }
    cout << "CRO: \"Counter-cyber protocol engaged on " << cyberSector << ".\""
         << endl;
    cout << "   Alert resolved." << endl;
    cyberActive = false;
    cyberSector = "";
    cyberGroup = "";
    emergenciesResolved++;
    gainCredibility(rules.cyberCounterGain, "Cyber alert countered");
    history.logCommand("Counter cyber attack", "", tick);
    return 1;
}

// [12] Undo Last Command
int GameEngine::actionUndo()
{
    if (!history.undo())
    {
        return 0;
    }
    history.logCommand("Undo last command", "", tick);
    return 1;
}

// [17] BFS Radar Sweep
int GameEngine::actionBfsSweep()
{
    string sector = readLine("Source sector: ");
    if (graph.findSector(sector) < 0)
    {
        wrongCommand("Sector " + sector + " is not on the airspace map.");
        return 1;
    }
    sweep->bfsFrom(sector);
    sweep->displayWithinHops("Control Tower", 2);
    history.logCommand("BFS radar sweep", "", tick);
    return 1;
}

// [18] DFS Sector Traversal
int GameEngine::actionDfsTraversal()
{
    string sector = readLine("Source sector: ");
    if (graph.findSector(sector) < 0)
    {
        wrongCommand("Sector " + sector + " is not on the airspace map.");
        return 1;
    }
    sweep->dfsFrom(sector);
    cout << "   Restricted Zone reachable from " << sector << " : "
         << (sweep->isReachable(sector, "Restricted Zone") ? "YES" : "NO")
         << endl;
    history.logCommand("DFS sector traversal", "", tick);
    return 1;
}

// [19] Search for Missing Flight
int GameEngine::actionSearchMissing()
{
    if (missingList.getPendingCount() == 0)
    {
        cout << "Error: No flight is missing from radar." << endl;
        return 0;
    }
    missingList.display();
    string sector = readLine("Last known sector: ");
    MissingFlight* missing = missingList.findBySector(sector);
    if (missing == 0)
    {
        int index = graph.findSector(sector);
        if (index >= 0)
        {
            missing = missingList.findBySector(graph.getSectorName(index));
        }
    }
    if (missing == 0)
    {
        wrongCommand("No missing flight was last seen in " + sector + ".");
        return 1;
    }
    if (credibility < missing->credibilityThreshold)
    {
        cout << "   Credibility " << credibility << " is below the threshold "
             << missing->credibilityThreshold << " required to search for "
             << missing->name << "." << endl;
        wrongCommand("Credibility is too low for a missing-flight sweep.");
        return 1;
    }

    bool found = sweep->searchMissingFlight(missing->lastKnownSector);
    if (found)
    {
        missing->located = true;
        missingFoundCount++;
        emergenciesResolved++;
        cout << "   Flight " << missing->name << " located." << endl;
        gainCredibility(rules.missingFoundGain, "Missing flight located");
    }
    else
    {
        cout << "Error: The sweep found no path, " << missing->name
             << " is still missing." << endl;
    }
    history.logCommand("Search for missing flight " + missing->name, "", tick);
    return 1;
}

// [20] Find Fastest Route to Runway
int GameEngine::actionFastestRoute()
{
    string source = readLine("Source sector: ");
    string destination = readLine("Destination runway: ");
    if (graph.findSector(source) < 0)
    {
        wrongCommand("Sector " + source + " is not on the airspace map.");
        return routingCost();
    }
    if (graph.findSector(destination) < 0)
    {
        wrongCommand("Destination " + destination +
                     " is not on the airspace map.");
        return routingCost();
    }
    Route route = router->findFastestRoute(source, destination);
    router->printRoute(route);
    RouteFinder::releaseRoute(route);
    history.logCommand("Find fastest route", "", tick);
    return routingCost();
}

// [21] Generate Minimum Radar Coverage
int GameEngine::actionMinimumRadarCoverage()
{
    radarTree->computeMST();
    radarTree->displayMST();
    radarTree->verifyConnectivity();
    history.logCommand("Generate minimum radar coverage", "", tick);
    return 1;
}

// [22] Compare BST and AVL Heights (free action)
void GameEngine::actionCompareTreeHeights() const
{
    cout << "+----------------------------------------------------------+" << endl;
    cout << "|  BST vs AVL CALLSIGN INDEX                               |" << endl;
    cout << "+----------------------------------------------------------+" << endl;
    cout << "   BST height : " << manifest.height() << endl;
    cout << "   AVL height : " << flightIndex.height() << endl;
    cout << "+----------------------------------------------------------+" << endl;
}

// ---------------------------------------------------------------------------
//                          automatic simulation
// ---------------------------------------------------------------------------

// One simulation step: fuel burn, flight movement, escalation of every alert.
void GameEngine::advanceTick()
{
    cout << "Simulation advance:" << endl;
    registry.updateAllFlights();
    moveFlights();
    escalateEmergencies();
    escalateCyberAlert();
    escalateMissingFlights();
    if (!gameOver && registry.getFlightCount() == 0 &&
        missingList.getPendingCount() == 0 && !cyberActive)
    {
        cout << "   No further incidents. All flights resolved." << endl;
    }
}

// Flights scheduled in flights.txt appear at their arrival tick.
void GameEngine::spawnScheduledFlights()
{
    Flight* walk = pendingHead;
    Flight* previous = 0;
    while (walk != 0)
    {
        Flight* nextFlight = walk->next;
        if (walk->arrivalTick <= tick)
        {
            if (previous == 0)
            {
                pendingHead = nextFlight;
            }
            else
            {
                previous->next = nextFlight;
            }
            walk->escalationWindow = windowForPriority(walk->priorityLevel);
            walk->emergencyTick = tick;
            registry.addFlight(walk);
            manifest.insert(walk);
            flightIndex.insert(walk);
            dispatchFlight(walk);
            cout << "   New arrival on radar : " << walk->callsign << " ("
                 << walk->aircraftType << ", " << walk->airline << ") in "
                 << walk->currentSector << "." << endl;
        }
        else
        {
            previous = walk;
        }
        walk = nextFlight;
    }
}

// Find the flight a scenario event refers to. If that callsign is not on radar
// any more, a random active flight is picked instead, which keeps the mapping
// between events and flights unpredictable.
Flight* GameEngine::resolveTargetFlight(const string& callsign)
{
    Flight* f = registry.findFlight(callsign);
    if (f != 0)
    {
        return f;
    }
    int candidates = 0;
    Flight* walk = registry.getHead();
    while (walk != 0)
    {
        if (walk->priorityLevel >= PR_NORMAL && walk->status != ST_CRASHED)
        {
            candidates++;
        }
        walk = walk->next;
    }
    if (candidates == 0)
    {
        return 0;
    }
    int pick = rand() % candidates;
    walk = registry.getHead();
    while (walk != 0)
    {
        if (walk->priorityLevel >= PR_NORMAL && walk->status != ST_CRASHED)
        {
            if (pick == 0)
            {
                return walk;
            }
            pick--;
        }
        walk = walk->next;
    }
    return 0;
}

// Apply every scenario event scheduled for the current tick.
void GameEngine::applyScenarioEvents()
{
    ScenarioEvent* event = scenario.getHead();
    while (event != 0 && !gameOver)
    {
        if (!event->applied && event->tick == tick)
        {
            event->applied = true;
            if (event->eventType == "Hijack")
            {
                eventHijack(event->target);
            }
            else if (event->eventType == "Cyber")
            {
                eventCyber(event->target);
            }
            else if (event->eventType == "Fuel")
            {
                eventFuel(event->target);
            }
            else if (event->eventType == "Missing")
            {
                eventMissing(event->target);
            }
            else if (event->eventType == "War")
            {
                eventWar(event->target);
            }
            else
            {
                cout << "Error: Unknown scenario event type : "
                     << event->eventType << endl;
            }
        }
        event = event->next;
    }
}

// MAYDAY: suspected hijack, squawking 7500.
void GameEngine::eventHijack(const string& target)
{
    Flight* f = resolveTargetFlight(target);
    if (f == 0)
    {
        cout << "Error: Hijack event has no flight to attach to." << endl;
        return;
    }
    int group = rand() % HIJACKER_COUNT;
    f->priorityLevel = PR_HIJACK;
    f->escalationWindow = HIJACKER_WINDOWS[group];
    f->emergencyTick = tick;
    f->threatName = HIJACKER_NAMES[group];
    dispatch.removeFlight(f->callsign);
    dispatch.insertEmergency(f);

    cout << "+==========================================================+" << endl;
    cout << "|  *** MAYDAY MAYDAY MAYDAY ***" << endl;
    cout << "|  " << f->callsign << ": \"Mayday, Mayday, Mayday, this is "
         << f->callsign << "," << endl;
    cout << "|           suspected hijack, squawking 7500." << endl;
    cout << "|           Request immediate assistance.\"" << endl;
    cout << "|  THREAT:    " << HIJACKER_NAMES[group] << " ("
         << HIJACKER_MOTIVES[group] << " motive)" << endl;
    cout << "|  PRIORITY:  HIJACK (Level 2)" << endl;
    cout << "|  WINDOW:    " << HIJACKER_WINDOWS[group] << " ticks" << endl;
    cout << "+==========================================================+" << endl;
    cout << "CRO: \"Roger " << f->callsign << ", standby, intercept team"
         << " alerted.\"" << endl;
    history.logCommand("Hijack alert raised", f->callsign, tick);
}

// Cyber intrusion on a sector or corridor.
void GameEngine::eventCyber(const string& target)
{
    int index = graph.findSector(target);
    if (index < 0)
    {
        // Unknown sector, pick a random one so the alert still happens.
        index = rand() % graph.getSectorCount();
    }
    int group = rand() % CYBER_COUNT;
    cyberActive = true;
    cyberSector = graph.getSectorName(index);
    cyberGroup = CYBER_NAMES[group];
    cyberWindow = CYBER_WINDOWS[group];
    cyberTick = tick;

    cout << "+==========================================================+" << endl;
    cout << "|  *** CYBER ALERT ***" << endl;
    cout << "|  Radar Relay (" << cyberSector << ") reports" << endl;
    cout << "|  intrusion by " << cyberGroup << " (" << CYBER_MOTIVES[group]
         << ")." << endl;
    cout << "|  PRIORITY:  CYBER (Level 3)" << endl;
    cout << "|  WINDOW:    " << cyberWindow << " ticks" << endl;
    cout << "|  If not countered: 1 corridor disabled, then the tower is"
         << " degraded." << endl;
    cout << "+==========================================================+" << endl;
    history.logCommand("Cyber alert raised on " + cyberSector, "", tick);
}

// PAN-PAN: bingo fuel.
void GameEngine::eventFuel(const string& target)
{
    Flight* f = resolveTargetFlight(target);
    if (f == 0)
    {
        cout << "Error: Fuel event has no flight to attach to." << endl;
        return;
    }
    f->priorityLevel = PR_FUEL;
    f->escalationWindow = windowForPriority(PR_FUEL);
    f->emergencyTick = tick;
    dispatch.removeFlight(f->callsign);
    dispatch.insertEmergency(f);

    cout << "+==========================================================+" << endl;
    cout << "|  *** PAN-PAN PAN-PAN PAN-PAN ***" << endl;
    cout << "|  " << f->callsign << ": \"Pan-Pan, Pan-Pan, Pan-Pan, this is "
         << f->callsign << "," << endl;
    cout << "|           bingo fuel, requesting immediate landing.\"" << endl;
    cout << "|  PRIORITY:  FUEL (Level 5)" << endl;
    cout << "|  WINDOW:    " << f->escalationWindow << " ticks" << endl;
    cout << "+==========================================================+" << endl;
    history.logCommand("Fuel emergency declared", f->callsign, tick);
}

// A flight is lost from radar and joins the separate missing-flights list.
void GameEngine::eventMissing(const string& target)
{
    string name = target;
    string sector = "";
    int window = 9;
    int threshold = 54;

    int known = -1;
    for (int i = 0; i < MISSING_COUNT; i++)
    {
        if (name == MISSING_NAMES[i])
        {
            known = i;
        }
    }
    if (known < 0)
    {
        // Unknown flight name, take a random profile from Table 6.
        known = rand() % MISSING_COUNT;
        if (name.length() == 0)
        {
            name = MISSING_NAMES[known];
        }
    }
    sector = MISSING_SECTORS[known];
    window = MISSING_WINDOWS[known];
    threshold = MISSING_THRESHOLDS[known];

    // The missing flight leaves the registry, the hash table and both trees.
    if (registry.findFlight(name) != 0)
    {
        removeFromAllStructures(name);
    }
    missingList.add(name, sector, window, threshold, tick);

    cout << "+==========================================================+" << endl;
    cout << "|  *** MISSING FLIGHT ***" << endl;
    cout << "|  " << name << " lost radar contact over " << sector << "."
         << endl;
    cout << "|  Last known position recorded. Squawk 7600." << endl;
    cout << "|  BFS search window: " << window << " ticks." << endl;
    cout << "|  Credibility threshold: " << threshold << "  (current: "
         << credibility << ")" << endl;
    cout << "+==========================================================+" << endl;
    history.logCommand("Missing flight declared " + name, "", tick);
}

// CHECK SIX: a hostile military aircraft enters the airspace.
void GameEngine::eventWar(const string& target)
{
    // The hostile may still be waiting in the scheduled arrivals.
    Flight* walk = pendingHead;
    Flight* previous = 0;
    while (walk != 0)
    {
        if (walk->callsign == target)
        {
            if (previous == 0)
            {
                pendingHead = walk->next;
            }
            else
            {
                previous->next = walk->next;
            }
            walk->next = 0;
            registry.addFlight(walk);
            manifest.insert(walk);
            flightIndex.insert(walk);
            break;
        }
        previous = walk;
        walk = walk->next;
    }

    Flight* hostile = registry.findFlight(target);
    if (hostile == 0)
    {
        cout << "Error: War event has no hostile aircraft to attach to."
             << endl;
        return;
    }
    hostile->priorityLevel = PR_WAR;
    hostile->escalationWindow = windowForPriority(PR_WAR);
    hostile->emergencyTick = tick;
    hostile->threatName = "NullAir hostile";
    dispatch.removeFlight(hostile->callsign);
    dispatch.insertEmergency(hostile);

    // Count the hostiles sharing this sector: two or more make it a furball.
    int sameSector = 0;
    Flight* scan = registry.getHead();
    while (scan != 0)
    {
        if (scan->priorityLevel == PR_WAR &&
            scan->currentSector == hostile->currentSector)
        {
            sameSector++;
        }
        scan = scan->next;
    }

    cout << "+==========================================================+" << endl;
    if (sameSector > 1)
    {
        cout << "|  *** CHECK SIX - WAR EVENT - FURBALL ***" << endl;
    }
    else
    {
        cout << "|  *** CHECK SIX - WAR EVENT ***" << endl;
    }
    cout << "|  \"Check six, bandit on your tail.\"" << endl;
    cout << "|  THREAT:    NullAir hostile - " << hostile->callsign << endl;
    cout << "|  LOCATION:  " << hostile->currentSector << endl;
    cout << "|  PRIORITY:  WAR (Level 1)" << endl;
    cout << "|  WINDOW:    " << hostile->escalationWindow << " ticks" << endl;
    cout << "|  Failure:   Mission fail if not handled." << endl;
    cout << "+==========================================================+" << endl;
    cout << "CRO: \"" << hostile->callsign << ", vector to Holding Pattern"
         << " Delta, interceptors engaged.\"" << endl;
    if (sameSector > 1)
    {
        cout << "CRO: \"Furball, furball - multiple bandits in "
             << hostile->currentSector << " sector.\"" << endl;
    }
    history.logCommand("War event raised", hostile->callsign, tick);
}

// Move every cleared flight one step along its route and land the arrivals.
void GameEngine::moveFlights()
{
    // Collect the callsigns that land this tick, the records are removed after
    // the traversal so the list stays valid while it is walked.
    int capacity = registry.getFlightCount() + 1;
    string* landed = new string[capacity];
    int landedCount = 0;

    Flight* walk = registry.getHead();
    while (walk != 0)
    {
        if (walk->status == ST_CLEARED && walk->route != 0 &&
            walk->routeLength > 1)
        {
            string from = walk->currentSector;
            int spent = graph.getWeight(walk->route[walk->routeIndex],
                                        walk->route[walk->routeIndex + 1]);
            walk->edgeTicksLeft--;
            if (walk->edgeTicksLeft <= 0)
            {
                walk->routeIndex++;
                walk->currentSector =
                    graph.getSectorName(walk->route[walk->routeIndex]);
                cout << "  " << walk->callsign << " traversed " << from
                     << " -> " << walk->currentSector << " (" << spent
                     << " tick(s))";
                if (walk->routeIndex == walk->routeLength - 1)
                {
                    cout << ". LANDED." << endl;
                    if (landedCount < capacity)
                    {
                        landed[landedCount] = walk->callsign;
                        landedCount++;
                    }
                }
                else
                {
                    cout << "." << endl;
                    walk->edgeTicksLeft =
                        graph.getWeight(walk->route[walk->routeIndex],
                                        walk->route[walk->routeIndex + 1]);
                    if (walk->edgeTicksLeft <= 0)
                    {
                        // The corridor was removed by a cyber attack.
                        cout << "Error: " << walk->callsign
                             << " lost its corridor, it is holding in "
                             << walk->currentSector << "." << endl;
                        walk->status = ST_ACTIVE;
                        delete[] walk->route;
                        walk->route = 0;
                        walk->routeLength = 0;
                        walk->routeIndex = 0;
                    }
                }
            }
            else
            {
                cout << "  " << walk->callsign << " en route in " << from
                     << ", " << walk->edgeTicksLeft
                     << " tick(s) to the next sector." << endl;
            }
        }
        walk = walk->next;
    }

    for (int i = 0; i < landedCount; i++)
    {
        Flight* f = registry.findFlight(landed[i]);
        if (f != 0)
        {
            landFlight(f);
        }
    }
    delete[] landed;

    // Flights out of fuel crash.
    bool again = true;
    while (again && !gameOver)
    {
        again = false;
        Flight* scan = registry.getHead();
        while (scan != 0)
        {
            if (scan->fuelRemaining <= 0 && scan->status != ST_CRASHED &&
                scan->priorityLevel != PR_WAR)
            {
                crashFlight(scan, "ran out of fuel");
                again = true;
                break;
            }
            scan = scan->next;
        }
    }
}

// A safe landing: remove the flight everywhere and gain credibility.
void GameEngine::landFlight(Flight* flight)
{
    string callsign = flight->callsign;
    bool wasEmergency = (flight->priorityLevel < PR_NORMAL);
    flight->status = ST_LANDED;
    removeFromAllStructures(callsign);
    flightsLanded++;
    if (wasEmergency)
    {
        emergenciesResolved++;
    }
    history.logCommand("Flight landed safely", callsign, tick);
    cout << callsign << " landed safely.";
    cout << endl;
    gainCredibility(rules.safeLandingGain, "Safe landing of " + callsign);
}

// A crash: heavy credibility penalty and an immediate lose condition.
void GameEngine::crashFlight(Flight* flight, const string& why)
{
    string callsign = flight->callsign;
    flight->status = ST_CRASHED;
    crashCount++;
    cout << "*** " << callsign << " CRASHED (" << why << "). Squawk 7700. ***"
         << endl;
    history.logCommand("Flight crashed", callsign, tick);
    removeFromAllStructures(callsign);
    loseCredibility(penaltyValue(rules.crashPenalty), "Crash of " + callsign);
    triggerLose("Crash of " + callsign + " (" + why + ")");
}

// Drop one callsign from the registry, the hash table, the BST, the AVL, the
// queue and the heap.
void GameEngine::removeFromAllStructures(const string& callsign)
{
    manifest.remove(callsign);
    flightIndex.remove(callsign);
    dispatch.removeFlight(callsign);
    history.invalidateSnapshots(callsign);
    registry.removeFlight(callsign);     // frees the record itself
}

// Automatic escalation of every flight-bound emergency (Table 7).
void GameEngine::escalateEmergencies()
{
    bool again = true;
    while (again && !gameOver)
    {
        again = false;
        Flight* walk = registry.getHead();
        while (walk != 0 && !gameOver)
        {
            int age = tick - walk->emergencyTick;
            if (walk->status == ST_CRASHED || walk->escalationWindow <= 0 ||
                age < walk->escalationWindow)
            {
                walk = walk->next;
                continue;
            }

            int priority = walk->priorityLevel;
            if (priority == PR_WAR)
            {
                cout << "*** " << walk->callsign << " was not cleared or"
                     << " intercepted in time. MISSION FAIL. ***" << endl;
                triggerLose("War aircraft " + walk->callsign +
                            " was not handled");
                return;
            }
            if (priority == PR_HIJACK)
            {
                cout << "*** " << walk->callsign
                     << " was not intercepted in time, the aircraft is gone."
                     << " MISSION FAIL. ***" << endl;
                hijackCount++;
                loseCredibility(penaltyValue(rules.failedHijackPenalty),
                                "Failed hijack counter");
                triggerLose("Hijack of " + walk->callsign + " succeeded");
                return;
            }
            if (priority == PR_FUEL || priority == PR_MECHANICAL ||
                priority == PR_WEATHER)
            {
                string why = "fuel emergency not landed in time";
                if (priority == PR_MECHANICAL)
                {
                    why = "mechanical failure not landed in time";
                }
                if (priority == PR_WEATHER)
                {
                    why = "weather diversion not flown in time";
                }
                crashFlight(walk, why);
                again = true;
                break;
            }
            if (priority == PR_MEDICAL)
            {
                cout << "*** " << walk->callsign
                     << " : passenger casualty on board, the medical"
                     << " emergency was not landed in time. ***" << endl;
                walk->priorityLevel = PR_NORMAL;
                walk->escalationWindow = windowForPriority(PR_NORMAL);
                walk->emergencyTick = tick;
                loseCredibility(penaltyValue(rules.nonEmergencyRunwayPenalty),
                                "Passenger casualty on " + walk->callsign);
                walk = walk->next;
                continue;
            }
            if (priority == PR_NORMAL)
            {
                // A routine arrival left holding too long develops a problem.
                cout << "   " << walk->callsign << " has been holding for "
                     << age << " tick(s) and now reports low fuel." << endl;
                walk->priorityLevel = PR_FUEL;
                walk->escalationWindow = windowForPriority(PR_FUEL);
                walk->emergencyTick = tick;
                dispatch.removeFlight(walk->callsign);
                dispatch.insertEmergency(walk);
                walk = walk->next;
                continue;
            }
            walk = walk->next;
        }
    }
}

// Cyber escalation: corridor disabled, then the Control Tower degrades. An
// un-countered intrusion of the Control Tower itself is a cyber breach.
void GameEngine::escalateCyberAlert()
{
    if (!cyberActive || gameOver)
    {
        return;
    }
    int age = tick - cyberTick;

    int affected = graph.findSector(cyberSector);
    if (affected >= 0 && graph.getSectorName(affected) == "Control Tower" &&
        age >= cyberWindow)
    {
        cout << "*** " << cyberGroup << " took over the Control Tower."
             << " CYBER BREACH. ***" << endl;
        breachCount++;
        loseCredibility(penaltyValue(rules.failedCyberPenalty),
                        "Failed cyber counter");
        triggerLose("Cyber breach of the Control Tower by " + cyberGroup);
        return;
    }

    if (age >= 2 && !corridorDisabled)
    {
        // One corridor of the affected sector is removed from the graph.
        if (affected >= 0)
        {
            AdjNode* neighbours = graph.getNeighbours(affected);
            int options = 0;
            AdjNode* walk = neighbours;
            while (walk != 0)
            {
                options++;
                walk = walk->next;
            }
            if (options > 0)
            {
                int pick = rand() % options;
                walk = neighbours;
                while (pick > 0 && walk != 0)
                {
                    walk = walk->next;
                    pick--;
                }
                if (walk != 0)
                {
                    string lost = graph.getSectorName(walk->to);
                    graph.removeCorridor(affected, walk->to);
                    corridorDisabled = true;
                    cout << "*** Cyber intrusion not countered: corridor "
                         << cyberSector << " <-> " << lost
                         << " is disabled. ***" << endl;
                    breachCount++;
                    loseCredibility(penaltyValue(rules.failedCyberPenalty),
                                    "Failed cyber counter");
                }
            }
        }
    }
    if (age >= 3 && !towerDegraded && !gameOver)
    {
        towerDegraded = true;
        cout << "*** Control Tower is degraded: every routing command now"
             << " costs 2 actions and every penalty is 5 points harsher. ***"
             << endl;
    }
}

// A missing flight that is not located inside its window breaches the
// Restricted Zone, which raises a hijack-style alarm.
void GameEngine::escalateMissingFlights()
{
    MissingFlight* walk = missingList.getHead();
    while (walk != 0 && !gameOver)
    {
        if (!walk->located && tick - walk->spawnTick >= walk->tickWindow)
        {
            cout << "+==========================================================+"
                 << endl;
            cout << "|  *** RESTRICTED ZONE BREACH ***" << endl;
            cout << "|  " << walk->name << " was never located and has"
                 << " breached the Restricted Zone." << endl;
            cout << "|  Hijack-style alarm raised." << endl;
            cout << "+==========================================================+"
                 << endl;
            breachCount++;
            walk->located = true;         // the search is over, it failed
            loseCredibility(penaltyValue(rules.failedHijackPenalty),
                            "Restricted Zone breach by " + walk->name);
            triggerLose("Restricted Zone breach by " + walk->name);
            return;
        }
        walk = walk->next;
    }
}

void GameEngine::triggerLose(const string& cause)
{
    if (gameOver)
    {
        return;
    }
    gameOver = true;
    playerWon = false;
    failureCause = cause;
}

// Final modal box, then the result is appended to leaderboard.txt.
void GameEngine::endGame()
{
    string result = playerWon ? "WIN" : "LOSE";
    int ticksShown = (tick > rules.maxTicks) ? rules.maxTicks : tick;

    ostringstream croLine, credLine, ticksLine, landedLine, resolvedLine,
        crashLine, hijackLine, breachLine, missingLine, warLine, failLine;
    croLine      << "  CRO:                     " << croName;
    credLine     << "  Final Credibility:       " << credibility;
    ticksLine    << "  Ticks Used:              " << ticksShown;
    landedLine   << "  Flights Landed Safely:   " << flightsLanded;
    resolvedLine << "  Emergencies Resolved:    " << emergenciesResolved;
    crashLine    << "  Crashes:                 " << crashCount;
    hijackLine   << "  Hijacks:                 " << hijackCount;
    breachLine   << "  Cyber Breaches:          " << breachCount;
    missingLine  << "  Missing Found:           " << missingFoundCount;
    warLine      << "  War Countered:           " << warCounteredCount;
    failLine     << "  Failure Cause:           " << failureCause;

    string titleLine = playerWon ? "                       YOU WIN"
                                  : "                       YOU LOSE";

    const int MIN_WIDTH = 58;
    int width = MIN_WIDTH;
    if ((int)croLine.str().length() > width)      width = (int)croLine.str().length();
    if ((int)credLine.str().length() > width)     width = (int)credLine.str().length();
    if ((int)ticksLine.str().length() > width)    width = (int)ticksLine.str().length();
    if ((int)landedLine.str().length() > width)   width = (int)landedLine.str().length();
    if ((int)resolvedLine.str().length() > width) width = (int)resolvedLine.str().length();
    if ((int)crashLine.str().length() > width)    width = (int)crashLine.str().length();
    if ((int)hijackLine.str().length() > width)   width = (int)hijackLine.str().length();
    if ((int)breachLine.str().length() > width)   width = (int)breachLine.str().length();
    if ((int)missingLine.str().length() > width)  width = (int)missingLine.str().length();
    if ((int)warLine.str().length() > width)      width = (int)warLine.str().length();
    if (!playerWon && (int)failLine.str().length() > width)
    {
        width = (int)failLine.str().length();
    }

    string border = "+" + std::string(width, '=') + "+";

    cout << endl;
    cout << border << endl;
    cout << boxLine(titleLine, width) << endl;
    cout << border << endl;
    cout << boxLine(croLine.str(), width) << endl;
    cout << boxLine(credLine.str(), width) << endl;
    cout << boxLine(ticksLine.str(), width) << endl;
    cout << boxLine(landedLine.str(), width) << endl;
    cout << boxLine(resolvedLine.str(), width) << endl;
    cout << boxLine(crashLine.str(), width) << endl;
    cout << boxLine(hijackLine.str(), width) << endl;
    cout << boxLine(breachLine.str(), width) << endl;
    cout << boxLine(missingLine.str(), width) << endl;
    cout << boxLine(warLine.str(), width) << endl;
    if (!playerWon)
    {
        cout << boxLine(failLine.str(), width) << endl;
    }
    cout << border << endl;

    int ticksUsed = (tick > rules.maxTicks) ? rules.maxTicks : tick;
    board.saveResult(croName, result, credibility, ticksUsed, crashCount,
                     hijackCount, breachCount);
}
