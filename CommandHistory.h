// ============================================================================
// CommandHistory.h
// Module 3 : Command History & Undo  (Phase 1 - Linear Structures)
//
// Every command issued by the CRO is logged to a doubly linked list. The most
// recent status-changing command can be undone through a custom linked stack of
// snapshots.
// ============================================================================
#ifndef COMMANDHISTORY_H
#define COMMANDHISTORY_H

#include "Registration.h"

// One entry of the doubly linked command log.
struct CommandNode
{
    std::string action;
    std::string callsign;
    int tick;
    CommandNode* prev;
    CommandNode* next;
};

// One snapshot of a flight taken before a status-changing command.
struct Snapshot
{
    Flight* flight;              // record the snapshot belongs to
    std::string callsign;
    std::string priorRunway;
    std::string priorSector;
    int priorPriority;
    int priorStatus;
    int priorEmergencyTick;
    int priorEscalationWindow;
    std::string action;          // command that produced this snapshot
    Snapshot* next;              // linked stack link
};

class CommandHistory
{
private:
    CommandNode* head;      // oldest command
    CommandNode* tail;      // newest command

    Snapshot* undoTop;      // stack of states that can be restored

    // Capture the present state of a flight into a snapshot node.
    Snapshot* captureState(Flight* flight, const std::string& action) const;
    // Write a snapshot back onto its flight record.
    void restoreState(Snapshot* snap) const;

public:
    CommandHistory();
    ~CommandHistory();

    void logCommand(const std::string& action, const std::string& callsign,
                    int tick);
    void pushSnapshot(Flight* flight, const std::string& action);
    bool undo();                       // false when the undo stack is empty
    // Drop every snapshot of a flight that has left the game, so that undo can
    // never write into a freed record.
    void invalidateSnapshots(const std::string& callsign);
    void displayHistory(int count) const;   // last count commands, newest first
    void displayLastCommand() const;
};

#endif
