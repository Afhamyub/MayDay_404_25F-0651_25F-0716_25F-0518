// ============================================================================
// CommandHistory.cpp
// Module 3 : Command History & Undo
// ============================================================================
#include "CommandHistory.h"
#include <iostream>

using namespace std;

CommandHistory::CommandHistory()
{
    head = 0;
    tail = 0;
    undoTop = 0;
}

CommandHistory::~CommandHistory()
{
    CommandNode* c = head;
    while (c != 0)
    {
        CommandNode* dead = c;
        c = c->next;
        delete dead;
    }
    head = 0;
    tail = 0;

    while (undoTop != 0)
    {
        Snapshot* dead = undoTop;
        undoTop = undoTop->next;
        delete dead;
    }
}

// Append the command to the tail of the doubly linked list.
void CommandHistory::logCommand(const string& action, const string& callsign,
                                int tick)
{
    CommandNode* node = new CommandNode;
    node->action = action;
    node->callsign = callsign;
    node->tick = tick;
    node->next = 0;
    node->prev = tail;

    if (tail == 0)
    {
        head = node;
        tail = node;
    }
    else
    {
        tail->next = node;
        tail = node;
    }
}

Snapshot* CommandHistory::captureState(Flight* flight, const string& action) const
{
    Snapshot* snap = new Snapshot;
    snap->flight = flight;
    snap->callsign = flight->callsign;
    snap->priorRunway = flight->assignedRunway;
    snap->priorSector = flight->currentSector;
    snap->priorPriority = flight->priorityLevel;
    snap->priorStatus = flight->status;
    snap->priorEmergencyTick = flight->emergencyTick;
    snap->priorEscalationWindow = flight->escalationWindow;
    snap->action = action;
    snap->next = 0;
    return snap;
}

// Put the saved values back and discard any stale route, so the engine will
// recompute the corridor sequence on the next clearance.
void CommandHistory::restoreState(Snapshot* snap) const
{
    Flight* f = snap->flight;
    f->assignedRunway = snap->priorRunway;
    f->currentSector = snap->priorSector;
    f->priorityLevel = snap->priorPriority;
    f->status = snap->priorStatus;
    f->emergencyTick = snap->priorEmergencyTick;
    f->escalationWindow = snap->priorEscalationWindow;

    delete[] f->route;
    f->route = 0;
    f->routeLength = 0;
    f->routeIndex = 0;
    f->edgeTicksLeft = 0;
}

// Push the state a flight had BEFORE an undoable command was applied.
void CommandHistory::pushSnapshot(Flight* flight, const string& action)
{
    if (flight == 0)
    {
        return;
    }
    Snapshot* snap = captureState(flight, action);
    snap->next = undoTop;
    undoTop = snap;
}

// Pop one snapshot and restore it onto its flight.
bool CommandHistory::undo()
{
    if (undoTop == 0)
    {
        cout << "Error: nothing left to undo." << endl;
        return false;
    }
    Snapshot* snap = undoTop;
    undoTop = undoTop->next;

    restoreState(snap);
    cout << "   UNDO : " << snap->action << " on " << snap->callsign
         << " rolled back (runway " << snap->priorRunway << ", priority "
         << snap->priorPriority << ", sector " << snap->priorSector << ")."
         << endl;
    delete snap;
    return true;
}

// Remove every snapshot that points at a flight record which no longer exists.
void CommandHistory::invalidateSnapshots(const string& callsign)
{
    Snapshot* walk = undoTop;
    Snapshot* previous = 0;
    while (walk != 0)
    {
        Snapshot* nextSnap = walk->next;
        if (walk->callsign == callsign)
        {
            if (previous == 0)
            {
                undoTop = nextSnap;
            }
            else
            {
                previous->next = nextSnap;
            }
            delete walk;
        }
        else
        {
            previous = walk;
        }
        walk = nextSnap;
    }
}

// Walk backwards from the tail, newest command first.
void CommandHistory::displayHistory(int count) const
{
    cout << "+----------------------------------------------------------+" << endl;
    cout << "|  COMMAND HISTORY (most recent first)                     |" << endl;
    cout << "+----------------------------------------------------------+" << endl;
    if (tail == 0)
    {
        cout << "   No commands issued yet." << endl;
    }
    CommandNode* c = tail;
    int printed = 0;
    while (c != 0 && printed < count)
    {
        cout << "   Tick " << c->tick << " : " << c->action;
        if (c->callsign != "")
        {
            cout << " [" << c->callsign << "]";
        }
        cout << endl;
        c = c->prev;
        printed++;
    }
    cout << "+----------------------------------------------------------+" << endl;
}

void CommandHistory::displayLastCommand() const
{
    if (tail == 0)
    {
        cout << "   Last command : none" << endl;
        return;
    }
    cout << "   Last command : Tick " << tail->tick << " : " << tail->action;
    if (tail->callsign != "")
    {
        cout << " [" << tail->callsign << "]";
    }
    cout << endl;
}
