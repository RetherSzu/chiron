// main.cpp                                                           -*-C++-*-

//@PURPOSE: Implement a zero-allocation Limit Order Book with intrusive FIFO
//          price levels and a PoolAllocator.
//
//@CLASSES:
//  PoolAllocator:  O(1) fixed-size block allocator with intrusive free list
//  LimitOrderBook: Single-instrument LOB with price-time priority matching
//
//@DESCRIPTION:
//  Run unit tests and latency benchmark (`p50`, `p99`, `p99.9`):
//  ```
//   xmake run finance 01
//  ```

// chiron
#include <chiron/check.hpp>
#include <chiron/pool_allocator.hpp>

// std
#include <array>
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <limits>
#include <new>
#include <vector>

namespace {

enum class Side : std::uint8_t { e_BID = 0, e_ASK = 1 };

using OrderId = std::uint64_t;
using Price   = std::uint32_t;
using Qty     = std::uint32_t;

[[maybe_unused]] constexpr std::uint32_t k_MAX_TICKS  = 4096;
constexpr std::size_t                    k_MAX_ORDERS = 65536;
constexpr Price                          k_NO_BID     = 0;
constexpr Price k_NO_ASK = std::numeric_limits<Price>::max();

struct Order {
    Order*  d_prev_p = nullptr;
    Order*  d_next_p = nullptr;
    OrderId d_id     = 0;
    Price   d_price  = 0;
    Qty     d_qty    = 0;
    Side    d_side   = Side::e_BID;
};

struct PriceLevel {
    Order* d_head_p   = nullptr;
    Order* d_tail_p   = nullptr;
    Qty    d_totalQty = 0;
};

// TODO: Reuse or implement PoolAllocator (O(1) intrusive free-list) for Order
// nodes, and a pre-allocated O(1) lookup table for OrderId -> Order*.

class LimitOrderBook {
  public:
    explicit LimitOrderBook(std::size_t maxOrders = k_MAX_ORDERS)
    : d_orders(maxOrders + 1, nullptr)
    , d_bids(k_MAX_TICKS)
    , d_asks(k_MAX_TICKS)
    , d_allocator(sizeof(Order), maxOrders, alignof(Order))
    {
    }

    LimitOrderBook(const LimitOrderBook&)            = delete;
    LimitOrderBook& operator=(const LimitOrderBook&) = delete;

    // Adds an order, matches against opposite side (FIFO), and rests any
    // remaining quantity. Returns total filled quantity.
    Qty add_order(OrderId id, Side side, Price price, Qty qty)
    {
        if (id >= d_orders.size() || d_orders[id] != nullptr ||
            price >= k_MAX_TICKS || qty == 0) {
            return 0;
        }

        Qty filled = 0;

        if (side == Side::e_BID) {
            while (qty > 0 && d_bestAsk <= price) {
                Order*      resting = d_asks[d_bestAsk].d_head_p;
                PriceLevel& level   = d_asks[resting->d_price];
                const Qty   traded  = std::min(qty, resting->d_qty);
                qty -= traded;
                resting->d_qty -= traded;
                level.d_totalQty -= traded;
                filled += traded;

                if (resting->d_qty == 0) {
                    if (resting->d_prev_p != nullptr) {
                        resting->d_prev_p->d_next_p = resting->d_next_p;
                    } else {
                        level.d_head_p = resting->d_next_p;
                        while (d_bestAsk < k_MAX_TICKS &&
                               d_asks[d_bestAsk].d_head_p == nullptr) {
                            ++d_bestAsk;
                        }

                        if (d_bestAsk == k_MAX_TICKS) {
                            d_bestAsk = k_NO_ASK;
                        }
                    }
                    if (resting->d_next_p != nullptr) {
                        resting->d_next_p->d_prev_p = resting->d_prev_p;
                    } else {
                        level.d_tail_p = resting->d_prev_p;
                    }
                    d_orders[resting->d_id] = nullptr;
                    d_allocator.deallocate(resting);
                }
            }
        } else if (side == Side::e_ASK) {
            while (qty > 0 && d_bestBid >= price &&
                   d_bids[d_bestBid].d_head_p != nullptr) {
                Order*      resting = d_bids[d_bestBid].d_head_p;
                PriceLevel& level   = d_bids[resting->d_price];
                const Qty   traded  = std::min(qty, resting->d_qty);
                qty -= traded;
                resting->d_qty -= traded;
                level.d_totalQty -= traded;
                filled += traded;

                if (resting->d_qty == 0) {
                    if (resting->d_prev_p != nullptr) {
                        resting->d_prev_p->d_next_p = resting->d_next_p;
                    } else {
                        level.d_head_p = resting->d_next_p;
                        while (d_bestBid > 0 &&
                               d_bids[d_bestBid].d_head_p == nullptr) {
                            --d_bestBid;
                        }

                        if (d_bids[d_bestBid].d_head_p == nullptr) {
                            d_bestBid = k_NO_BID;
                        }
                    }
                    if (resting->d_next_p != nullptr) {
                        resting->d_next_p->d_prev_p = resting->d_prev_p;
                    } else {
                        level.d_tail_p = resting->d_prev_p;
                    }
                    d_orders[resting->d_id] = nullptr;
                    d_allocator.deallocate(resting);
                }
            }
        }

        if (qty > 0) {
            void* p = d_allocator.allocate();
            if (p == nullptr) {
                return filled;
            }
            Order* order = new (p)
                Order{nullptr, nullptr, id, price, qty, side};
            PriceLevel& level = (order->d_side == Side::e_BID)
                                    ? d_bids[order->d_price]
                                    : d_asks[order->d_price];
            level.d_totalQty += qty;
            if (level.d_tail_p != nullptr) {
                level.d_tail_p->d_next_p = order;
                order->d_prev_p          = level.d_tail_p;
                level.d_tail_p           = order;
            } else {
                level.d_head_p = order;
                level.d_tail_p = order;
            }
            d_orders[id] = order;
            if (order->d_side == Side::e_BID) {
                d_bestBid = std::max(d_bestBid, price);
            } else if (order->d_side == Side::e_ASK) {
                d_bestAsk = std::min(d_bestAsk, price);
            }
        }

        return filled;
    }

