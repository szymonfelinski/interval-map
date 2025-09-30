#include <iostream>
#include <cassert>
#include <string>
#include "interval_map.hpp"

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

int main() {
    try {
        test_basic_functionality();
        test_overlapping_intervals();
        
        std::cout << "All tests passed successfully!" << std::endl;
    } catch (const std::exception& e) {
        std::cerr << "Test failed with exception: " << e.what() << std::endl;
        return 1;
    }
    return 0;
}
