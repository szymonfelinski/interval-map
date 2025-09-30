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
    // Constructor: associates the whole range of K with the given value
    template<typename V_forward>
    interval_map(V_forward&& val)
        : m_valBegin(std::forward<V_forward>(val)) {}

    // Assign the value for all keys in the interval [keyBegin, keyEnd)
    template<typename V_forward>
    void assign(K const & keyBegin, K const & keyEnd, V_forward&& val)
        requires (std::is_same<std::remove_cvref_t<V_forward>, V>::value)
    {
        if (!(keyBegin < keyEnd))
            return; // No action if the interval is empty

        // Find the first entries not less than keyBegin and keyEnd
        auto itBegin = m_map.lower_bound(keyBegin);
        auto itEnd   = m_map.lower_bound(keyEnd);

        // Determine the values immediately before keyBegin and at keyEnd
        V value_before = (itBegin == m_map.begin()) ? m_valBegin : std::prev(itBegin)->second;
        V value_after  = (itEnd == m_map.begin()) ? m_valBegin : std::prev(itEnd)->second;

        // Create the new value
        V newVal = std::forward<V_forward>(val);

        // Remove any entries in the interval
        m_map.erase(itBegin, itEnd);

        // Set a boundary at keyBegin if the new value differs from the previous value
        typename std::map<K, V>::iterator itInsertedBegin = m_map.end();
        if (!(newVal == value_before)) {
            itInsertedBegin = m_map.emplace(keyBegin, std::move(newVal)).first;
        }

        // Set a boundary at keyEnd if the new value differs from the following value
        typename std::map<K, V>::iterator itInsertedEnd = m_map.end();
        if (!(newVal == value_after)) {
            itInsertedEnd = m_map.emplace(keyEnd, value_after).first;
        }

        // Remove redundant start entry if it matches the default value
        if (!m_map.empty() && m_map.begin()->second == m_valBegin) {
            m_map.erase(m_map.begin());
        }

        // Clean up any adjacent duplicate entries near keyBegin and keyEnd
        auto tidy_at = [&](K const & key) {
            auto it = m_map.lower_bound(key);
            if (it == m_map.end())
                return;
            if (it != m_map.begin()) {
                if (std::prev(it)->second == it->second) {
                    m_map.erase(it);
                    return;
                }
            } else {
                if (it->second == m_valBegin) {
                    m_map.erase(it);
                    return;
                }
            }
            if (std::next(it) != m_map.end() && std::next(it)->second == it->second) {
                m_map.erase(std::next(it));
            }
        };

        tidy_at(keyBegin);
        tidy_at(keyEnd);

        // Final check to remove a redundant entry at the beginning
        if (!m_map.empty() && m_map.begin()->second == m_valBegin) {
            m_map.erase(m_map.begin());
        }
    }

#ifdef INTERVAL_MAP_DEBUG
    V value_begin() const noexcept { return m_valBegin; }

    std::vector<std::pair<K, V>> debug_boundaries() const {
        std::vector<std::pair<K, V>> out;
        out.reserve(m_map.size());
        for (auto const & p : m_map)
            out.emplace_back(p.first, p.second);
        return out;
    }
#endif

    // Look-up of the value associated with a key
    V const & operator[](K const & key) const {
        auto it = m_map.upper_bound(key);
        if (it == m_map.begin()) {
            return m_valBegin;
        } else {
            return (--it)->second;
        }
    }
};