    // Cancels a resting order in O(1). Returns true if found and removed.
    bool cancel_order(OrderId id)
    {
        if (id >= d_orders.size() || d_orders[id] == nullptr) {
            return false;
        }

        Order*      order = d_orders[id];
        PriceLevel& level = (order->d_side == Side::e_BID)
                                ? d_bids[order->d_price]
                                : d_asks[order->d_price];

        if (order->d_prev_p != nullptr) {
            order->d_prev_p->d_next_p = order->d_next_p;
        } else {
            level.d_head_p = order->d_next_p;
        }
        if (order->d_next_p != nullptr) {
            order->d_next_p->d_prev_p = order->d_prev_p;
        } else {
            level.d_tail_p = order->d_prev_p;
        }

        if (level.d_head_p == nullptr) {
            if (order->d_side == Side::e_BID && order->d_price == d_bestBid) {
                while (d_bestBid > 0 &&
                       d_bids[d_bestBid].d_head_p == nullptr) {
                    --d_bestBid;
                }

                if (d_bids[d_bestBid].d_head_p == nullptr) {
                    d_bestBid = k_NO_BID;
                }
            } else if (order->d_side == Side::e_ASK &&
                       order->d_price == d_bestAsk) {
                while (d_bestAsk < k_MAX_TICKS &&
                       d_asks[d_bestAsk].d_head_p == nullptr) {
                    ++d_bestAsk;
                }

                if (d_bestAsk == k_MAX_TICKS) {
                    d_bestAsk = k_NO_ASK;
                }
            }
        }
        level.d_totalQty -= order->d_qty;
        d_orders[id] = nullptr;
        d_allocator.deallocate(order);
        return true;
    }

    [[nodiscard]] Price best_bid() const
    {
        return d_bestBid;
    }
    [[nodiscard]] Price best_ask() const
    {
        return d_bestAsk;
    }

  private:
    Price                   d_bestBid = k_NO_BID;
    Price                   d_bestAsk = k_NO_ASK;
    std::vector<Order*>     d_orders;
    std::vector<PriceLevel> d_bids;
    std::vector<PriceLevel> d_asks;
    chiron::PoolAllocator   d_allocator;
};

bool test_add_and_bbo()
{
    LimitOrderBook book;
    book.add_order(1, Side::e_BID, 100, 10);
    book.add_order(2, Side::e_BID, 102, 5);
    book.add_order(3, Side::e_ASK, 105, 8);
    book.add_order(4, Side::e_ASK, 104, 4);

    return chiron::check(book.best_bid() == 102, "best bid is 102") &&
           chiron::check(book.best_ask() == 104, "best ask is 104");
}

bool test_cancel_o1()
{
    LimitOrderBook book;
    book.add_order(1, Side::e_BID, 100, 10);
    book.add_order(2, Side::e_BID, 102, 5);

    if (!chiron::check(book.cancel_order(2), "cancel existing best bid")) {
        return false;
    }
    if (!chiron::check(!book.cancel_order(2), "double cancel returns false")) {
        return false;
    }
    return chiron::check(book.best_bid() == 100, "best bid falls back to 100");
}

bool test_price_time_fifo_and_partial_fill()
{
    LimitOrderBook book;
    book.add_order(1, Side::e_ASK, 100, 5);
    book.add_order(2, Side::e_ASK, 100, 10);

    // Incoming bid for 8 @ 101: fills order 1 (5) + 3 of order 2 (leaving 7).
    const Qty filled = book.add_order(3, Side::e_BID, 101, 8);
    if (!chiron::check(filled == 8, "filled 8 units across FIFO queue")) {
        return false;
    }
    if (!chiron::check(!book.cancel_order(1),
                       "fully filled order 1 was reclaimed")) {
        return false;
    }
    if (!chiron::check(book.best_ask() == 100, "order 2 still rests at 100")) {
        return false;
    }
    return chiron::check(book.cancel_order(2),
                         "remaining 7 of order 2 can still be cancelled");
}

}  // namespace

int main()
{
    const std::array<chiron::TestCase, 3> tests = {
        {
            {"add_and_bbo", &test_add_and_bbo},
            {"cancel_o1", &test_cancel_o1},
            {
                "price_time_fifo_and_partial_fill",
                &test_price_time_fifo_and_partial_fill,
            },
        },
    };

    const int rc = chiron::run_tests(tests);

    // Deterministic hot-path latency benchmark (10k ops per iteration).
    const chiron::BenchResult res = chiron::bench("lob_10k_ops", 20, [] {
        LimitOrderBook book;
        for (OrderId i = 1; i <= 10000; ++i) {
            const Side  side  = (i & 1U) ? Side::e_BID : Side::e_ASK;
            const Price price = 1000U + static_cast<Price>(i % 50U);
            book.add_order(i, side, price, 10);
            if ((i % 4U) == 0U && i > 2U) {
                book.cancel_order(i - 2U);
            }
        }
    });
    std::cout << "p50=" << res.d_p50_ns << "ns p99=" << res.d_p99_ns
              << "ns p999=" << res.d_p999_ns << "ns\n";

    return rc;
}
