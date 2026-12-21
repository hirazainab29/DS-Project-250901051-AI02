
#include <iostream>
#include <vector>
#include <string>
#include <fstream>
#include <sstream>
#include <iomanip>
#include <chrono>
#include <random>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <limits>
#include <tuple>
#include <cstdlib>


using namespace std;
using Clock = chrono::high_resolution_clock;

struct Patient {
    int id = 0;
    int severity = 5;                 // 1 = most urgent, 5 = least urgent
    long long arrival = 0;            // increasing arrival sequence
    string department;
    bool bedAllocated = false;

    // Internal handles used by the indexed heaps:
    int binaryHeapIndex = -1;
    void* fibonacciNode = nullptr;
};

bool higherPriority(const Patient* a, const Patient* b) {
    if (a->severity != b->severity) return a->severity < b->severity;
    if (a->arrival != b->arrival) return a->arrival < b->arrival;
    return a->id < b->id;
}

vector<string> departments = {
    "Cardiology", "Neurology", "Orthopedics", "Emergency",
    "Pediatrics", "General Medicine", "Surgery"
};

vector<Patient> generatePatients(int n) {
    vector<Patient> data;
    data.reserve(n);
    mt19937 rng(20261221); // fixed seed: reproducible dataset
    uniform_int_distribution<int> severityDist(1, 5);
    uniform_int_distribution<int> deptDist(0, static_cast<int>(departments.size()) - 1);

    for (int i = 0; i < n; ++i) {
        Patient p;
        p.id = 100000 + i;
        p.severity = severityDist(rng);
        p.arrival = i + 1;
        p.department = departments[deptDist(rng)];
        p.bedAllocated = false;
        data.push_back(p);
    }
    return data;
}

void saveDatasetCSV(const vector<Patient>& data, const string& filename) {
    ofstream out(filename);
    out << "PatientID,Severity,ArrivalTime,Department,BedAllocated\n";
    for (const auto& p : data)
        out << p.id << ',' << p.severity << ',' << p.arrival << ','
            << p.department << ',' << (p.bedAllocated ? "Yes" : "No") << '\n';
}

// ---------------------- CUSTOM OPEN-ADDRESSING HASH TABLE -------------------
class PatientHashTable {
    struct Entry {
        int key = -1;
        Patient* value = nullptr;
        bool occupied = false;
        bool deleted = false;
    };
    vector<Entry> table;
    size_t used = 0;

    size_t hashKey(int key) const {
        return (static_cast<uint32_t>(key) * 2654435761u) % table.size();
    }

public:
    explicit PatientHashTable(size_t capacity = 131071) : table(capacity) {}

    bool insert(int key, Patient* value) {
        size_t start = hashKey(key);
        for (size_t step = 0; step < table.size(); ++step) {
            size_t i = (start + step) % table.size();
            if (!table[i].occupied || table[i].deleted) {
                table[i] = {key, value, true, false};
                ++used;
                return true;
            }
            if (table[i].key == key) {
                table[i].value = value;
                return true;
            }
        }
        return false;
    }

    Patient* find(int key) const {
        size_t start = hashKey(key);
        for (size_t step = 0; step < table.size(); ++step) {
            size_t i = (start + step) % table.size();
            if (!table[i].occupied && !table[i].deleted) return nullptr;
            if (table[i].occupied && !table[i].deleted && table[i].key == key)
                return table[i].value;
        }
        return nullptr;
    }

    size_t memoryBytes() const { return table.size() * sizeof(Entry); }
};

// --------------------------- CUSTOM BINARY HEAP -----------------------------
class BinaryMinHeap {
    vector<Patient*> heap;

    void swapNodes(int a, int b) {
        swap(heap[a], heap[b]);
        heap[a]->binaryHeapIndex = a;
        heap[b]->binaryHeapIndex = b;
    }

    void siftUp(int i) {
        while (i > 0) {
            int parent = (i - 1) / 2;
            if (!higherPriority(heap[i], heap[parent])) break;
            swapNodes(i, parent);
            i = parent;
        }
    }

    void siftDown(int i) {
        int n = static_cast<int>(heap.size());
        while (true) {
            int left = 2 * i + 1, right = 2 * i + 2, best = i;
            if (left < n && higherPriority(heap[left], heap[best])) best = left;
            if (right < n && higherPriority(heap[right], heap[best])) best = right;
            if (best == i) break;
            swapNodes(i, best);
            i = best;
        }
    }

public:
    void insert(Patient* p) {
        p->binaryHeapIndex = static_cast<int>(heap.size());
        heap.push_back(p);
        siftUp(static_cast<int>(heap.size()) - 1);
    }

