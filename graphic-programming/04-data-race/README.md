# 04 — Concurrency: Data Race, Mutex, and Atomics

Three variants demonstrating a concurrent counter increment:

- `race.cpp`: unprotected `volatile int` counter (data race under TSAN).
- `mutex.cpp`: synchronized with `std::mutex`.
- `atomic.cpp`: synchronized with `std::atomic<int>`.

```bash
xmake run graphic 04 race
xmake run graphic 04 mutex
xmake run graphic 04 atomic
```
