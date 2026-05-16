#pragma once 

#include <cstdint>
#include <chrono>

using Timepoint = std::chrono::steady_clock::time_point;

enum class side {
  bid,
  ask,
};

struct Order {
  uint64_t id_;
  Timepoint timestamp_;
  side side_;
  uint64_t quantity;
  int64_t price;
  };

struct OrderRequest {
  side side_;
  uint64_t quantity;
  int64_t price;
};

struct MarketOrder {
  uint64_t id_;
  Timepoint timestamp_;
  side side_;
  uint64_t quantity;
};

struct MarketOrderRequest {
  side side_;
  uint64_t quantity;
};

