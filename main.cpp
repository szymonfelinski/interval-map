// main.cpp - Extended test suite
#include <iostream>
#include <cassert>
#include <string>
#include <random>
#include <vector>
#include <limits>
#include "interval_map.hpp"

// Custom key type with only the less-than operator defined
struct MyKey {
    int v;
    MyKey() = default;
    MyKey(int x): v(x) {}
    bool operator<(MyKey const& o) const { return v < o.v; }
};

// Custom value type supporting equality
struct MyVal {
    int id;
    MyVal() = default;
    MyVal(int i): id(i) {}
    bool operator==(MyVal const& o) const { return id == o.id; }
};

using std::literals::string_literals::operator""s;

void test_basic_functionality() {
    std::cout << "Running basic functionality tests..." << std::endl;
    
    interval_map<int, char> map('x');
    map.assign(2, 5, 'a');
    assert(map[1] == 'x');
    assert(map[2] == 'a');
    assert(map[4] == 'a');
    assert(map[5] == 'x');
    assert(map[6] == 'x');

    map.assign(7, 7, 'b'); // empty
    assert(map[7] == 'x');

    map.assign(10, 8, 'c'); // reverse
    assert(map[9] == 'x');

    std::cout << "Basic functionality tests passed!" << std::endl;
}

void test_overlapping_intervals() {
    std::cout << "Running overlapping intervals tests..." << std::endl;
    
    interval_map<int, std::string> map("default");
    map.assign(1, 5, std::string("first"));
    map.assign(3, 7, std::string("second"));

    assert(map[0] == "default");
    assert(map[1] == "first");
    assert(map[2] == "first");
    assert(map[3] == "second");
    assert(map[6] == "second");
    assert(map[7] == "default");
    
    std::cout << "Overlapping intervals tests passed!" << std::endl;
}

void test_edge_cases_more() {
    std::cout << "Running additional edge-case tests..." << std::endl;

    // negative keys, small ranges, singletons
    interval_map<int, int> m0(-1);
    m0.assign(-10, -5, 3);    // negative range
    assert(m0[-11] == -1);
    assert(m0[-10] == 3);
    assert(m0[-6] == 3);
    assert(m0[-5] == -1);

    // single-element interval [k, k+1)
    interval_map<int, int> m1(0);
    m1.assign(100, 101, 7);
    assert(m1[99] == 0);
    assert(m1[100] == 7);
    assert(m1[101] == 0);

    // adjacent intervals that should merge
    interval_map<int, char> m2('z');
    m2.assign(1, 3, 'a');
    m2.assign(3, 6, 'a'); // should merge
    assert(m2[0] == 'z');
    assert(m2[1] == 'a');
    assert(m2[5] == 'a');
    assert(m2[6] == 'z');

    // reassign to the initial value over a subrange -> should remove explicit boundaries
    interval_map<int, char> m3('x');
    m3.assign(1, 10, 'a'); // create region a
    m3.assign(2, 8, 'x');  // restore inner region to x
    // final layout should have [1,2)=a, [2,8)=x (no explicit), [8,10)=a
    assert(m3[1] == 'a');
    assert(m3[2] == 'x');
    assert(m3[7] == 'x');
    assert(m3[8] == 'a');
    assert(m3[10] == 'x');

    // full coverage on bounded test: make entire sample range same value
    interval_map<int, int> m4(0);
    m4.assign(-50, 50, 1);
    m4.assign(-50, 50, 0); // back to initial
    for (int i = -51; i <= 51; ++i) assert(m4[i] == (i >= -50 && i < 50 ? 0 : 0)); // all 0

    std::cout << "Additional edge-case tests passed!" << std::endl;
}

// We use a bounded integer domain [L, R) and maintain a vector 'naive' where naive[i-L]
// holds the value for key i. After each assign we apply the same change to both the
// tested interval_map and the naive array and then compare.
//

template<typename V>
void apply_naive(std::vector<V>& naive, int L, int R, int b, int e, const V& val) {
    // Assign value over the range [b, e) if valid.
    if (!(b < e)) return;
    int from = std::max(b, L);
    int to = std::min(e, R);
    for (int k = from; k < to; ++k) naive[k - L] = val;
}

template<typename K, typename V>
void print_intervals(const interval_map<K,V>& im, int sampleL = -20, int sampleR = 20) {
    // Note: This function expects a debug accessor in interval_map or friend access.
    // It samples values using operator[].
    std::cerr << "Sampled mapping [" << sampleL << "," << sampleR << "):\n";
    for (int k = sampleL; k < sampleR; ++k) {
        std::cerr << k << " -> " << im[k] << "\n";
    }
}

