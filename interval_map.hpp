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

        // helper: equality for K using only operator<
        auto key_equal = [](K const& a, K const& b) -> bool {
            return !(a < b) && !(b < a);
        };

        // locate boundaries
        auto itL = m_map.lower_bound(keyBegin); // first element with key >= keyBegin
        auto itR = m_map.lower_bound(keyEnd);   // first element with key >= keyEnd

        // value applying at keyBegin *before* modification
        V oldValAtBegin;
        if (itL != m_map.end() && key_equal(itL->first, keyBegin)) {
            oldValAtBegin = itL->second;
        } else if (itL == m_map.begin()) {
            oldValAtBegin = m_valBegin;
        } else {
            oldValAtBegin = std::prev(itL)->second;
        }

        // value applying at keyEnd *before* modification
        V oldValAtEnd;
        bool hadBoundaryAtEnd = (itR != m_map.end() && key_equal(itR->first, keyEnd));
        if (hadBoundaryAtEnd) {
            oldValAtEnd = itR->second;
        } else if (itR == m_map.begin()) {
            oldValAtEnd = m_valBegin;
        } else {
            oldValAtEnd = std::prev(itR)->second;
        }

        // materialize the new value once (from forwarded arg)
        V newVal = std::forward<V_forward>(val);

        // erase interior [itL, itR)
        m_map.erase(itL, itR);

        // insert boundary at keyBegin if needed
        if (!(newVal == oldValAtBegin)) {
            m_map.emplace(keyBegin, newVal);
        }

        // insert boundary at keyEnd if needed (and if there wasn't one already)
        if (!hadBoundaryAtEnd && !(newVal == oldValAtEnd)) {
            m_map.emplace(keyEnd, oldValAtEnd);
        }

        // --- cleanup to preserve canonical representation ---

        // 1) If first entry equals m_valBegin, it's redundant -> remove it.
        if (!m_map.empty()) {
            auto itFirst = m_map.begin();
            if (itFirst->second == m_valBegin) m_map.erase(itFirst);
        }

        // 2) Remove possible adjacent duplicates near keyBegin and keyEnd.
        auto tidy_at = [&](K const& key) {
            auto it = m_map.lower_bound(key);
            if (it == m_map.end()) return;

            // If previous exists and has same value, drop current
            if (it != m_map.begin()) {
                auto pit = std::prev(it);
                if (pit->second == it->second) {
                    m_map.erase(it);
                    return;
                }
            } else {
                // if begin() equals m_valBegin we already removed it above, but check defensively
                if (it->second == m_valBegin) {
                    m_map.erase(it);
                    return;
                }
            }

            // If next exists and has same value, drop next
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
