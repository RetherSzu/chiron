# 03 — Iteration and CPU Cache (AoS vs Pointer Chasing)

Benchmark comparing sequential iteration over `std::vector<GameObject>`, ordered `std::vector<GameObject*>`, and shuffled `std::vector<GameObject*>` to measure hardware prefetcher behavior and cache misses.

```bash
xmake run graphic 03
```
