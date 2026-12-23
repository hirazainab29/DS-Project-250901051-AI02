#pragma once
#include "PatientStore.h"

// Structure 3: hash table keyed by patient ID, separate chaining, automatic rehash.
class HashStore : public PatientStore {
    struct Node { Patient p; Node* next; };
    Node** buckets;
    size_t bucketCount, count;

    size_t indexOf(int id, size_t m) const {        // multiplicative hashing
        unsigned int h = (unsigned int)id * 2654435761u;
        h ^= h >> 16;
        return h % m;
    }
    void rehash() {                                 // keeps load factor <= 0.75
        size_t m = bucketCount * 2;
        Node** bigger = new Node*[m]();
        for (size_t i = 0; i < bucketCount; i++)
            while (buckets[i]) {
                Node* n = buckets[i];
                buckets[i] = n->next;
                size_t j = indexOf(n->p.id, m);
                n->next = bigger[j];
                bigger[j] = n;
            }
        delete[] buckets;
        buckets = bigger;
        bucketCount = m;
    }

public:
    HashStore() : buckets(new Node*[16]()), bucketCount(16), count(0) {}
    ~HashStore() {
        for (size_t i = 0; i < bucketCount; i++)
            while (buckets[i]) { Node* n = buckets[i]; buckets[i] = n->next; delete n; }
        delete[] buckets;
    }
    HashStore(const HashStore&) = delete;
    HashStore& operator=(const HashStore&) = delete;

    const char* name() const override { return "HashTable"; }

    void insert(const Patient& p) override {
        if ((count + 1) * 4 > bucketCount * 3) rehash();
        size_t i = indexOf(p.id, bucketCount);
        buckets[i] = new Node{p, buckets[i]};
        count++;
    }
    Patient* find(int id) override {                // average O(1)
        for (Node* n = buckets[indexOf(id, bucketCount)]; n; n = n->next)
            if (n->p.id == id) return &n->p;
        return nullptr;
    }
    bool remove(int id, Patient& removed) override {
        Node** link = &buckets[indexOf(id, bucketCount)];
        while (*link && (*link)->p.id != id) link = &(*link)->next;
        if (!*link) return false;
        Node* dead = *link;
        removed = dead->p;
        *link = dead->next;
        delete dead;
        count--;
        return true;
    }
    bool update(const Patient& p) override {
        Patient* old = find(p.id);
        if (!old) return false;
        *old = p;
        return true;
    }
    bool popHighest(Patient& out) override {        // no order inside a hash table: full scan
        const Patient* best = nullptr;
        for (size_t i = 0; i < bucketCount; i++)
            for (Node* n = buckets[i]; n; n = n->next)
                if (!best || higherPriority(n->p, *best)) best = &n->p;
        if (!best) return false;
        int id = best->id;
        return remove(id, out);
    }
    void forEach(const std::function<void(const Patient&)>& visit) const override {
        for (size_t i = 0; i < bucketCount; i++)
            for (Node* n = buckets[i]; n; n = n->next) visit(n->p);
    }
    size_t size() const override { return count; }
};
