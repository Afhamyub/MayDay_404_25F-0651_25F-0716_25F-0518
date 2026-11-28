// ============================================================================
// LeaderBoard.h
// Module 11 : File Persistence  (Phase 4 - Integration)
//
// All file handling of the game lives here: the input files read at startup
// (flights.txt, crew.txt, airspace.txt, scenario.txt, rules.txt, about.txt,
// gamemenu.txt) and the output file appended at game end (leaderboard.txt).
// ============================================================================
#ifndef LEADERBOARD_H
#define LEADERBOARD_H

#include "Registration.h"
#include "BSTflight.h"
#include "AVLflight.h"
#include "SpaceGraph.h"

// ---------------------------------------------------------------------------
// Rules read from rules.txt. The values below are the defaults used when the
// file is missing or corrupt.
// ---------------------------------------------------------------------------
struct Rules
{
    int maxTicks;
    int startingCredibility;
    int wrongCommandPenalty;
    int failedHijackPenalty;
    int failedCyberPenalty;
    int nonEmergencyRunwayPenalty;
    int crashPenalty;
    int hijackCounterGain;
    int cyberCounterGain;
    int warCounterGain;
    int missingFoundGain;
    int safeLandingGain;
    std::string winCondition;
    std::string loseCondition;
};

// ---------------------------------------------------------------------------
// One scheduled event of scenario.txt : Tick | EventType | Target
// ---------------------------------------------------------------------------
struct ScenarioEvent
{
    int tick;
    std::string eventType;
    std::string target;
    bool applied;
    ScenarioEvent* next;
};

// Linked list of scenario events, kept in file order.
class ScenarioList
{
private:
    ScenarioEvent* head;
    int count;

public:
    ScenarioList();
    ~ScenarioList();
    void add(int tick, const std::string& eventType, const std::string& target);
    ScenarioEvent* getHead() const;
    int getCount() const;
};

// ---------------------------------------------------------------------------
// One leaderboard row : #|CRO|Result|Cred|Ticks|Crash|Hijack|Breach|Date
// ---------------------------------------------------------------------------
struct BoardEntry
{
    std::string cro;
    std::string result;
    int credibility;
    int ticks;
    int crashes;
    int hijacks;
    int breaches;
    std::string date;
};

class LeaderBoard
{
private:
    std::string fileName;

    // Split one pipe separated line into at most maxParts fields.
    static int splitLine(const std::string& line, char separator,
                         std::string* parts, int maxParts);
    // Rank order required by section 7.2 (result, credibility, ticks, date).
    static bool ranksHigher(const BoardEntry& a, const BoardEntry& b);
    static std::string todayAsString();

public:
    LeaderBoard(const std::string& file);

    // Small text helpers, shared with the game engine for console input.
    static std::string trim(const std::string& text);
    static int toInt(const std::string& text, int fallback);

    // ---- startup loaders ---------------------------------------------------
    // Flights whose arrivalTick is still in the future are not registered yet:
    // they are handed back on pendingHead so the engine can spawn them later.
    bool loadFlights(const std::string& filename, Registration& registry,
                     BSTflight& manifest, AVLflight& index, int currentTick,
                     Flight*& pendingHead);
    bool loadCrew(const std::string& filename, Registration& registry);
    bool loadAirspace(const std::string& filename, SpaceGraph& graph);
    bool loadScenario(const std::string& filename, ScenarioList& scenario);
    bool loadRules(const std::string& filename, Rules& rules);
    bool displayTextFile(const std::string& filename) const;  // about, menus

    // ---- result persistence -----------------------------------------------
    void saveResult(const std::string& commander, const std::string& result,
                    int credibility, int ticks, int crashes, int hijacks,
                    int breaches);
    void displayLeaderboard() const;

    static void defaultRules(Rules& rules);
};

#endif
