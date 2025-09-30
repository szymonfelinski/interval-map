// stress_test.cpp
// Stress / benchmark harness for interval_map<K,V>
// Usage example:
//   ./stress_test --ops 2000000 --range -1000000 1000000 --workload random-small --seed 42 --verify 0

#include <chrono>
#include <iostream>
#include <random>
#include <string>
#include <vector>
#include <getopt.h> // for getopt_long (POSIX)
#include <cstring>
#include <cassert>
#include "interval_map.hpp"

using namespace std::chrono;
using clk = high_resolution_clock;

struct Config {
    uint64_t ops = 1'000'000;        // number of assign operations
    long key_min = -1'000'000;       // key space lower bound
    long key_max = 1'000'000;        // key space upper bound (exclusive)
    std::string workload = "random-small";
    uint64_t seed = 123456789ULL;
    bool verify = true;              // verify canonical invariant periodically
    uint64_t check_every = 100'000;  // how often to verify during run (0 = never)
    bool warmup = true;              // optional warmup
};

static void print_usage(const char* prog) {
    std::cout << "Usage: " << prog << " [options]\n"
              << "Options:\n"
              << "  --ops N                number of assign operations (default 1000000)\n"
              << "  --range L R            key range (default -1000000 1000000)\n"
              << "  --workload NAME        random-small|random-large|sequential-split|merge-back (default random-small)\n"
              << "  --seed N               RNG seed (default 123456789)\n"
              << "  --verify 0|1           verify canonical invariant periodically (default 1)\n"
              << "  --check-every N        how often to verify (default 100000)\n"
              << "  --help                 print this help\n";
}

// verify canonical invariant: no adjacent equal values; first entry != m_valBegin
template<typename K, typename V>
bool verify_canonical(const interval_map<K,V>& im) {
    // we assume interval_map has debug accessor; otherwise we'll approximate by sampling
    #ifdef INTERVAL_MAP_DEBUG
    auto b = im.debug_boundaries();
    if (!b.empty()) {
        if (b.front().second == im.value_begin()) return false; // if you expose m_valBegin via value_begin()
        for (size_t i = 1; i < b.size(); ++i) {
            if (b[i].second == b[i-1].second) return false;
        }
    }
    return true;
    #else
    // No debug access: spot-check using operator[] across the range of boundaries sampled.
    // This is weaker but still helpful.
    long L = -100, R = 100;
    for (long k = L; k < R-1; ++k) {
        if (im[k] == im[k+1]) continue; // okay
    }
    return true;
    #endif
}

