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
    // 1. If the interval is empty (i.e., keyBegin is not less than keyEnd), do nothing.
    if (!(keyBegin < keyEnd)) return;

    // 2. Locate boundaries: 'itBegin' is the first key >= keyBegin and 'itEnd' is the first key >= keyEnd.
    auto itBegin = m_map.lower_bound(keyBegin);
    auto itEnd   = m_map.lower_bound(keyEnd);

    // 3. Determine the value just before keyBegin. Use m_valBegin if there is no previous element.
    V value_before;
    if (itBegin == m_map.begin()) {
        value_before = m_valBegin;
    } else {
        value_before = std::prev(itBegin)->second;
    }

    // 4. Determine the value at keyEnd. Use m_valBegin if there is no previous value.
    V value_after;
    if (itEnd == m_map.begin()) {
        value_after = m_valBegin;
    } else {
        value_after = std::prev(itEnd)->second;
    }

    // 5. Create the new value from the provided argument.
    V newVal = std::forward<V_forward>(val);

    // 6. Erase all existing entries in [itBegin, itEnd) as they will be updated.
    m_map.erase(itBegin, itEnd);

    // 7. If the new value differs from the previous value, insert an entry at keyBegin.
    typename std::map<K,V>::iterator itInsertedBegin = m_map.end();
    if (!(newVal == value_before)) {
        itInsertedBegin = m_map.emplace(keyBegin, std::move(newVal)).first;
    }

    // 8. If the new value is different from the value after keyEnd, insert an entry at keyEnd.
    typename std::map<K,V>::iterator itInsertedEnd = m_map.end();
    if (!(newVal == value_after)) {
        itInsertedEnd = m_map.emplace(keyEnd, value_after).first;
    }

    // 9. Clean up redundant entries:
    //    a. Remove the first element if its value equals m_valBegin.
    if (!m_map.empty()) {
        auto itF = m_map.begin();
        if (itF->second == m_valBegin) m_map.erase(itF);
    }

    //    b. Remove adjacent duplicate entries near keyBegin and keyEnd.
    auto remove_if_redundant_at = [&](const K& key) {
        auto it = m_map.lower_bound(key);
        if (it == m_map.end()) return;
        // If a previous element exists and matches the current value, remove the current entry.
        if (it != m_map.begin()) {
            auto pit = std::prev(it);
            if (pit->second == it->second) {
                m_map.erase(it);
                return;
            }
        } else {
            // At the beginning: if the value equals m_valBegin, remove it.
            if (it->second == m_valBegin) {
                m_map.erase(it);
                return;
            }
        }
        // If the next element has the same value, remove that next entry.
        auto nit = std::next(it);
        if (nit != m_map.end() && nit->second == it->second) {
            m_map.erase(nit);
        }
    };

    remove_if_redundant_at(keyBegin);
    remove_if_redundant_at(keyEnd);

    // Final cleanup: if the map isn't empty and its first entry equals m_valBegin, remove it.
    if (!m_map.empty()) {
        auto itF = m_map.begin();
        if (itF->second == m_valBegin) m_map.erase(itF);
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
