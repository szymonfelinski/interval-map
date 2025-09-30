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
	void assign( K const& keyBegin, K const& keyEnd, V_forward&& val )
		requires (std::is_same<std::remove_cvref_t<V_forward>, V>::value)
    {
        if (!(keyBegin < keyEnd)) return; // interval is empty

        auto key_equal = [](K const& a, K const& b) -> bool {
            return !(a < b) && !(b < a);
        };

        // Locate the first interval that might be affected by keyBegin.
        auto itL = m_map.lower_bound(keyBegin);

        // Determine the value immediately before keyBegin.
        V value_before = (itL == m_map.begin()) ? m_valBegin : std::prev(itL)->second;

        // Find the boundary for keyEnd.
        auto itR = itL;
        while (itR != m_map.end() && itR->first < keyEnd) ++itR;

        // Get the value just before keyEnd.
        V value_after = (itR == m_map.begin()) ? m_valBegin : std::prev(itR)->second;

        // Capture the new value to assign.
        V newVal = std::forward<V_forward>(val);

        // Erase entries in the range [keyBegin, keyEnd).
        m_map.erase(itL, itR);

        // The insertion point is at keyEnd.
        auto hint = m_map.lower_bound(keyEnd);

        // Insert a boundary at keyBegin if it marks a change.
        if (!(newVal == value_before))
            m_map.emplace_hint(hint, keyBegin, std::move(newVal));

        // Insert a boundary at keyEnd if needed and the interval is not empty.
        if (!(newVal == value_after) && !key_equal(keyBegin, keyEnd))
            m_map.emplace_hint(hint, keyEnd, value_after);

        // Clean up any neighboring intervals with duplicate values.
        auto tidy = [&](const K& key) {
            auto it = m_map.lower_bound(key);
            if (it == m_map.end()) return;
            if (it != m_map.begin()) {
                auto pit = std::prev(it);
                if (pit->second == it->second) m_map.erase(it);
            }
        };

        tidy(keyBegin);
        tidy(keyEnd);

        // Remove the first entry if it duplicates the initial value.
        if (!m_map.empty()) {
            auto itFirst = m_map.begin();
            if (itFirst->second == m_valBegin) m_map.erase(itFirst);
        }
    }

    #ifdef INTERVAL_MAP_DEBUG
    std::vector<std::pair<K,V>> debug_boundaries() const {
        std::vector<std::pair<K,V>> out;
        out.reserve(m_map.size());
        for (auto const& p : m_map) out.emplace_back(p.first, p.second);
        return out;
    }
    #endif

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
