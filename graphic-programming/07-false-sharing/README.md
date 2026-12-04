# 07 — False Sharing (Unpadded vs Padded Cache Lines)

Benchmark comparing 1 vs 4 threads incrementing adjacent `std::atomic<int>` counters (`unpadded.cpp`) against counters isolated on separate 128-byte cache lines (`padded.cpp`, Apple Silicon).

```bash
xmake run graphic 07 unpadded
xmake run graphic 07 padded
```
