# interval-map

To build this project with Meson, run:

```sh
meson setup build
meson compile -C build
./build/interval-map
```

The `interval_map<K, V>` structure is designed to efficiently map ranges of keys (`K`) to values (`V`). It's especially useful when you have large stretches of keys that should share the same value.

Under the hood, it uses a `std::map` to keep track of where the value changes. Each entry in `interval_map<K, V>::m_map` marks the start of a new value, so every key from one marker (inclusive) up to the next (exclusive) gets the same value. There's also a member called `interval_map<K, V>::m_valBegin` that holds the value for all keys before the first marker in the map.
