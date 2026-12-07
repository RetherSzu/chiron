# 01 — Limit Order Book (Zero-Alloc Hot Path)

## 1. Context & Where It Fits

You are building the core **Matching Engine** component of a low-latency
trading venue or internal market simulator (Optiver / Jump / exchange style):

```text
Market Feed (Binary / UDP)
   -> chiron::SPSCRingBuffer (lock-free, 128B padded)
   -> [ HERE: LimitOrderBook (single-threaded hot path) ]
   -> Trade Events / Telemetry (p50, p99, p99.9)
```

Every incoming `ADD` or `CANCEL` order hits this book on a single pinned CPU
core at hundreds of thousands of messages per second.

**Why the naive C++ implementation fails in production:**
- `std::map<Price, std::list<Order>>` + `std::unordered_map<OrderId, ...>`
  triggers a heap allocation (`new`) on every single order and pointer-chases
  across scattered cache lines — destroying tail latency (`p99` / `p99.9`).
- A real matching engine pre-allocates its order storage upfront, keeps active
  orders in `O(1)` intrusive lists per price tick, and performs **zero heap
  allocations** on the hot path.

## 2. Input / Output Contract & Worked Example

### Public API

- **Types**:
  - `OrderId = std::uint64_t` *(unique positive ID per resting order)*
  - `Price = std::uint32_t` *(integer tick index in `[0, k_MAX_TICKS)`, e.g. `4096`)*
  - `Qty = std::uint32_t`
  - `enum class Side : std::uint8_t { e_BID = 0, e_ASK = 1 }`
- **Operations**:
  - `Qty add_order(OrderId id, Side side, Price price, Qty qty)`
    - Matches against the opposite side with **price-time priority (FIFO)**
      while prices cross (`best_ask <= price` for a `BID`, `best_bid >= price`
      for an `ASK`).
    - Any unfilled remainder rests in the book at `price`.
    - Returns the **total filled quantity** (`0` if nothing matched).
  - `bool cancel_order(OrderId id)`
    - Removes a resting order in `O(1)` and reclaims its slot.
    - Returns `true` if found and cancelled, `false` if unknown, already
      filled, or already cancelled.
  - `Price best_bid() const` — highest active bid tick, or `k_NO_BID` (`0`) if
    no bids rest.
  - `Price best_ask() const` — lowest active ask tick, or `k_NO_ASK`
    (`std::numeric_limits<Price>::max()`) if no asks rest.

### Traced Example

| Step | Input Call | Book State After Call | Output |
|---|---|---|---|
| 1 | `add_order(1, e_ASK, 100, 5)` | `ASK[100]: (#1, qty=5)` | `filled = 0`, `best_ask = 100` |
| 2 | `add_order(2, e_ASK, 100, 10)` | `ASK[100]: (#1, 5) -> (#2, 10)` *(FIFO)* | `filled = 0`, `best_ask = 100` |
| 3 | `add_order(3, e_BID, 101, 8)` | Crosses `ASK[100]`: fills `#1` (5, reclaimed) + 3 of `#2` → `ASK[100]: (#2, qty=7)` | `filled = 8`, `best_ask = 100`, `best_bid = 0` |
| 4 | `cancel_order(1)` | `#1` was already filled & reclaimed | `false` |
| 5 | `cancel_order(2)` | `ASK[100]` becomes empty | `true`, `best_ask = k_NO_ASK` |

### Key Edge Cases to Handle

- Incoming order sweeps **multiple price levels** and still has remaining
  quantity that rests at its limit price (updating `best_bid` / `best_ask`).
- Cancelling the last order at `best_bid` or `best_ask` must update the BBO to
  the next non-empty level (or `k_NO_BID` / `k_NO_ASK` if the side is empty).
- Double cancel on the same `OrderId` must safely return `false`.
- `qty == 0` or full pool handled cleanly without UB or leaks.

## 3. Engineering Constraints

- **Reuse your building blocks**: `#include <chiron/pool_allocator.hpp>` for
  `O(1)` order node storage (no `new` / `malloc` / dynamic container growth in
  `add_order` or `cancel_order`).
- **Prove zero heap allocation**: wrap a hot-path test in `chiron::AllocScope`
  (`#include <chiron/no_alloc_guard.hpp>`) and check `scope.allocations() == 0`.
- **Complexity**: `O(1)` order allocation/free, `O(1)` cancel by `OrderId`,
  `O(1)` FIFO enqueue/dequeue at a price level.
- **Standards**: C++23, `-Werror -fno-exceptions`, BDE style.

## 4. Validation & Benchmark

Run the full verification pipeline (`check-format`, `release`, `asan+ubsan`,
`tsan`, `clang-tidy`):

```bash
xmake verify finance 01
```

Record your release `p50_ns`, `p99_ns`, and `p999_ns` latency from
`chiron::bench` (keep `LimitOrderBook` construction outside the timed loop when
measuring steady-state hot-path latency).
