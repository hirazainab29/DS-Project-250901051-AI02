#pragma once
// One emergency admission record. Fixed-size text makes memory use easy to explain.
struct Patient {
    int id;
    int severity;          // 1 = most critical ... 5 = least critical
    long long arrival;     // arrival time (seconds); smaller = came earlier
    char name[24];
    char department[16];
    char bed[16];          // Waiting, BedAssigned, ICUHold
};

// Triage rule used by ALL structures: severity, then arrival time, then ID.
inline bool higherPriority(const Patient& a, const Patient& b) {
    if (a.severity != b.severity) return a.severity < b.severity;
    if (a.arrival != b.arrival)   return a.arrival < b.arrival;
    return a.id < b.id;
}
