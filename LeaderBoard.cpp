// ============================================================================
// LeaderBoard.cpp
// Module 11 : File Persistence
// ============================================================================
#include "LeaderBoard.h"
#include <iostream>
#include <fstream>
#include <ctime>
#include <cstdlib>

using namespace std;

// ===========================================================================
//                              ScenarioList
// ===========================================================================
ScenarioList::ScenarioList()
{
    head = 0;
    count = 0;
}

ScenarioList::~ScenarioList()
{
    ScenarioEvent* walk = head;
    while (walk != 0)
    {
        ScenarioEvent* dead = walk;
        walk = walk->next;
        delete dead;
    }
    head = 0;
}

void ScenarioList::add(int tick, const string& eventType, const string& target)
{
    ScenarioEvent* node = new ScenarioEvent;
    node->tick = tick;
    node->eventType = eventType;
    node->target = target;
    node->applied = false;
    node->next = 0;

    if (head == 0)
    {
        head = node;
    }
    else
    {
        ScenarioEvent* walk = head;
        while (walk->next != 0)
        {
            walk = walk->next;
        }
        walk->next = node;
    }
    count++;
}

ScenarioEvent* ScenarioList::getHead() const
{
    return head;
}

int ScenarioList::getCount() const
{
    return count;
}

// ===========================================================================
//                              LeaderBoard
// ===========================================================================
LeaderBoard::LeaderBoard(const string& file)
{
    fileName = file;
}

// Cut a line into fields on the separator character.
int LeaderBoard::splitLine(const string& line, char separator, string* parts,
                           int maxParts)
{
    int found = 0;
    string current = "";
    for (int i = 0; i < (int)line.length(); i++)
    {
        if (line[i] == separator)
        {
            if (found < maxParts)
            {
                parts[found] = trim(current);
                found++;
            }
            current = "";
        }
        else if (line[i] != '\r')
        {
            current = current + line[i];
        }
    }
    if (found < maxParts)
    {
        parts[found] = trim(current);
        found++;
    }
    return found;
}

string LeaderBoard::trim(const string& text)
{
    int start = 0;
    int end = (int)text.length() - 1;
    while (start <= end && (text[start] == ' ' || text[start] == '\t' ||
                            text[start] == '\r' || text[start] == '\n'))
    {
        start++;
    }
    while (end >= start && (text[end] == ' ' || text[end] == '\t' ||
                            text[end] == '\r' || text[end] == '\n'))
    {
        end--;
    }
    if (end < start)
    {
        return "";
    }
    return text.substr(start, end - start + 1);
}

// Convert a field to an int, falling back when the field is not a number.
int LeaderBoard::toInt(const string& text, int fallback)
{
    string clean = trim(text);
    if (clean.length() == 0)
    {
        return fallback;
    }
    int value = 0;
    int sign = 1;
    int i = 0;
    if (clean[0] == '-')
    {
        sign = -1;
        i = 1;
    }
    bool anyDigit = false;
    for (; i < (int)clean.length(); i++)
    {
        if (clean[i] < '0' || clean[i] > '9')
        {
            return anyDigit ? sign * value : fallback;
        }
        value = value * 10 + (clean[i] - '0');
        anyDigit = true;
    }
    if (!anyDigit)
    {
        return fallback;
    }
    return sign * value;
}

void LeaderBoard::defaultRules(Rules& rules)
{
    rules.maxTicks = 30;
    rules.startingCredibility = 100;
    rules.wrongCommandPenalty = 5;
    rules.failedHijackPenalty = 20;
    rules.failedCyberPenalty = 15;
    rules.nonEmergencyRunwayPenalty = 10;
    rules.crashPenalty = 50;
    rules.hijackCounterGain = 20;
    rules.cyberCounterGain = 15;
    rules.warCounterGain = 30;
    rules.missingFoundGain = 20;
    rules.safeLandingGain = 2;
    rules.winCondition = "Survive All Ticks";
    rules.loseCondition =
        "Crash_OR_Hijack_OR_CyberBreach_OR_WarFailure_OR_CredibilityZero";
}

