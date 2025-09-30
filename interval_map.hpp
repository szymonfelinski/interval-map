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
        // do nothing for empty interval
        if (!(keyBegin < keyEnd)) return;

        // helper: equality for K using only operator<
        auto key_equal = [](K const& a, K const& b) -> bool {
            return !(a < b) && !(b < a);
        };

        // find boundaries before making changes
        auto itL = m_map.lower_bound(keyBegin); // first element with key >= keyBegin
        auto itR = m_map.lower_bound(keyEnd);   // first element with key >= keyEnd

        // value just before keyBegin
        V value_before;
        if (itL == m_map.begin()) {
            value_before = m_valBegin;
        } else {
            value_before = std::prev(itL)->second;
        }

        // value at keyEnd (after the interval)
        bool hadBoundaryAtEnd = (itR != m_map.end() && key_equal(itR->first, keyEnd));
        V value_after;
        if (hadBoundaryAtEnd) {
            value_after = itR->second;
        } else if (itR == m_map.begin()) {
            value_after = m_valBegin;
        } else {
            value_after = std::prev(itR)->second;
        }

        V newVal = std::forward<V_forward>(val);

        // remove entries inside [itL, itR)
        m_map.erase(itL, itR);

        // insert boundary at keyBegin if needed
        if (!(newVal == value_before)) {
            m_map.emplace(keyBegin, newVal);
        }

        // insert boundary at keyEnd if needed
        if (!(newVal == value_after)) {
            if (!hadBoundaryAtEnd) m_map.emplace(keyEnd, value_after);
        }

        // remove first entry if it matches m_valBegin
        if (!m_map.empty()) {
            auto itFirst = m_map.begin();
            if (itFirst->second == m_valBegin) m_map.erase(itFirst);
        }

        // remove adjacent duplicates
        if (!m_map.empty()) {
            auto prev = m_map.begin();
            auto it = std::next(prev);
            while (it != m_map.end()) {
                if (it->second == prev->second) {
                    it = m_map.erase(it);
                } else {
                    prev = it;
                    ++it;
                }
            }
        }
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