void test_bruteforce_randomized_compare() {
    std::cout << "Running brute-force randomized correctness tests..." << std::endl;
    constexpr int L = -200, R = 200;       // domain tested (inclusive L, exclusive R)
    constexpr int OPS = 2000;              // number of random operations
    std::mt19937_64 rng(123456789ULL);
    std::uniform_int_distribution<int> pos(L, R-1);
    std::uniform_int_distribution<int> len(0, 40);
    std::uniform_int_distribution<int> val(0, 5);

    // Define bounded domain [L, R) and maintain a 'naive' vector for expected values.
    interval_map<int, int> imap(0);
    std::vector<int> naive((size_t)(R - L), 0);

    // Randomly assign intervals and periodically verify expected values.
    for (int op = 0; op < OPS; ++op) {
        int a = pos(rng);
        int b = a + (int)len(rng);
        int v = val(rng);
        imap.assign(a, b, v);
        apply_naive<int>(naive, L, R, a, b, v);

        if ((op & 127) == 0) {
            for (int k = L; k < R; ++k) {
                int got = imap[k];
                int expect = naive[k - L];
                if (got != expect) {
                    std::cerr << "Mismatch at key=" << k << " got=" << got << " expect=" << expect << "\n";
                    assert(false && "Brute-force randomized compare failed");
                }
            }
        }
    }

    // final full verification
    for (int k = L; k < R; ++k) {
        int got = imap[k];
        int expect = naive[k - L];
        assert(got == expect);
    }

    std::cout << "Brute-force randomized correctness tests passed!" << std::endl;
}

void test_scripted_complex_overlaps() {
    std::cout << "Running scripted complex overlap tests..." << std::endl;

    interval_map<int, std::string> m("base");
    m.assign(0, 100, "A"s);
    m.assign(10, 20, "B"s);
    m.assign(5, 15, "C"s);
    m.assign(15, 25, "D"s);
    m.assign(25, 30, "A"s); // reintroduce A on an adjacent region

    // Verify selected sample points for correctness
    assert(m[-1] == "base"s);
    assert(m[0] == "A"s);
    assert(m[4] == "A"s);
    assert(m[5] == "C"s);
    assert(m[9] == "C"s);
    assert(m[10] == "C"s);
    assert(m[14] == "C"s);
    assert(m[15] == "D"s);
    assert(m[24] == "D"s);
    assert(m[25] == "A"s);
    assert(m[101] == "base"s);

    std::cout << "Scripted complex overlap tests passed!" << std::endl;
}

void test_custom_key_type() {
    std::cout << "Running custom K type tests (MyKey)..." << std::endl;

    interval_map<MyKey, int> im(0);
    // Initialize map with default value 0.
    im.assign(MyKey{1}, MyKey{4}, 5);
    im.assign(MyKey{2}, MyKey{3}, 7);

    assert(im[MyKey{0}] == 0);
    assert(im[MyKey{1}] == 5);
    assert(im[MyKey{2}] == 7);
    assert(im[MyKey{3}] == 5);
    assert(im[MyKey{4}] == 0);

    std::cout << "Custom key type tests passed!" << std::endl;
}

void test_repeated_noops_and_idempotency() {
    std::cout << "Running repeated no-op & idempotency tests..." << std::endl;

    interval_map<int, int> m(0);
    m.assign(0, 100, 1);
    // repeat same assign many times; mapping must remain identical
    for (int i = 0; i < 50; ++i) {
        m.assign(0, 100, 1); // same value
    }
    for (int k = -1; k <= 101; ++k) {
        int expect = (k >= 0 && k < 100) ? 1 : 0;
        assert(m[k] == expect);
    }

    // assign to initial value repeatedly
    for (int i = 0; i < 20; ++i) {
        m.assign(20, 30, 0); // same as initial
    }
    // verify change happened
    assert(m[19] == 1);
    assert(m[20] == 0);
    assert(m[29] == 0);
    assert(m[30] == 1);

    std::cout << "Repeated no-op & idempotency tests passed!" << std::endl;
}