// ---------------------------------------------------------------------------
// flights.txt : Callsign|Type|Airline|From|To|Passengers|Fuel|CurrentSector|
//               AssignedRunway|Priority|ArrivalTick
// ---------------------------------------------------------------------------
bool LeaderBoard::loadFlights(const string& filename, Registration& registry,
                              BSTflight& manifest, AVLflight& index,
                              int currentTick, Flight*& pendingHead)
{
    ifstream file(filename.c_str());
    if (!file.is_open())
    {
        cout << "Error: Cannot open " << filename
             << ", no flight loaded." << endl;
        return false;
    }

    string line;
    int loaded = 0;
    int pending = 0;
    bool firstLine = true;
    Flight* pendingTail = 0;

    while (getline(file, line))
    {
        line = trim(line);
        if (line.length() == 0)
        {
            continue;
        }
        if (firstLine)
        {
            firstLine = false;
            if (line.find("Callsign") != string::npos)
            {
                continue;                  // header row
            }
        }

        string parts[11];
        int count = splitLine(line, '|', parts, 11);
        if (count < 11)
        {
            cout << "Error: Malformed flight record skipped : " << line
                 << endl;
            continue;
        }

        Flight* f = registry.createFlight(parts[0], parts[1], parts[2],
                                          parts[3], parts[4],
                                          toInt(parts[5], 0),
                                          toInt(parts[6], 10), parts[7],
                                          parts[8], toInt(parts[9], PR_NORMAL),
                                          toInt(parts[10], 0));
        if (f->priorityLevel < 1 || f->priorityLevel > 9)
        {
            f->priorityLevel = PR_NORMAL;
        }

        if (f->arrivalTick <= currentTick)
        {
            registry.addFlight(f);
            manifest.insert(f);
            index.insert(f);
            loaded++;
        }
        else
        {
            // Future arrival, parked until its spawn tick.
            f->next = 0;
            if (pendingHead == 0)
            {
                pendingHead = f;
                pendingTail = f;
            }
            else
            {
                if (pendingTail == 0)
                {
                    pendingTail = pendingHead;
                    while (pendingTail->next != 0)
                    {
                        pendingTail = pendingTail->next;
                    }
                }
                pendingTail->next = f;
                pendingTail = f;
            }
            pending++;
        }
    }
    file.close();
    cout << "   " << filename << " : " << loaded << " active flight(s), "
         << pending << " scheduled arrival(s)." << endl;
    return true;
}

// ---------------------------------------------------------------------------
// crew.txt : EmployeeID|Name|Role|AssignedCallsign
// ---------------------------------------------------------------------------
bool LeaderBoard::loadCrew(const string& filename, Registration& registry)
{
    ifstream file(filename.c_str());
    if (!file.is_open())
    {
        cout << "Error: Cannot open " << filename << ", no crew loaded."
             << endl;
        return false;
    }

    string line;
    int loaded = 0;
    bool firstLine = true;
    while (getline(file, line))
    {
        line = trim(line);
        if (line.length() == 0)
        {
            continue;
        }
        if (firstLine)
        {
            firstLine = false;
            if (line.find("EmployeeID") != string::npos)
            {
                continue;
            }
        }
        string parts[4];
        int count = splitLine(line, '|', parts, 4);
        if (count < 4)
        {
            cout << "Error: Malformed crew record skipped : " << line
                 << endl;
            continue;
        }
        registry.addCrew(parts[0], parts[1], parts[2], parts[3]);
        loaded++;
    }
    file.close();
    cout << "   " << filename << " : " << loaded << " crew record(s)." << endl;
    return true;
}

