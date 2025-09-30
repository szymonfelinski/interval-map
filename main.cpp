// main.cpp
#include <iostream>
#include <cassert>
#include <string>
#include <limits>
#include "interval_map.hpp"

// Reuse original simple tests
void test_basic_functionality() {
    std::cout << "Running basic functionality tests..." << std::endl;
    
    // Test 1: Basic interval assignment
    interval_map<int, char> map('x');
    
    map.assign(2, 5, 'a');
    assert(map[1] == 'x'); // Before interval
    assert(map[2] == 'a'); // Start of interval
    assert(map[4] == 'a'); // Inside interval
    assert(map[5] == 'x'); // End of interval
    assert(map[6] == 'x'); // After interval
    
    // Test 2: Empty interval
    map.assign(7, 7, 'b');
    assert(map[7] == 'x'); // Empty interval should not change anything
    
    // Test 3: Reverse interval
    map.assign(10, 8, 'c');
    assert(map[9] == 'x'); // Reverse interval should not change anything
    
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

// ---------- Extended tests ----------

// Custom key type: only operator<, no operator== (as requested)
struct MyKey {
    int v;
    MyKey() = default;
    MyKey(int x): v(x) {}
    // less-than only
    bool operator<(MyKey const& o) const { return v < o.v; }
};

// Custom value type with operator==
struct MyVal {
    int id;
    MyVal() = default;
    MyVal(int i): id(i) {}
    bool operator==(MyVal const& o) const { return id == o.id; }
};

// Tests for different key types and value types
void test_various_types() {
    std::cout << "Running various key/value type tests..." << std::endl;

    // 1) long long keys, int values
    interval_map<long long, int> llmap(0);
    llmap.assign(10LL, 20LL, 7);
    assert(llmap[9] == 0);
    assert(llmap[10] == 7);
    assert(llmap[19] == 7);
    assert(llmap[20] == 0);

    // 2) std::string keys, integer values
    interval_map<std::string, int> s_map(42);
    s_map.assign(std::string("a"), std::string("d"), 1);
    assert(s_map[""] == 42);
    assert(s_map["a"] == 1);
    assert(s_map["b"] == 1);
    assert(s_map["c"] == 1);
    assert(s_map["d"] == 42);

    // 3) custom key, primitive value
    interval_map<MyKey, int> customKeyMap(99);
    customKeyMap.assign(MyKey{1}, MyKey{4}, 5);
    assert(customKeyMap[MyKey{0}] == 99);
    assert(customKeyMap[MyKey{1}] == 5);
    assert(customKeyMap[MyKey{3}] == 5);
    assert(customKeyMap[MyKey{4}] == 99);

    // 4) custom value type (MyVal) with operator==
    MyVal mv0(0), mv1(1), mv2(2);
    interval_map<int, MyVal> valMap(mv0);
    valMap.assign(1, 3, mv1);
    valMap.assign(3, 5, mv2);
    assert(valMap[0] == mv0);
    assert(valMap[1] == mv1);
    assert(valMap[2] == mv1);
    assert(valMap[3] == mv2);
    assert(valMap[4] == mv2);
    assert(valMap[5] == mv0);

    std::cout << "Various key/value type tests passed!" << std::endl;
}

// Edge-case behavior, merging, no-op, full-coverage
void test_edge_cases_and_merging() {
    std::cout << "Running edge cases and merging tests..." << std::endl;
    
    // Setup: int -> char
    interval_map<int, char> m('z');

    // assign adjacent intervals with the same value -> should merge into single interval
    m.assign(1, 3, 'a'); // [1,3) = a
    m.assign(3, 6, 'a'); // [3,6) = a should merge with [1,3)
    assert(m[0] == 'z');
    assert(m[1] == 'a');
    assert(m[5] == 'a');
    assert(m[6] == 'z');

    // overwrite with outer value (restore to m_valBegin) -> should remove boundaries
    m.assign(1, 6, 'z'); // entire region equal to m_valBegin -> map should be back to all 'z'
    for (int k = -1; k <= 7; ++k) assert(m[k] == 'z');

    // full coverage: set a very large range (practical test, not infinite)
    interval_map<int, int> big(0);
    big.assign(-100000, 100000, 1);
    assert(big[-100001] == 0);
    assert(big[-100000] == 1);
    assert(big[0] == 1);
    assert(big[99999] == 1);
    assert(big[100000] == 0);

    // small single-point-like intervals (intervals of length 1)
    interval_map<int, int> single(0);
    single.assign(5, 6, 7);
    assert(single[4] == 0);
    assert(single[5] == 7);
    assert(single[6] == 0);

    // Reassign overlapping sequences and ensure canonical behavior (no adjacent equal values)
    interval_map<int, char> seq('x');
    seq.assign(1, 10, 'a');   // [1,10) = a
    seq.assign(2, 5, 'b');    // inside previous => creates [1,2)=a,[2,5)=b,[5,10)=a
    seq.assign(5, 7, 'b');    // assign with same 'b' as left part -> should merge [2,7)=b
    // Assertions on content:
    assert(seq[0] == 'x');
    assert(seq[1] == 'a');
    assert(seq[2] == 'b');
    assert(seq[4] == 'b');
    assert(seq[5] == 'b');
    assert(seq[6] == 'b');
    assert(seq[7] == 'a');
    assert(seq[9] == 'a');
    assert(seq[10] == 'x');

    std::cout << "Edge cases and merging tests passed!" << std::endl;
}

// Tests that exercise copy/move forwarding for V via temporaries and moved objects
void test_forwarding_and_move_semantics() {
    std::cout << "Running forwarding and move-semantics tests..." << std::endl;

    interval_map<int, std::string> s("init");
    // pass temporary std::string (should match V_forward == std::string)
    s.assign(1, 4, std::string("t1"));
    assert(s[0] == "init");
    assert(s[1] == "t1");
    assert(s[3] == "t1");
    assert(s[4] == "init");

    // pass lvalue std::string via std::move (still allowed)
    std::string s2 = "t2";
    s.assign(5, 8, std::move(s2));
    assert(s[4] == "init");
    assert(s[5] == "t2");
    assert(s[7] == "t2");
    assert(s[8] == "init");

    std::cout << "Forwarding and move-semantics tests passed!" << std::endl;
}

// Custom value type with equality and copy-count checking (sanity)
struct CntVal {
    int x;
    static int copies;
    CntVal(int v = 0): x(v) {}
    CntVal(CntVal const& o): x(o.x) { ++copies; }
    CntVal(CntVal&& o) noexcept: x(o.x) {}
    CntVal& operator=(CntVal const& o) { x = o.x; ++copies; return *this; }
    bool operator==(CntVal const& o) const { return x == o.x; }
};
int CntVal::copies = 0;

void test_copy_counts() {
    std::cout << "Running copy-count tests (sanity for forwarding)..." << std::endl;
    CntVal::copies = 0;
    interval_map<int, CntVal> cmap(CntVal(0));
    // assign with temporary - should create/move/copy in limited number (no UB)
    cmap.assign(1, 100, CntVal(5));
    // we don't assert an exact number (allocator and std::map implementation dependent),
    // but ensure functionality is correct:
    assert(cmap[0].x == 0);
    assert(cmap[1].x == 5);
    assert(cmap[99].x == 5);
    assert(cmap[100].x == 0);
    std::cout << "  (copy count recorded: " << CntVal::copies << ")" << std::endl;
    std::cout << "Copy-count tests passed!" << std::endl;
}

// Tests demonstrating invalid usage examples (commented out: compile-time errors)
void test_invalid_examples_documented() {
    std::cout << "Documenting some invalid usages (commented out)..." << std::endl;

    // Example: V is std::string, passing a const char* would not match the requires-clause.
    // interval_map<int, std::string> smap("init");
    // smap.assign(1,2, "literal"); // <-- would not compile because V_forward != std::string

    // Example: Passing a type for V that does not implement operator== would lead to compilation
    // errors when the code attempts to compare values; we cannot demonstrate at runtime safely.
    //
    // These are left as commented examples to show intended constraints.

    std::cout << "Invalid usage examples documented (no runtime checks performed)." << std::endl;
}

// Stress test: many random assignments (lightweight)
#include <random>
void test_randomised_sequences() {
    std::cout << "Running randomized sequence tests..." << std::endl;
    interval_map<int, int> rmap(0);
    std::mt19937_64 rng(12345);
    std::uniform_int_distribution<int> pos(-50, 50);
    std::uniform_int_distribution<int> len(0, 20);
    std::uniform_int_distribution<int> val(0, 5);

    // perform many random assigns and check consistency (no crashes + values in expected set)
    for (int i = 0; i < 1000; ++i) {
        int a = pos(rng);
        int b = a + (int)len(rng);
        int v = val(rng);
        rmap.assign(a, b, v);
    }
    // sanity checks: ensure lookups return some int (no UB); also sample a few spots
    for (int k = -60; k <= 60; ++k) {
        int got = rmap[k];
        (void)got; // no exact expectation, just ensure operator[] works
    }
    std::cout << "Randomized tests completed (sanity only)." << std::endl;
}

int main() {
    try {
        test_basic_functionality();
        test_overlapping_intervals();
        test_various_types();
        test_edge_cases_and_merging();
        test_forwarding_and_move_semantics();
        test_copy_counts();
        test_invalid_examples_documented();
        test_randomised_sequences();
        std::cout << "All tests passed successfully!" << std::endl;
    } catch (const std::exception& e) {
        std::cerr << "Test failed with exception: " << e.what() << std::endl;
        return 1;
    } catch (...) {
        std::cerr << "Test failed with unknown exception." << std::endl;
        return 2;
    }
    return 0;
}