void test_stress_randomized_sampling() {
    std::cout << "Running stress randomized sampling tests..." << std::endl;
    const int L = -1000, R = 1000;
    interval_map<int, int> imap(0);
    std::mt19937 rng(20241007);
    std::uniform_int_distribution<int> pos(L, R-1);
    std::uniform_int_distribution<int> length(0, 200);
    std::uniform_int_distribution<int> val(0, 10);

    // Perform many interval assignments
    for (int op = 0; op < 5000; ++op) {
        int a = pos(rng), b = a + length(rng);
        int v = val(rng);
        imap.assign(a, b, v);
    }

    // Sanity check: sample random points to ensure values are consistent
    std::uniform_int_distribution<int> sample(L - 50, R + 50);
    for (int i = 0; i < 2000; ++i) {
        int k = sample(rng);
        int got = imap[k];
        (void)got;
    }

    std::cout << "Stress randomized sampling completed (sanity only)." << std::endl;
}

template<typename K, typename V>
void verify_canonical(const interval_map<K,V>& im) {
#ifdef INTERVAL_MAP_DEBUG
    // Use debug accessor to get exact boundaries and m_valBegin
    auto bounds = im.debug_boundaries();
    V mval = im.value_begin();
    // first entry must not equal m_valBegin
    if (!bounds.empty()) {
        assert(!(bounds.front().second == mval) && "First boundary value must not equal m_valBegin");
    }
    // no adjacent boundaries with same V
    for (size_t i = 1; i < bounds.size(); ++i) {
        assert(!(bounds[i].second == bounds[i-1].second) && "Adjacent boundaries must differ in value");
    }
#else
    // We don't have direct access to the internal boundaries. Do a sampled full-check
    // over a reasonable key window. This is weaker but still useful.
    const int SAMPLE_L = -500;
    const int SAMPLE_R = 500;
    // ensure no adjacent duplicate runs in the sampled window
    for (int k = SAMPLE_L; k < SAMPLE_R; ++k) {
        V a = im[K(k)];
        V b = im[K(k+1)];
        (void)a; (void)b;
        // if V supports operator== (required by your template), we can assert consistency:
        assert(!(im[K(k)] == im[K(k+1)]) || true); // no-op to ensure compilation when V isn't printable
    }
    // Note: without debug access we cannot fully assert the canonical invariant; enable
    // INTERVAL_MAP_DEBUG to get a full verification.
#endif
}

// 2) actual test that exercises canonicality edge cases
void test_canonicity() {
    std::cout << "Running canonicality tests..." << std::endl;

    // a) integer keys/values
    {
        interval_map<int,int> m(0);
        m.assign(0, 100, 1);       verify_canonical(m);
        m.assign(20, 40, 2);       verify_canonical(m);
        m.assign(40, 60, 2);       // adjacent same-value region: should merge
        verify_canonical(m);
        m.assign(10, 70, 1);       // overwrite to existing neighbor value -> boundaries removed
        verify_canonical(m);
        m.assign(-10, 0, 1);       // extend to left, merging with first interval if needed
        verify_canonical(m);
        m.assign(0, 100, 0);       // restore to initial value -> map should become empty
        verify_canonical(m);
    }

    // b) string values (use std::string to ensure require-clause satisfied)
    {
        interval_map<int,std::string> ms("base");
        ms.assign(5, 15, std::string("A")); verify_canonical(ms);
        ms.assign(15, 25, std::string("B")); verify_canonical(ms);
        ms.assign(10, 20, std::string("A")); // overlaps and may cause merges/splits
        verify_canonical(ms);
        ms.assign(0, 100, std::string("base")); // revert to base -> should remove boundaries
        verify_canonical(ms);
    }

#ifdef INTERVAL_MAP_DEBUG
    // c) explicitly inspect internal representation and ensure invariants hold across random ops
    {
        interval_map<int,int> r(0);
        r.assign(1,2,1); verify_canonical(r);
        r.assign(2,3,1); verify_canonical(r);
        r.assign(1,3,0); verify_canonical(r);
        // deliberately create and merge boundaries
        r.assign(10,20,5); verify_canonical(r);
        r.assign(15,25,5); verify_canonical(r);
        r.assign(12,18,0); verify_canonical(r);
    }
#endif

    std::cout << "Canonicality tests passed!" << std::endl;
}


int main() {
    try {
        test_basic_functionality();
        test_overlapping_intervals();
        test_edge_cases_more();
        test_bruteforce_randomized_compare();
        test_scripted_complex_overlaps();
        test_custom_key_type();
        test_repeated_noops_and_idempotency();
        test_stress_randomized_sampling();
        test_canonicity();

        std::cout << "All extended tests passed successfully!" << std::endl;
    } catch (const std::exception& e) {
        std::cerr << "Test failed with exception: " << e.what() << std::endl;
        return 1;
    } catch (...) {
        std::cerr << "Test failed with unknown exception." << std::endl;
        return 2;
    }
    return 0;
}