// ---------------------------------------------------------------------------
// airspace.txt : From|To|WeightTicks
// ---------------------------------------------------------------------------
bool LeaderBoard::loadAirspace(const string& filename, SpaceGraph& graph)
{
    ifstream file(filename.c_str());
    if (!file.is_open())
    {
        cout << "Error: Cannot open " << filename
             << ", airspace network is empty." << endl;
        return false;
    }

    string line;
    int corridors = 0;
    bool firstLine = true;
    while (getline(file, line))
    {
        line = trim(line);
        if (line.length() == 0)
        {
            continue;
        }
        if (firstLine)
        {
            firstLine = false;
            if (line.find("From") != string::npos)
            {
                continue;
            }
        }
        string parts[3];
        int count = splitLine(line, '|', parts, 3);
        if (count < 3 || parts[0].length() == 0 || parts[1].length() == 0)
        {
            cout << "Error: Malformed corridor skipped : " << line << endl;
            continue;
        }
        graph.addCorridor(parts[0], parts[1], toInt(parts[2], 1));
        corridors++;
    }
    file.close();
    cout << "   " << filename << " : " << graph.getSectorCount()
         << " sector(s), " << corridors << " corridor(s)." << endl;
    return true;
}

// ---------------------------------------------------------------------------
// scenario.txt : Tick|EventType|Target
// ---------------------------------------------------------------------------
bool LeaderBoard::loadScenario(const string& filename, ScenarioList& scenario)
{
    ifstream file(filename.c_str());
    if (!file.is_open())
    {
        cout << "Error: Cannot open " << filename
             << ", the scenario will be empty." << endl;
        return false;
    }

    string line;
    bool firstLine = true;
    while (getline(file, line))
    {
        line = trim(line);
        if (line.length() == 0)
        {
            continue;
        }
        if (firstLine)
        {
            firstLine = false;
            if (line.find("Tick") != string::npos)
            {
                continue;
            }
        }
        string parts[3];
        int count = splitLine(line, '|', parts, 3);
        if (count < 3)
        {
            cout << "Error: Malformed scenario row skipped : " << line
                 << endl;
            continue;
        }
        scenario.add(toInt(parts[0], 0), parts[1], parts[2]);
    }
    file.close();
    cout << "   " << filename << " : " << scenario.getCount() << " event(s)."
         << endl;
    return true;
}

// ---------------------------------------------------------------------------
// rules.txt : Key = Value. Unknown keys are ignored, missing keys keep their
// default value.
// ---------------------------------------------------------------------------
bool LeaderBoard::loadRules(const string& filename, Rules& rules)
{
    defaultRules(rules);

    ifstream file(filename.c_str());
    if (!file.is_open())
    {
        cout << "Error: Cannot open " << filename
             << ", default rules are used." << endl;
        return false;
    }

    string line;
    int applied = 0;
    while (getline(file, line))
    {
        line = trim(line);
        if (line.length() == 0)
        {
            continue;
        }
        string parts[2];
        int count = splitLine(line, '=', parts, 2);
        if (count < 2)
        {
            continue;
        }
        string key = parts[0];
        string value = parts[1];

        if (key == "Max Ticks")
        {
            rules.maxTicks = toInt(value, rules.maxTicks);
        }
        else if (key == "Starting Credibility")
        {
            rules.startingCredibility = toInt(value, rules.startingCredibility);
        }
        else if (key == "Wrong Command Penalty")
        {
            rules.wrongCommandPenalty = toInt(value, rules.wrongCommandPenalty);
        }
        else if (key == "Failed Hijack Penalty")
        {
            rules.failedHijackPenalty = toInt(value, rules.failedHijackPenalty);
        }
        else if (key == "Failed Cyber Penalty")
        {
            rules.failedCyberPenalty = toInt(value, rules.failedCyberPenalty);
        }
        else if (key == "Non Emergency Runway Penalty")
        {
            rules.nonEmergencyRunwayPenalty =
                toInt(value, rules.nonEmergencyRunwayPenalty);
        }
        else if (key == "Crash Penalty")
        {
            rules.crashPenalty = toInt(value, rules.crashPenalty);
        }
        else if (key == "Hijack Counter Gain")
        {
            rules.hijackCounterGain = toInt(value, rules.hijackCounterGain);
        }
        else if (key == "Cyber Counter Gain")
        {
            rules.cyberCounterGain = toInt(value, rules.cyberCounterGain);
        }
        else if (key == "War Counter Gain")
        {
            rules.warCounterGain = toInt(value, rules.warCounterGain);
        }
        else if (key == "Missing Found Gain")
        {
            rules.missingFoundGain = toInt(value, rules.missingFoundGain);
        }
        else if (key == "Safe Landing Gain")
        {
            rules.safeLandingGain = toInt(value, rules.safeLandingGain);
        }
        else if (key == "Win Condition")
        {
            rules.winCondition = value;
        }
        else if (key == "Lose Condition")
        {
            rules.loseCondition = value;
        }
        else
        {
            continue;
        }
        applied++;
    }
    file.close();

    if (applied == 0 || rules.maxTicks <= 0 || rules.startingCredibility <= 0)
    {
        cout << "Error: " << filename
             << " is corrupt, default rules are used." << endl;
        defaultRules(rules);
        return false;
    }
    return true;
}

