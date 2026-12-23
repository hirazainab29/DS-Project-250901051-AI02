#pragma once

struct Patient {
    int id;
    int severity;          
    long long arrival;     
    char name[24];
    char department[16];
    char bed[16];        
};

inline bool higherPriority(const Patient& a, const Patient& b) {
    if (a.severity != b.severity) return a.severity < b.severity;
    if (a.arrival != b.arrival)   return a.arrival < b.arrival;
    return a.id < b.id;
}