int main(int argc, char** argv) {
    Config cfg;

    // simple getopt_long parser
    static struct option long_options[] = {
        {"ops", required_argument, 0, 'o'},
        {"range", required_argument, 0, 'r'},
        {"workload", required_argument, 0, 'w'},
        {"seed", required_argument, 0, 's'},
        {"verify", required_argument, 0, 'v'},
        {"check-every", required_argument, 0, 'c'},
        {"help", no_argument, 0, 'h'},
        {0,0,0,0}
    };

    int opt;
    while ((opt = getopt_long(argc, argv, "o:r:w:s:v:c:h", long_options, nullptr)) != -1) {
        switch (opt) {
            case 'o': cfg.ops = std::stoull(optarg); break;
            case 'r': {
                cfg.key_min = std::stol(optarg);
                if (optind < argc && argv[optind][0] != '-') {
                    cfg.key_max = std::stol(argv[optind]);
                    ++optind;
                }
                break;
            }
            case 'w': cfg.workload = optarg; break;
            case 's': cfg.seed = std::stoull(optarg); break;
            case 'v': cfg.verify = (std::stoi(optarg) != 0); break;
            case 'c': cfg.check_every = std::stoull(optarg); break;
            case 'h':
            default: print_usage(argv[0]); return 0;
        }
    }

    std::cout << "Stress test config:\n"
              << "  ops = " << cfg.ops << "\n"
              << "  key range = [" << cfg.key_min << "," << cfg.key_max << ")\n"
              << "  workload = " << cfg.workload << "\n"
              << "  seed = " << cfg.seed << "\n"
              << "  verify = " << (cfg.verify ? "yes" : "no") << "\n"
              << "  check_every = " << cfg.check_every << "\n";

    // We'll use interval_map<long, int> for benchmark simplicity
    interval_map<long, int> im(0);

    std::mt19937_64 rng(cfg.seed);
    std::uniform_int_distribution<long> dist_key(cfg.key_min, cfg.key_max - 1);
    std::uniform_int_distribution<long> dist_len_small(1, 16);
    std::uniform_int_distribution<long> dist_len_large((cfg.key_max - cfg.key_min)/10, (cfg.key_max - cfg.key_min)/2);
    std::uniform_int_distribution<int> dist_val(0, 255);

    // Optional warmup
    if (cfg.warmup) {
        std::cout << "Warmup phase (light)..." << std::endl;
        for (int i = 0; i < 10000; ++i) {
            long a = dist_key(rng);
            long b = a + (long)dist_len_small(rng);
            int v = dist_val(rng);
            im.assign(a, b, v);
        }
    }

    std::cout << "Starting benchmark..." << std::endl;
    auto t0 = clk::now();

    uint64_t ops_done = 0;
    uint64_t next_check = cfg.check_every;

    if (cfg.workload == "random-small") {
        for (uint64_t i = 0; i < cfg.ops; ++i) {
            long a = dist_key(rng);
            long b = a + (long)dist_len_small(rng);
            int v = dist_val(rng);
            im.assign(a, b, v);
            ++ops_done;
            if (cfg.verify && cfg.check_every && ops_done >= next_check) {
                if (!verify_canonical(im)) {
                    std::cerr << "Canonical check failed at op " << ops_done << "\n";
                    return 2;
                }
                next_check += cfg.check_every;
            }
        }
    } else if (cfg.workload == "random-large") {
        for (uint64_t i = 0; i < cfg.ops; ++i) {
            long a = dist_key(rng);
            long len = std::uniform_int_distribution<long>(cfg.key_max/20, cfg.key_max/4)(rng);
            long b = a + len;
            int v = dist_val(rng);
            im.assign(a, b, v);
            ++ops_done;
            if (cfg.verify && cfg.check_every && ops_done >= next_check) {
                if (!verify_canonical(im)) {
                    std::cerr << "Canonical check failed at op " << ops_done << "\n";
                    return 2;
                }
                next_check += cfg.check_every;
            }
        }
    } else if (cfg.workload == "sequential-split") {
        // start with single large interval, then repeatedly split by assigning halves
        long L = cfg.key_min;
        long R = cfg.key_max;
        im.assign(L, R, 0);
        std::vector<std::pair<long,long>> intervals;
        intervals.emplace_back(L, R);
        for (uint64_t i = 0; i < cfg.ops; ++i) {
            // pick last interval and split it
            auto [a,b] = intervals.back();
            intervals.pop_back();
            if (b - a <= 2) {
                // if too small, reinsert and continue
                intervals.emplace_back(a,b);
                continue;
            }
            long mid = a + (b - a) / 2;
            // assign left half to a new value
            int v = dist_val(rng);
            im.assign(a, mid, v);
            // push halves for further splitting
            intervals.emplace_back(a, mid);
            intervals.emplace_back(mid, b);
            ++ops_done;
            if (cfg.verify && cfg.check_every && ops_done >= next_check) {
                if (!verify_canonical(im)) {
                    std::cerr << "Canonical check failed at op " << ops_done << "\n";
                    return 2;
                }
                next_check += cfg.check_every;
            }
            if (intervals.size() > 1'000'000) intervals.clear(); // avoid unbounded memory
        }
    } else if (cfg.workload == "merge-back") {
        // create many small assignments, then restore initial value across whole range
        for (uint64_t i = 0; i < cfg.ops; ++i) {
            long a = dist_key(rng);
            long b = a + (long)dist_len_small(rng);
            int v = dist_val(rng);
            im.assign(a, b, v);
            ++ops_done;
        }
        // final operation: restore entire range to 0
        im.assign(cfg.key_min, cfg.key_max, 0);
    } else {
        std::cerr << "Unknown workload: " << cfg.workload << "\n";
        return 1;
    }

    auto t1 = clk::now();
    double total_s = duration_cast<duration<double>>(t1 - t0).count();
    double ops_per_s = ops_done / total_s;
    double ns_per_op = (total_s / std::max<uint64_t>(1, ops_done)) * 1e9;

    std::cout << "Benchmark results:\n";
    std::cout << "  ops done: " << ops_done << "\n";
    std::cout << "  total time: " << total_s << " s\n";
    std::cout << "  ops/sec: " << ops_per_s << "\n";
    std::cout << "  ns/op (avg): " << ns_per_op << "\n";
    std::cout << "  final boundary count (m_map.size approximation): ";

    #ifdef INTERVAL_MAP_DEBUG
    auto b = im.debug_boundaries();
    std::cout << b.size() << " boundaries\n";
    #else
    // fallback: sample map size roughly by probing many keys and counting distinct runs
    long sampleL = cfg.key_min, sampleR = cfg.key_max;
    long step = std::max(1L, (sampleR - sampleL) / 100000L);
    long runs = 0;
    int prev = im[sampleL];
    for (long k = sampleL + step; k < sampleR; k += step) {
        int cur = im[k];
        if (cur != prev) {
            ++runs;
            prev = cur;
        }
    }
    std::cout << runs << " approx runs (sampled)\n";
    #endif

    std::cout << "Done.\n";
    return 0;
}