// Print any plain text file (about.txt, rules.txt, gamemenu.txt, mainmenu.txt).
bool LeaderBoard::displayTextFile(const string& filename) const
{
    ifstream file(filename.c_str());
    if (!file.is_open())
    {
        cout << "Error: Cannot open " << filename << "." << endl;
        return false;
    }
    string line;
    while (getline(file, line))
    {
        cout << line << endl;
    }
    file.close();
    return true;
}

// Today's date as DD-MM-YY, matching the leaderboard format.
string LeaderBoard::todayAsString()
{
    time_t now = time(0);
    tm local;
    localtime_s(&local, &now);

    int day = local.tm_mday;
    int month = local.tm_mon + 1;
    int year = (local.tm_year + 1900) % 100;

    string text = "";
    if (day < 10)
    {
        text = text + "0";
    }
    char buffer[8];
    _itoa_s(day, buffer, 8, 10);
    text = text + buffer + "-";
    if (month < 10)
    {
        text = text + "0";
    }
    _itoa_s(month, buffer, 8, 10);
    text = text + buffer + "-";
    if (year < 10)
    {
        text = text + "0";
    }
    _itoa_s(year, buffer, 8, 10);
    text = text + buffer;
    return text;
}

// Append one result row to leaderboard.txt.
void LeaderBoard::saveResult(const string& commander, const string& result,
                             int credibility, int ticks, int crashes,
                             int hijacks, int breaches)
{
    // Count the rows already present so the new row gets the next number.
    int rows = 0;
    ifstream reader(fileName.c_str());
    bool hasHeader = false;
    if (reader.is_open())
    {
        string line;
        bool firstLine = true;
        while (getline(reader, line))
        {
            line = trim(line);
            if (line.length() == 0)
            {
                continue;
            }
            if (firstLine)
            {
                firstLine = false;
                if (line.find("CRO") != string::npos)
                {
                    hasHeader = true;
                    continue;
                }
            }
            rows++;
        }
        reader.close();
    }

    ofstream writer(fileName.c_str(), ios::app);
    if (!writer.is_open())
    {
        cout << "Error: Cannot write to " << fileName
             << ", the result was not saved." << endl;
        return;
    }
    if (!hasHeader && rows == 0)
    {
        writer << "#|CRO|Result|Cred|Ticks|Crash|Hijack|Breach|Date" << endl;
    }
    writer << (rows + 1) << "|" << commander << "|" << result << "|"
           << credibility << "|" << ticks << "|" << crashes << "|" << hijacks
           << "|" << breaches << "|" << todayAsString() << endl;
    writer.close();
    cout << "Result saved to leaderboard." << endl;
}

