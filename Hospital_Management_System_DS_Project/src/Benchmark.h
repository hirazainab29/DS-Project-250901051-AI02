#pragma once
#include <algorithm>
#include <chrono>
#include <fstream>
#include <iostream>
#include <memory>
#include <random>
#include "ArrayStore.h"
#include "LinkedQueueStore.h"
#include "HashStore.h"
#include "Hospital.h"
#include "Loader.h"

inline PatientStore* makeStore(int type) {
    if (type == 1) return new ArrayStore();
    if (type == 2) return new LinkedQueueStore();
    return new HashStore();
}

template <class F> double timeMs(F work) {
    auto start = std::chrono::steady_clock::now();
    work();
    return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count();
}

inline void runBenchmark(const std::vector<Patient>& all, const std::string& out,
                         size_t onlyN = 0, int onlyType = 0) {
    const int TRIALS = 3, OPS = 1000, MIXED = 10000, KINDS = 8;
    const char* opName[KINDS] = {"build", "search", "insert", "update", "delete", "schedule", "mixed", "undo"};
    // onlyN / onlyType run one part of the test and ADD it to the CSV.
    bool fresh_file = (onlyN == 0 || onlyN == 10000) && onlyType <= 1;
    std::ofstream csv(out, fresh_file ? std::ios::trunc : std::ios::app);
    if (fresh_file) csv << "structure,n,operation,ops,median_ms,avg_us,memory_mb,peak_mb,checksum\n";

    for (size_t n : {10000u, 25000u, 50000u, 100000u}) {
        if (n > all.size()) break;
        if (onlyN && n != onlyN) continue;
        // The workload is created ONCE per n, so every structure gets identical input.
        std::mt19937 rng(42);
        std::vector<int> ids;
        for (size_t i = 0; i < n; i++) ids.push_back(all[i].id);
        std::shuffle(ids.begin(), ids.end(), rng);
        std::vector<Patient> fresh, changed;
        for (int i = 0; i < MIXED; i++) {
            Patient p = all[rng() % n];
            p.id = 1000000 + i;                       // new unique ID
            p.arrival = all[n - 1].arrival + i + 1;   // newest arrival
            fresh.push_back(p);
        }
        for (int i = 0; i < OPS; i++) {
            Patient p = all[rng() % n];
            p.severity = 1 + rng() % 5;
            changed.push_back(p);
        }
        std::vector<unsigned> dice;
        for (int i = 0; i < MIXED; i++) dice.push_back(rng());

        for (int type = 1; type <= 3; type++) {
            if (onlyType && type != onlyType) continue;
            std::vector<double> times[KINDS];
            double memory = 0, peak = 0;
            unsigned long long sum = 0;
            std::string label;
            int trials = n >= 100000 ? 1 : TRIALS;   // 100k is slow for the linked list
            for (int t = 0; t < trials; t++) {
                sum = 0;
                Patient x;
                {
                    size_t before = liveBytes;
                    peakBytes = liveBytes;
                    std::unique_ptr<PatientStore> s(makeStore(type));
                    label = s->name();
                    times[0].push_back(timeMs([&] { for (size_t i = 0; i < n; i++) s->insert(all[i]); }));
                    memory = (liveBytes - before) / 1048576.0;
                    peak = (peakBytes - before) / 1048576.0;
                    times[1].push_back(timeMs([&] { for (int i = 0; i < OPS; i++) { Patient* p = s->find(ids[i]); if (p) sum += p->id; } }));
                    times[2].push_back(timeMs([&] { for (int i = 0; i < OPS; i++) s->insert(fresh[i]); }));
                    times[3].push_back(timeMs([&] { for (int i = 0; i < OPS; i++) sum += s->update(changed[i]); }));
                    times[4].push_back(timeMs([&] { for (int i = 0; i < OPS; i++) if (s->remove(ids[OPS + i], x)) sum += x.id; }));
                    times[5].push_back(timeMs([&] { for (int i = 0; i < OPS; i++) if (s->popHighest(x)) sum = sum * 31 + x.id; }));
                }
                std::unique_ptr<PatientStore> s(makeStore(type));
                for (size_t i = 0; i < n; i++) s->insert(all[i]);
                Hospital h(*s);
                int changes = 0;
                times[6].push_back(timeMs([&] {
                    for (int i = 0; i < MIXED; i++) {
                        unsigned kind = dice[i] % 100;
                        int id = ids[dice[i] % n];
                        if (kind < 40) { Patient* p = s->find(id); if (p) sum += p->id; }
                        else if (kind < 60) changes += h.add(fresh[i]);
                        else if (kind < 75) {
                            Patient* p = s->find(id);
                            if (p) { Patient q = *p; q.severity = 1 + dice[i] % 5; changes += h.change(q); }
                        }
                        else if (kind < 85) changes += h.erase(id);
                        else if (h.treatNext(x)) { changes++; sum = sum * 31 + x.id; }
                    }
                }));
                int undos = std::min(changes, OPS);
                times[7].push_back(timeMs([&] { for (int i = 0; i < undos; i++) h.undo(); }));
                sum += s->size();
            }
            for (int k = 0; k < KINDS; k++) {
                std::sort(times[k].begin(), times[k].end());
                double ms = times[k][trials / 2];
                size_t ops = k == 0 ? n : (k == 6 ? MIXED : OPS);
                csv << label << ',' << n << ',' << opName[k] << ',' << ops << ',' << ms << ','
                    << ms * 1000 / ops << ',' << memory << ',' << peak << ',' << sum << '\n';
            }
            csv.flush();
            std::cout << "done: " << label << "  N=" << n << "  checksum=" << sum << std::endl;
        }
    }
    std::cout << "Results saved to " << out << std::endl;
}
