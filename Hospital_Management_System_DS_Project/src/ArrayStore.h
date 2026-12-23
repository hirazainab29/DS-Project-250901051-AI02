#pragma once
#include "PatientStore.h"

// Structure 1 (baseline): our own unsorted dynamic array.
// The undo STACK (UndoStack.h) completes the "Array + Stack" design.
class ArrayStore : public PatientStore {
    Patient* data;
    size_t count, capacity;

    void grow() {                         // double the capacity when full
        capacity *= 2;
        Patient* bigger = new Patient[capacity];
        for (size_t i = 0; i < count; i++) bigger[i] = data[i];
        delete[] data;
        data = bigger;
    }
    long long indexOf(int id) const {     // linear search: O(n)
        for (size_t i = 0; i < count; i++)
            if (data[i].id == id) return (long long)i;
        return -1;
    }
    void removeAt(size_t i) { data[i] = data[--count]; }  // move last into the gap

public:
    ArrayStore() : data(new Patient[16]), count(0), capacity(16) {}
    ~ArrayStore() { delete[] data; }
    ArrayStore(const ArrayStore&) = delete;
    ArrayStore& operator=(const ArrayStore&) = delete;

    const char* name() const override { return "Array+Stack"; }
    void insert(const Patient& p) override {
        if (count == capacity) grow();
        data[count++] = p;
    }
    Patient* find(int id) override {
        long long i = indexOf(id);
        return i < 0 ? nullptr : &data[i];
    }
    bool remove(int id, Patient& removed) override {
        long long i = indexOf(id);
        if (i < 0) return false;
        removed = data[i];
        removeAt((size_t)i);
        return true;
    }
    bool update(const Patient& p) override {
        Patient* old = find(p.id);
        if (!old) return false;
        *old = p;
        return true;
    }
    bool popHighest(Patient& out) override {   // scan everyone: O(n)
        if (count == 0) return false;
        size_t best = 0;
        for (size_t i = 1; i < count; i++)
            if (higherPriority(data[i], data[best])) best = i;
        out = data[best];
        removeAt(best);
        return true;
    }
    void forEach(const std::function<void(const Patient&)>& visit) const override {
        for (size_t i = 0; i < count; i++) visit(data[i]);
    }
    size_t size() const override { return count; }
};