// WIN above LOSE, then higher credibility, then more ticks, then newer date.
bool LeaderBoard::ranksHigher(const BoardEntry& a, const BoardEntry& b)
{
    bool aWin = (a.result == "WIN");
    bool bWin = (b.result == "WIN");
    if (aWin != bWin)
    {
        return aWin;
    }
    if (a.credibility != b.credibility)
    {
        return a.credibility > b.credibility;
    }
    if (a.ticks != b.ticks)
    {
        return a.ticks > b.ticks;
    }

    // Dates are stored as DD-MM-YY, compare year, then month, then day.
    string aParts[3];
    string bParts[3];
    splitLine(a.date, '-', aParts, 3);
    splitLine(b.date, '-', bParts, 3);
    int aKey = toInt(aParts[2], 0) * 10000 + toInt(aParts[1], 0) * 100 +
               toInt(aParts[0], 0);
    int bKey = toInt(bParts[2], 0) * 10000 + toInt(bParts[1], 0) * 100 +
               toInt(bParts[0], 0);
    return aKey > bKey;
}

// Read every stored result, rank it and print the board.
void LeaderBoard::displayLeaderboard() const
{
    ifstream file(fileName.c_str());
    if (!file.is_open())
    {
        cout << "Error: Cannot open " << fileName
             << ", no past result to show." << endl;
        return;
    }

    int capacity = 64;
    BoardEntry* entries = new BoardEntry[capacity];
    int count = 0;
    string line;
    bool firstLine = true;

    while (getline(file, line))
    {
        line = trim(line);
        if (line.length() == 0)
        {
            continue;
        }
        if (firstLine)
        {
            firstLine = false;
            if (line.find("CRO") != string::npos)
            {
                continue;
            }
        }
        string parts[9];
        int fields = splitLine(line, '|', parts, 9);
        if (fields < 9)
        {
            cout << "Error: Malformed leaderboard row skipped : " << line
                 << endl;
            continue;
        }
        if (count == capacity)
        {
            // Grow the array by hand.
            int newCapacity = capacity * 2;
            BoardEntry* bigger = new BoardEntry[newCapacity];
            for (int i = 0; i < count; i++)
            {
                bigger[i] = entries[i];
            }
            delete[] entries;
            entries = bigger;
            capacity = newCapacity;
        }
        entries[count].cro = parts[1];
        entries[count].result = parts[2];
        entries[count].credibility = toInt(parts[3], 0);
        entries[count].ticks = toInt(parts[4], 0);
        entries[count].crashes = toInt(parts[5], 0);
        entries[count].hijacks = toInt(parts[6], 0);
        entries[count].breaches = toInt(parts[7], 0);
        entries[count].date = parts[8];
        count++;
    }
    file.close();

    // Selection sort using the ranking rules of section 7.2.
    for (int i = 0; i < count - 1; i++)
    {
        int best = i;
        for (int j = i + 1; j < count; j++)
        {
            if (ranksHigher(entries[j], entries[best]))
            {
                best = j;
            }
        }
        if (best != i)
        {
            BoardEntry temp = entries[i];
            entries[i] = entries[best];
            entries[best] = temp;
        }
    }

    cout << "+==========================================================+" << endl;
    cout << "|                      LEADER BOARD                        |" << endl;
    cout << "+==========================================================+" << endl;
    cout << " #  CRO            Result  Cred  Ticks  Crash  Hijack  Breach  Date"
         << endl;
    if (count == 0)
    {
        cout << " No result stored yet." << endl;
    }
    for (int i = 0; i < count; i++)
    {
        cout << " " << (i + 1) << "  " << entries[i].cro << "   "
             << entries[i].result << "   " << entries[i].credibility << "   "
             << entries[i].ticks << "   " << entries[i].crashes << "   "
             << entries[i].hijacks << "   " << entries[i].breaches << "   "
             << entries[i].date << endl;
    }
    cout << "+==========================================================+" << endl;
    delete[] entries;
}
