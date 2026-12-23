#pragma once
#include "PatientStore.h"
#include "UndoStack.h"

// Hospital operations = a data structure + the undo stack.
class Hospital {
    PatientStore& store;
    UndoStack history;
public:
    explicit Hospital(PatientStore& s) : store(s) {}

    bool add(const Patient& p) {
        if (store.find(p.id)) return false;          // no duplicate IDs
        store.insert(p);
        history.push(Action::Insert, p);
        return true;
    }
    bool erase(int id) {
        Patient old;
        if (!store.remove(id, old)) return false;
        history.push(Action::Delete, old);
        return true;
    }
    bool change(const Patient& p) {
        Patient* current = store.find(p.id);
        if (!current) return false;
        Patient old = *current;
        store.update(p);
        history.push(Action::Update, old);
        return true;
    }
    bool treatNext(Patient& out) {
        if (!store.popHighest(out)) return false;
        history.push(Action::Treat, out);
        return true;
    }
    bool undo() {
        Action a; Patient p; Patient dummy;
        if (!history.pop(a, p)) return false;
        if (a == Action::Insert)      store.remove(p.id, dummy);
        else if (a == Action::Update) store.update(p);
        else                          store.insert(p);   // undo Delete or Treat
        return true;
    }
};
