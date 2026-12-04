# 09 — Lock-Free SPSC Ring Buffer (Command Queue)

To pass data between two threads in an engine without ever blocking (e.g., the
Gameplay thread pushing commands to the Audio or Logging thread), engines rely
on a mutex-free **SPSC (Single-Producer, Single-Consumer) Ring Buffer**.

**Objective:** Implement a bounded circular queue that is thread-safe for **one
producer** and **one consumer**, without using `std::mutex`.

```cpp
#include <atomic>
#include <cstddef>
#include <type_traits>

// Capacity MUST be a power of 2 (e.g., 1024) so modulo (%) can be replaced
// by a bitwise mask (& (Capacity - 1)).
template <typename T, std::size_t Capacity>
class SPSCRingBuffer {
    static_assert((Capacity & (Capacity - 1)) == 0 && Capacity >= 2,
                  "Capacity must be a power of 2 and at least 2");
    static_assert(std::is_trivially_copyable_v<T>,
                  "T must be trivially copyable for this exercise");

private:
    // TODO: Apply the necessary padding (alignas) to prevent False Sharing
    // between the producer (modifying writeIndex) and the consumer (modifying readIndex).

    T buffer[Capacity];

public:
    // Called ONLY by the Producer thread.
    // Returns false if the queue is full, true if the item was pushed.
    bool tryPush(const T& item);

    // Called ONLY by the Consumer thread.
    // Returns false if the queue is empty, true if an item was popped into outItem.
    bool tryPop(T& outItem);
};

```

**Constraints:**

- **No `std::memory_order_seq_cst`:** Explicitly use
  `std::memory_order_relaxed`, `std::memory_order_acquire`, and
  `std::memory_order_release` where appropriate.
- **Indexing tip:** You can either sacrifice 1 slot to distinguish full from
  empty, or let `readIndex` and `writeIndex` monotonically increment (as
  unsigned `std::size_t`) and only apply `& (Capacity - 1)` when indexing into
  `buffer[...]`. The latter is cleaner and utilizes 100% of `Capacity`.

```bash
xmake run graphic 09
```
