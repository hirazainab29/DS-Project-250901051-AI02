#pragma once
#include <cstring>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>      // std containers are used ONLY for file input and test workloads
#include "Patient.h"

inline void setText(char* dest, size_t size, const std::string& src) {
    std::strncpy(dest, src.c_str(), size - 1);
    dest[size - 1] = '\0';
}

// CSV columns: id,name,severity,arrival,department,bed
inline std::vector<Patient> loadCsv(const std::string& path) {
    std::vector<Patient> rows;
    std::ifstream file(path);
    std::string line, f[6];
    std::getline(file, line);                        // skip header
    while (std::getline(file, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        std::stringstream ss(line);
        int i = 0;
        while (i < 6 && std::getline(ss, f[i], ',')) i++;
        if (i != 6) continue;                        // skip broken lines
        try {
            Patient p{};
            p.id = std::stoi(f[0]);
            setText(p.name, sizeof p.name, f[1]);
            p.severity = std::stoi(f[2]);
            p.arrival = std::stoll(f[3]);
            setText(p.department, sizeof p.department, f[4]);
            setText(p.bed, sizeof p.bed, f[5]);
            if (p.severity >= 1 && p.severity <= 5) rows.push_back(p);
        } catch (const std::exception&) {}           // skip non-numeric lines
    }
    return rows;
}
