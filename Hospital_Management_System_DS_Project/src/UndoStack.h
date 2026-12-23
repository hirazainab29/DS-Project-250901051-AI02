#pragma once
#include "Patient.h"

enum class Action { Insert, Delete, Update, Treat };

// Our own linked stack (LIFO). It remembers how to reverse each change.
class UndoStack {
    struct Node { Action action; Patient before; Node* below; };
    Node* top = nullptr;
public:
    UndoStack() = default;
    UndoStack(const UndoStack&) = delete;
    UndoStack& operator=(const UndoStack&) = delete;
    ~UndoStack() { Action a; Patient p; while (pop(a, p)) {} }

    void push(Action a, const Patient& p) { top = new Node{a, p, top}; }
    bool pop(Action& a, Patient& p) {
        if (!top) return false;
        Node* n = top;
        a = n->action;
        p = n->before;
        top = n->below;
        delete n;
        return true;
    }
};
