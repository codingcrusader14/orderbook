#pragma once

#include <cstdint>
#include <chrono>

using Timepoint = std::chrono::steady_clock::time_point;

struct Trade {
  uint64_t trade_id;
  uint64_t buy_order_id;
  uint64_t sell_order_id;
  int64_t price;
  uint64_t quantity;
  Timepoint timestamp;
};
