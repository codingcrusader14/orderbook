#pragma once

#include "order.hpp"
#include "trade.hpp"
#include "../engine/event.hpp"
#include "../parser/parser.hpp"
#include <map>
#include <functional>
#include <vector>
#include <unordered_map>
#include <list>

constexpr uint64_t tick_scale {10000};

class Orderbook {
public:
  struct AddResult {
    uint64_t id;
    std::vector<Trade> trades;
  };

  struct MarketResult {
    bool order_fill;
    AddResult order_result;
  };

  struct ModifyResult {
    bool modified;
    std::vector<Trade> trades;
  };

  Orderbook() {}
  void apply_event(const EventEngine& event);
  void bootstrap_from_snapshot(const L2Snapshot& snap);
  bool reduce_synthetic_at(side s, int64_t price, uint64_t size);
  L2Snapshot top_n_snapshot();

  // 4 main functionalities of the book
  AddResult add_limit_order(OrderRequest order_request);
  MarketResult add_market_order(MarketOrderRequest order_request);
  ModifyResult modify_order(uint64_t id, int64_t new_price, uint64_t new_qty);
  bool cancel_order(uint64_t id); 

  // helper methods for debugging purposes.
  std::optional<int64_t> best_bid() const;
  std::optional<int64_t> best_ask() const;
  std::size_t bids_size() const { return bids_.size(); }
  std::size_t asks_size() const { return asks_.size(); }
  uint64_t bid_depth_at(int64_t price) const;
  uint64_t ask_depth_at(int64_t price) const;
  void print_orderbook() const;
  
private:
  template<typename Book>
  bool reduce_synthetic_impl(Book& book, int64_t price, uint64_t size);
  
  void execute_trade(std::vector<Trade>& trades, const Order& bid, const Order& ask, uint64_t quantity, int64_t price);
  std::vector<Trade> add_limit_order_bid(Order& order);
  std::vector<Trade> add_limit_order_ask(Order& order);
  std::vector<Trade> add_market_order_bid(MarketOrder& order);
  std::vector<Trade> add_market_order_ask(MarketOrder& order);
  std::vector<Trade> route_existing_order(Order order);

  uint64_t next_order_id {1};
  uint64_t next_trade_id {1};
  
  std::map<int64_t, std::list<Order>, std::greater<>> bids_;
  std::map<int64_t, std::list<Order>> asks_; 
  std::unordered_map<int, std::list<Order>::iterator> order_index_; 
};
