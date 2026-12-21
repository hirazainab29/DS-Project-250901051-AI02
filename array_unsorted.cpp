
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

// ------------------------- BASELINE: UNSORTED ARRAY -------------------------
class BaselineArray {
    vector<Patient> patients;
    int availableBeds;

public:
    explicit BaselineArray(const vector<Patient>& source, int beds = 1000)
        : patients(source), availableBeds(beds) {}

    Patient* searchByID(int id) {
        for (auto& p : patients)
            if (p.id == id) return &p;
        return nullptr;
    }

    bool admit(const Patient& p) {
        patients.push_back(p);
        return true;
    }

    bool updateSeverity(int id, int newSeverity) {
        Patient* p = searchByID(id);
        if (!p || newSeverity < 1 || newSeverity > 5) return false;
        p->severity = newSeverity;
        return true;
    }

    Patient* extractMostCritical() {
        if (patients.empty()) return nullptr;
        auto it = min_element(patients.begin(), patients.end(),
            [](const Patient& a, const Patient& b) {
                if (a.severity != b.severity) return a.severity < b.severity;
                if (a.arrival != b.arrival) return a.arrival < b.arrival;
                return a.id < b.id;
            });
        // Return a copy in static storage because erasing shifts vector elements.
        static Patient extracted;
        extracted = *it;
        patients.erase(it);
        return &extracted;
    }

    bool allocateBed(int id) {
        Patient* p = searchByID(id);
        if (!p || p->bedAllocated || availableBeds <= 0) return false;
        p->bedAllocated = true;
        --availableBeds;
        return true;
    }

    size_t size() const { return patients.size(); }
};


void printPatient(const Patient* p) {
    if (!p) { cout << "Patient not found or queue is empty.\n"; return; }
    cout << "ID: " << p->id << " | Severity: " << p->severity
         << " | Arrival: " << p->arrival << " | Department: " << p->department
         << " | Bed: " << (p->bedAllocated ? "Allocated" : "Not allocated") << '\n';
}

int main() {
    const int DATASET_SIZE = 60000;
    cout << "===== DATA STRUCTURE 1: UNSORTED ARRAY =====\n";
    cout << "Generating 60,000 synthetic patients...\n";
    vector<Patient> data = generatePatients(DATASET_SIZE);
    saveDatasetCSV(data, "patients_60000.csv");
    cout << "Dataset saved to patients_60000.csv\n";

    BaselineArray system(data);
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
