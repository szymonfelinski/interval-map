#pragma once
#include <map>
#include <type_traits>
#include <utility>

template<typename K, typename V>
class interval_map {
    friend void IntervalMapTest();
    V m_valBegin;
    std::map<K, V> m_map;

public:
    // constructor associates whole range of K with val
    template<typename V_forward>
    interval_map(V_forward&& val)
        : m_valBegin(std::forward<V_forward>(val)) {}

    // Assign value val to interval [keyBegin, keyEnd).
    template<typename V_forward>
    void assign(K const& keyBegin, K const& keyEnd, V_forward&& val)
        requires (std::is_same<std::remove_cvref_t<V_forward>, V>::value)
    {
        // empty interval -> nothing to do
        if (!(keyBegin < keyEnd)) return;

        // Find boundaries in current map
        auto itL = m_map.lower_bound(keyBegin); // first element with key >= keyBegin
        auto itR = m_map.lower_bound(keyEnd);   // first element with key >= keyEnd

        // Value that applies at keyBegin *before* modification
        V oldValAtBegin;
        if (itL != m_map.end() && itL->first == keyBegin) {
            oldValAtBegin = itL->second;
        } else if (itL == m_map.begin()) {
            oldValAtBegin = m_valBegin;
        } else {
            oldValAtBegin = std::prev(itL)->second;
        }

        // Value that applies at keyEnd *before* modification
        V oldValAtEnd;
        bool hadBoundaryAtEnd = (itR != m_map.end() && itR->first == keyEnd);
        if (hadBoundaryAtEnd) {
            oldValAtEnd = itR->second;
        } else if (itR == m_map.begin()) {
            oldValAtEnd = m_valBegin;
        } else {
            oldValAtEnd = std::prev(itR)->second;
        }

        // Make a single owned copy/move of the new value for comparisons/insertions
        V newVal = std::forward<V_forward>(val);

        // Erase all map entries with keys in [keyBegin, keyEnd)
        // (those are exactly the elements with iterator in [itL, itR) in the original map)
        m_map.erase(itL, itR);

        // Insert boundary at keyBegin if the new value differs from the value that was before keyBegin
        // (if they are equal, no explicit boundary is required)
        if (!(newVal == oldValAtBegin)) {
            m_map.emplace(keyBegin, newVal);
        }

        // Insert boundary at keyEnd if the value after the interval (oldValAtEnd)
        // differs from newVal AND there was not already a boundary at keyEnd.
        // If there was already a boundary at keyEnd it still exists (we erased only up to itR),
        // so nothing to do in that case.
        if (!hadBoundaryAtEnd && !(newVal == oldValAtEnd)) {
            m_map.emplace(keyEnd, oldValAtEnd);
        }

        // --- Cleanup to enforce canonical form ---

        // 1) If the first map entry equals m_valBegin then remove it (redundant).
        if (!m_map.empty()) {
            auto itFirst = m_map.begin();
            if (itFirst->second == m_valBegin) {
                m_map.erase(itFirst);
            }
        }

        // 2) Remove any adjacent duplicates that may have been created.
        //    We only need to check the neighborhood around keyBegin and keyEnd.
        //    (Full scan is correct but unnecessary; checking neighbors suffices.)
        auto tidy_at = [&](const K& key) {
            auto it = m_map.lower_bound(key);
            if (it == m_map.end()) return;

            // If there's a previous element and it has the same value as `it`, erase `it`.
            if (it != m_map.begin()) {
                auto pit = std::prev(it);
                if (pit->second == it->second) {
                    m_map.erase(it);
                    return;
                }
            } else {
                // it is begin(); if its value equals m_valBegin then it would already have been erased above
                // but check defensively:
                if (it->second == m_valBegin) {
                    m_map.erase(it);
                    return;
                }
            }

            // Also check if `it` has a next and the same value — then remove the next.
            auto nit = std::next(it);
            if (nit != m_map.end() && nit->second == it->second) {
                m_map.erase(nit);
            }
        };

        tidy_at(keyBegin);
        tidy_at(keyEnd);
    }

    // look-up of the value associated with key
    V const& operator[](K const& key) const {
        auto it = m_map.upper_bound(key);
        if (it == m_map.begin()) {
            return m_valBegin;
        } else {
            return (--it)->second;
        }
    }
};
