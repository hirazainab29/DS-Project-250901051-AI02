#pragma once
#include "PatientStore.h"

// Structure 2: five queues (one per severity), each a doubly linked list.
// Front of a queue = patient who has waited longest.
class LinkedQueueStore : public PatientStore {
    struct Node { Patient p; Node* prev; Node* next; };
    static const int LEVELS = 5;
    Node* head[LEVELS];
    Node* tail[LEVELS];
    size_t count;

    Node* findNode(int id) const {                  // O(n)
        for (int q = 0; q < LEVELS; q++)
            for (Node* n = head[q]; n; n = n->next)
                if (n->p.id == id) return n;
        return nullptr;
    }
    void unlink(Node* n) {                          // O(1)
        int q = n->p.severity - 1;
        if (n->prev) n->prev->next = n->next; else head[q] = n->next;
        if (n->next) n->next->prev = n->prev; else tail[q] = n->prev;
        delete n;
        count--;
    }

public:
    LinkedQueueStore() : head{}, tail{}, count(0) {}
    ~LinkedQueueStore() {
        for (int q = 0; q < LEVELS; q++)
            while (head[q]) { Node* n = head[q]; head[q] = n->next; delete n; }
    }
    LinkedQueueStore(const LinkedQueueStore&) = delete;
    LinkedQueueStore& operator=(const LinkedQueueStore&) = delete;

    const char* name() const override { return "Queue+LinkedList"; }

    void insert(const Patient& p) override {
        int q = p.severity - 1;
        Node* after = tail[q];                      // newest arrival: stops at once, O(1)
        while (after && higherPriority(p, after->p)) after = after->prev;
        Node* n = new Node{p, after, after ? after->next : head[q]};
        if (n->next) n->next->prev = n; else tail[q] = n;
        if (after) after->next = n; else head[q] = n;
        count++;
    }
    Patient* find(int id) override {
        Node* n = findNode(id);
        return n ? &n->p : nullptr;
    }
    bool remove(int id, Patient& removed) override {
        Node* n = findNode(id);
        if (!n) return false;
        removed = n->p;
        unlink(n);
        return true;
    }
    bool update(const Patient& p) override {
        Node* n = findNode(p.id);
        if (!n) return false;
        if (n->p.severity == p.severity && n->p.arrival == p.arrival) n->p = p;
        else { unlink(n); insert(p); }              // move to the correct queue/place
        return true;
    }
    bool popHighest(Patient& out) override {        // front of first non-empty queue: O(1)
        for (int q = 0; q < LEVELS; q++)
            if (head[q]) { out = head[q]->p; unlink(head[q]); return true; }
        return false;
    }
    void forEach(const std::function<void(const Patient&)>& visit) const override {
        for (int q = 0; q < LEVELS; q++)
            for (Node* n = head[q]; n; n = n->next) visit(n->p);
    }
    size_t size() const override { return count; }
};