    Patient* extractMin() {
        if (heap.empty()) return nullptr;
        Patient* result = heap[0];
        result->binaryHeapIndex = -1;
        if (heap.size() == 1) {
            heap.pop_back();
            return result;
        }
        heap[0] = heap.back();
        heap[0]->binaryHeapIndex = 0;
        heap.pop_back();
        siftDown(0);
        return result;
    }

    void update(Patient* p) {
        int i = p->binaryHeapIndex;
        if (i < 0 || i >= static_cast<int>(heap.size())) return;
        siftUp(i);
        siftDown(p->binaryHeapIndex);
    }

    size_t size() const { return heap.size(); }
    size_t memoryBytes() const { return heap.capacity() * sizeof(Patient*); }
};

// --------------------- INTERMEDIATE: HASH TABLE + BINARY HEAP ----------------
class IntermediateSystem {
    vector<Patient> patients;
    PatientHashTable index;
    BinaryMinHeap priorityQueue;
    int availableBeds;

public:
    explicit IntermediateSystem(const vector<Patient>& source, int beds = 1000)
        : patients(source), index(max<size_t>(131071, source.size() * 2 + 1)),
          availableBeds(beds) {
        // Keep addresses stable when new patients are admitted during the demo.
        patients.reserve(source.size() * 2 + 10000);
        for (auto& p : patients) {
            index.insert(p.id, &p);
            priorityQueue.insert(&p);
        }
    }

    Patient* searchByID(int id) { return index.find(id); }

    bool admit(const Patient& p) {
        patients.push_back(p);
        Patient* stored = &patients.back();
        index.insert(stored->id, stored);
        priorityQueue.insert(stored);
        return true;
    }

    bool updateSeverity(int id, int newSeverity) {
        Patient* p = searchByID(id);
        if (!p || newSeverity < 1 || newSeverity > 5) return false;
        p->severity = newSeverity;
        priorityQueue.update(p);
        return true;
    }

    Patient* extractMostCritical() { return priorityQueue.extractMin(); }

    bool allocateBed(int id) {
        Patient* p = searchByID(id);
        if (!p || p->bedAllocated || availableBeds <= 0) return false;
        p->bedAllocated = true;
        --availableBeds;
        return true;
    }

    size_t size() const { return patients.size(); }
    size_t estimatedStructureBytes() const {
        return index.memoryBytes() + priorityQueue.memoryBytes();
    }
};


void printPatient(const Patient* p) {
    if (!p) { cout << "Patient not found or queue is empty.\n"; return; }
    cout << "ID: " << p->id << " | Severity: " << p->severity
         << " | Arrival: " << p->arrival << " | Department: " << p->department
         << " | Bed: " << (p->bedAllocated ? "Allocated" : "Not allocated") << '\n';
}

int main() {
    const int DATASET_SIZE = 60000;
    cout << "===== DATA STRUCTURE 2: HASH TABLE + BINARY MIN HEAP =====\n";
    cout << "Generating 60,000 synthetic patients...\n";
    vector<Patient> data = generatePatients(DATASET_SIZE);
    saveDatasetCSV(data, "patients_60000.csv");
    cout << "Dataset saved to patients_60000.csv\n";

    IntermediateSystem system(data);
    int choice = 0;
    while (choice != 6) {
        cout << "\n1. Admit patient\n2. Search Patient ID\n"
             << "3. Update severity\n4. Extract most critical patient\n"
             << "5. Allocate bed\n6. Exit\nChoose: ";
        if (!(cin >> choice)) {
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            cout << "Invalid input.\n";
            continue;
        }
        int id, severity;
        Patient p;
        switch (choice) {
        case 1:
            cout << "New Patient ID: "; cin >> p.id;
            cout << "Severity (1-5): "; cin >> p.severity;
            cout << "Arrival sequence: "; cin >> p.arrival;
            cout << "Department (one word): "; cin >> p.department;
            if (p.severity < 1 || p.severity > 5) {
                cout << "Severity must be from 1 to 5.\n"; break;
            }
            system.admit(p);
            cout << "Patient admitted.\n";
            break;
        case 2:
            cout << "Patient ID: "; cin >> id;
            printPatient(system.searchByID(id));
            break;
        case 3:
            cout << "Patient ID: "; cin >> id;
            cout << "New severity (1-5): "; cin >> severity;
            cout << (system.updateSeverity(id, severity) ? "Severity updated.\n" : "Update failed. Check ID/severity.\n");
            break;
        case 4:
            cout << "Most critical patient:\n";
            printPatient(system.extractMostCritical());
            break;
        case 5:
            cout << "Patient ID: "; cin >> id;
            cout << (system.allocateBed(id) ? "Bed allocated.\n" : "Bed allocation failed.\n");
            break;
        case 6:
            cout << "Goodbye.\n"; break;
        default:
            cout << "Choose 1-6.\n";
        }
    }
    return 0;
}
