// Benchmark harness: same data, same operations, same order for every structure.
#pragma once
#include "structures.hpp"
#include <chrono>
#include <cstdio>
#include <string>
#include <random>
#include <algorithm>
#include <vector>

inline Weapon makeWeapon(int i) {
    static const char* names[] = {"IronSword","ShadowBlade","FireAxe","IceDagger","WarHammer",
        "LongBow","StormSpear","SilverMace","MagicWand","DragonShield","CrystalSword",
        "DarkScythe","RuneAxe","PhoenixSpear","TitanHammer","VenomBlade"};
    static const char* cats[] = {"Sword","Axe","Bow","Dagger","Spear","Staff","Shield","Armor","Potion"};
    Weapon w;
    w.id = 100000 + i;
    w.name = names[(i - 1) % 16] + std::to_string(i);
    w.category = cats[(i - 1) % 9];
    w.damage = 10 + (i * 17) % 191;
    w.price = 50 + (i * 37) % 4951;
    w.level = 1 + i % 60;
    w.quantity = 1 + i % 25;
    return w;
}

struct Result {
    const char* structure;
    int n;
    double buildMs, searchMs, mixedMs, peakMB;
    long hits;                           // must match across structures
};

struct Op { int type, id; };             // 0 search, 1 insert, 2 delete

inline double msSince(std::chrono::steady_clock::time_point t) {
    return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t).count();
}

// The list is bulk loaded with append(): a checked insert would make loading O(n^2).
inline void load(LinkedList& s, const Weapon& w) { s.append(w); }
template <class S> void load(S& s, const Weapon& w) { s.insert(w); }

template <class S>
Result runOne(const char* label, const std::vector<Weapon>& data,
              const std::vector<int>& searches, const std::vector<Op>& mixed) {
    Result r{label, static_cast<int>(data.size()), 0, 0, 0, 0, 0};
    std::size_t before = mem::live;
    mem::peak = mem::live;
    auto t = std::chrono::steady_clock::now();
    S s;
    for (const Weapon& w : data) load(s, w);
    r.buildMs = msSince(t);
    r.peakMB = (mem::peak - before) / 1048576.0;

    t = std::chrono::steady_clock::now();
    for (int id : searches) r.hits += s.find(id) != nullptr;
    r.searchMs = msSince(t);

    Weapon fresh = makeWeapon(1);
    t = std::chrono::steady_clock::now();
    for (const Op& op : mixed) {
        if (op.type == 0) r.hits += s.find(op.id) != nullptr;
        else if (op.type == 1) { fresh.id = op.id; r.hits += s.insert(fresh); }
        else r.hits += s.erase(op.id);
    }
    r.mixedMs = msSince(t);
    return r;
}

inline std::vector<Result> runBenchmarks(const char* csvPath) {
    std::vector<Result> results;
    for (int n : {10000, 25000, 50000, 100000}) {
        std::mt19937 rng(42);            // fixed seed = repeatable
        std::vector<Weapon> data;
        for (int i = 1; i <= n; ++i) data.push_back(makeWeapon(i));
        std::shuffle(data.begin(), data.end(), rng);
        std::uniform_int_distribution<int> pick(100001, 100000 + n + n / 4);  // about 80% hits
        std::vector<int> searches;
        for (int i = 0; i < 10000; ++i) searches.push_back(pick(rng));
        std::vector<Op> mixed;           // 60% search, 20% insert, 20% delete
        for (int i = 0; i < 10000; ++i) {
            int roll = rng() % 10;
            mixed.push_back({roll < 6 ? 0 : roll < 8 ? 1 : 2, pick(rng)});
        }
        results.push_back(runOne<LinkedList>("LinkedList", data, searches, mixed));
        results.push_back(runOne<AVLTree>("AVLTree", data, searches, mixed));
        results.push_back(runOne<HashTable>("HashTable", data, searches, mixed));
    }
    if (FILE* f = std::fopen(csvPath, "w")) {
        std::fprintf(f, "structure,n,build_ms,search10k_ms,mixed10k_ms,peak_mb,checksum\n");
        for (const Result& r : results)
            std::fprintf(f, "%s,%d,%.3f,%.3f,%.3f,%.2f,%ld\n", r.structure, r.n,
                         r.buildMs, r.searchMs, r.mixedMs, r.peakMB, r.hits);
        std::fclose(f);
    }
    return results;
}
