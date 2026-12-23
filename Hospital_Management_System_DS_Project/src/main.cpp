#include <ctime>
#include <iostream>
#include <limits>
#include <string>
#include "Memory.h"
#include "Benchmark.h"
using namespace std;

int readInt(const string& label, int lo, int hi) {
    int v;
    while (true) {
        cout << label;
        if (cin >> v && v >= lo && v <= hi) { cin.ignore(numeric_limits<streamsize>::max(), '\n'); return v; }
        if (cin.eof()) exit(0);
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        cout << "Please enter a number from " << lo << " to " << hi << ".\n";
    }
}
string readText(const string& label) {
    cout << label;
    string s;
    getline(cin, s);
    return s.empty() ? "Unknown" : s;
}
void show(const Patient& p) {
    cout << "  ID " << p.id << " | " << p.name << " | severity " << p.severity
         << " | arrival " << p.arrival << " | " << p.department << " | " << p.bed << '\n';
}
// Shows the 10 most urgent patients, for any structure.
void showQueue(const PatientStore& s) {
    vector<Patient> top;
    int perLevel[5] = {0};
    s.forEach([&](const Patient& p) {
        perLevel[p.severity - 1]++;
        size_t i = 0;
        while (i < top.size() && higherPriority(top[i], p)) i++;
        if (i < 10) { top.insert(top.begin() + i, p); if (top.size() > 10) top.pop_back(); }
    });
    cout << "Patients on board: " << s.size() << '\n';
    for (int i = 0; i < 5; i++) cout << "  severity " << i + 1 << ": " << perLevel[i] << '\n';
    cout << "Next 10 to be treated:\n";
    for (const Patient& p : top) show(p);
}

int main(int argc, char** argv) {
    bool bench = argc > 1 && string(argv[1]) == "--bench";
    string path = "data/patients.csv";
    vector<Patient> data = loadCsv(path);
    if (data.empty()) {
        cout << "Cannot load " << path << ". First run: python data_scripts/generate_data.py\n";
        return 1;
    }
    cout << "Loaded " << data.size() << " records.\n";
    if (bench) {   // --bench            (everything)  or  --bench N [structure 1-3]
        size_t onlyN = argc > 2 ? stoul(argv[2]) : 0;
        int onlyType = argc > 3 ? stoi(argv[3]) : 0;
        runBenchmark(data, "benchmarks/results.csv", onlyN, onlyType);
        return 0;
    }

    int type = readInt("Choose structure: 1) Array+Stack 2) Queue+LinkedList 3) Hash Table : ", 1, 3);
    unique_ptr<PatientStore> store(makeStore(type));
    for (const Patient& p : data) store->insert(p);
    Hospital hospital(*store);

    while (true) {
        cout << "\n[" << store->name() << "]\n1 Register  2 Search  3 Update  4 Delete  5 Treat next\n"
                "6 View queue  7 Undo  8 Run benchmark  0 Exit\n";
        int c = readInt("Choice: ", 0, 8);
        if (c == 0) break;
        if (c == 1 || c == 3) {
            Patient p{};
            p.id = readInt("Patient ID: ", 1, 2000000000);
            Patient* old = store->find(p.id);
            if (c == 1 && old) { cout << "ID already exists.\n"; continue; }
            if (c == 3 && !old) { cout << "Not found.\n"; continue; }
            if (old) { p = *old; show(p); }
            else { p.arrival = (long long)time(nullptr); setText(p.name, sizeof p.name, readText("Name: ")); }
            p.severity = readInt("Severity (1 critical - 5 minor): ", 1, 5);
            setText(p.department, sizeof p.department, readText("Department: "));
            setText(p.bed, sizeof p.bed, readText("Bed status: "));
            if (c == 1) hospital.add(p); else hospital.change(p);
            cout << "Saved.\n";
        } else if (c == 2) {
            Patient* p = store->find(readInt("Patient ID: ", 1, 2000000000));
            if (p) show(*p); else cout << "Not found.\n";
        } else if (c == 4) {
            cout << (hospital.erase(readInt("Patient ID: ", 1, 2000000000)) ? "Deleted.\n" : "Not found.\n");
        } else if (c == 5) {
            Patient p;
            if (hospital.treatNext(p)) { cout << "Now treating:\n"; show(p); }
            else cout << "No patients.\n";
        } else if (c == 6) showQueue(*store);
        else if (c == 7) cout << (hospital.undo() ? "Last change undone.\n" : "Nothing to undo.\n");
        else runBenchmark(data, "benchmarks/results.csv");
    }
}
