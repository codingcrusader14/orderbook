#include "orderbook.hpp"
#include "order.hpp"
#include <stdexcept>
#include <iostream>
#include <format>
#include <chrono>
#include <cassert>

bool Orderbook::reduce_synthetic_at(side s, int64_t price, uint64_t size) {
  if (s == side::bid) {
    return reduce_synthetic_impl(bids_, price, size);
  } else {
    return reduce_synthetic_impl(asks_, price, size);
  }
}

template <typename Book>
bool Orderbook::reduce_synthetic_impl(Book& book, int64_t price, uint64_t size) {
  auto level_it = book.find(price);
  if (level_it == book.end()) return false;

  auto& queue = level_it->second; 
  for (auto it = queue.begin(); it != queue.end(); ++it) {
    if (it->id_ >= 1'000'000'000'000ULL) {
      if (it->quantity > size) {
        it->quantity -= size;
      } else {
        order_index_.erase(it->id_);
        queue.erase(it);
        if (queue.empty()) book.erase(level_it);
      }
      return true;
    }
  }
  return false;
}

void Orderbook::bootstrap_from_snapshot(const L2Snapshot& snapshot) {
  constexpr uint64_t SYNTHETIC_BASE_ID = 1'000'000'000'000ULL;
  uint64_t next_id = SYNTHETIC_BASE_ID;
  auto now = std::chrono::steady_clock::now();

  for (const auto& [price, size] : snapshot.asks) {
    if (price == 9999999999 || size == 0)
      continue;

    Order o {next_id++, now, side::ask, size, price};
    route_existing_order(o);
  }

  for (const auto& [price, size] : snapshot.bids) {
    if (price == -9999999999 || size == 0)
      continue;

    Order o {next_id++, now, side::bid, size, price};
    route_existing_order(o);
  }
}

L2Snapshot Orderbook::top_n_snapshot() {
  L2Snapshot snap;

  int i {};
  for (const auto& [price, orders] : bids_) {
    if (i >= 10) break;
    uint64_t total {};
    for (const auto& o : orders) {
      total += o.quantity;
    }
    L2Snapshot::Level lvl = {price, total};
    snap.bids[i] = std::move(lvl); 
    i++;
  }

  for (; i < 10; i++) {
    snap.bids[i] = {9999999999, 0}; // book not large enough fill with empty values
  } 

  i = 0;
  for (const auto& [price, orders] : asks_) {
    if (i >= 10) break;
    uint64_t total {};
    for (const auto& o : orders) {
      total += o.quantity;
    }
    L2Snapshot::Level lvl = {price, total};
    snap.asks[i] = std::move(lvl); 
    i++;
  }

  for (; i < 10; i++) {
    snap.asks[i] = {9999999999, 0}; 
  } 

  return snap;
}

void Orderbook::apply_event(const EventEngine& event) {
  using Type = EventEngine::EventType;
  switch (event.event_type_) {
    case Type::Submit: {
      Order o = {event.order_id_, {}, event.side_, event.share_size_, event.price_};
      route_existing_order(o);
      break;
    }

    case Type::VisibleExecution: 
    case Type::PartialCancel: {
      auto it = order_index_.find(event.order_id_);
      if (it == order_index_.end()) {
        // unknown id route to sythetic
        reduce_synthetic_at(event.side_, event.price_, event.share_size_);
        break;
      }

      uint64_t current = it->second->quantity;
      if (event.share_size_ >= current) {
        cancel_order(event.order_id_);
      } else {
        it->second->quantity -= event.share_size_;
      }
      break;
     }

    case Type::Delete:
      if (!cancel_order(event.order_id_)) {
        // unknown ID potentially route to synthetic
        reduce_synthetic_at(event.side_, event.price_, event.share_size_);
      }
      break;

    case Type::HiddenExecution:
    case Type::CrossTrade:
    case Type::Halt:
      break;

  }
}

std::optional<int64_t> Orderbook::best_bid() const {
  if (bids_.empty())
    return std::nullopt;

  return bids_.begin()->first; 
}

std::optional<int64_t> Orderbook::best_ask() const {
  if (asks_.empty())
    return std::nullopt;

  return asks_.begin()->first;
}

uint64_t Orderbook::bid_depth_at(int64_t price) const {
  auto it = bids_.find(price);
  uint64_t total {0};
  if (it != bids_.end()) {
    auto level = it->second;
    for (const auto& entry: level) {
      total += entry.quantity;
    }
  }
  return total;
}

uint64_t Orderbook::ask_depth_at(int64_t price) const {
  auto it = asks_.find(price);
  uint64_t total {0};
  if (it != asks_.end()) {
    auto level = it->second;
    for (const auto& entry: level) {
      total += entry.quantity;
    }
  }
  return total;
}

void check_order_fields(const Order& order) {
  if (order.price <= 0)
  {
    throw std::invalid_argument("price must be greater than 0.0.");
  }
  else if (order.quantity <= 0) {
    throw std::invalid_argument("quantity must be greater than 0.");
  } 
}

bool Orderbook::cancel_order(uint64_t id) {
  auto order_it = order_index_.find(id);
  if (order_it == order_index_.end()) // order does not exist.
    return false;

  const Order& order = *order_it->second;
  auto order_side = order.side_;
  double price = order.price;
  auto& level_list = (side::bid == order_side) ? bids_[price] : asks_[price]; // chose book side
  level_list.erase(order_it->second); // erase order from list
  if (level_list.empty()) { // remove price from book if level empty
    if (order_side == side::bid) {
      bids_.erase(price);
    } else {
      asks_.erase(price);
    }
  }
  order_index_.erase(id);

  return true;
}

std::vector<Trade> Orderbook::add_limit_order_bid(Order& order) {
  std::vector<Trade> trades;
  
  while (order.quantity > 0 && !asks_.empty() && asks_.begin()->first <= order.price) {
    auto level = asks_.begin();
    auto& level_queue = level->second;
    while (order.quantity > 0 && !level_queue.empty()) {
      uint64_t quantity_traded = std::min(level_queue.front().quantity, order.quantity);
      level_queue.front().quantity -= quantity_traded;
      order.quantity -= quantity_traded;
      execute_trade(trades, order, level_queue.front(), quantity_traded, level_queue.front().price);
      
      if (level_queue.front().quantity == 0) {
        order_index_.erase(level_queue.front().id_);
        level_queue.pop_front();
      }
    }
    if (level_queue.empty()) {
      asks_.erase(level);
    }    
  }

  if (order.quantity > 0) { // rest order on book
    auto& level = bids_[order.price];
    level.emplace_back(order);
    order_index_[order.id_] = std::prev(level.end());
  }
  
  return trades;
}

std::vector<Trade> Orderbook::add_limit_order_ask(Order& order) {
  std::vector<Trade> trades;

  while (order.quantity > 0 && !bids_.empty() && bids_.begin()->first >= order.price) {
    auto level = bids_.begin();
    auto& level_queue = level->second;
    while (order.quantity > 0 && !level_queue.empty()) {
      uint64_t quantity_traded = std::min(level_queue.front().quantity, order.quantity);
      level_queue.front().quantity -= quantity_traded;
      order.quantity -= quantity_traded;
      execute_trade(trades, level_queue.front(), order, quantity_traded, level_queue.front().price);

      if (level_queue.front().quantity == 0) {
        order_index_.erase(level_queue.front().id_);
        level_queue.pop_front(); 
      }
    }
    if (level_queue.empty()) {
      bids_.erase(level);
    }
  }
  

  if (order.quantity > 0) {
    auto& level = asks_[order.price];
    level.emplace_back(order);
    order_index_[order.id_] = std::prev(level.end());
  }
  
  return trades;
}

void Orderbook::execute_trade(std::vector<Trade>& trades, const Order& bid, const Order& ask, uint64_t quantity, int64_t price) {
  const Timepoint t  = std::chrono::steady_clock::now();
  trades.emplace_back(Trade{next_trade_id++, bid.id_, ask.id_, price, quantity, t});
}


Orderbook::AddResult Orderbook::add_limit_order(OrderRequest order_request) {
  Order order = {next_order_id++, std::chrono::steady_clock::now(), order_request.side_, order_request.quantity, order_request.price};
  std::vector<Trade> trades = route_existing_order(order);
  return {order.id_, trades};
}

std::vector<Trade> Orderbook::route_existing_order(Order order) {
  std::vector<Trade> trades;
  try {
    check_order_fields(order);
    if (order_index_.contains(order.id_)) {
      throw std::invalid_argument("duplicate id used.");
    }
    if (order.side_ == side::bid) {
      trades = add_limit_order_bid(order);
    }
    else {
      trades = add_limit_order_ask(order);
    }
  }
  catch (const std::exception& e) {
      std::cout << std::format("limit order fail: {}\n", e.what());
  }

  return trades;
}
  
std::vector<Trade> Orderbook::add_market_order_bid(MarketOrder& order) {
  std::vector<Trade> trades;

  while (order.quantity > 0 && !asks_.empty()) {
    auto level = asks_.begin();
    auto& level_queue = level->second;
    while (order.quantity > 0 && !level_queue.empty()) {
      uint64_t quantity_traded = std::min(level_queue.front().quantity, order.quantity);
      level_queue.front().quantity -= quantity_traded;
      order.quantity -= quantity_traded;
      Order trade_order = {order.id_, order.timestamp_, order.side_, order.quantity, level->first};
      execute_trade(trades, trade_order, level_queue.front(), quantity_traded, level_queue.front().price);
      
      if (level_queue.front().quantity == 0) {
        order_index_.erase(level_queue.front().id_);
        level_queue.pop_front();
      }
    }
    
    if (level_queue.empty()) {
      asks_.erase(level);
    }
  }
  
  return trades;
}

std::vector<Trade> Orderbook::add_market_order_ask(MarketOrder& order) {
  std::vector<Trade> trades;

  while (order.quantity > 0 && !bids_.empty()) {
    auto level = bids_.begin();
    auto& level_queue = level->second;
    while (order.quantity > 0 && !level_queue.empty()) {
      uint64_t quantity_traded = std::min(level_queue.front().quantity, order.quantity);
      level_queue.front().quantity -= quantity_traded;
      order.quantity -= quantity_traded;
      Order trade_order = {order.id_, order.timestamp_, order.side_, order.quantity, level->first};
      execute_trade(trades, trade_order, level_queue.front(), quantity_traded, level_queue.front().price);
      
      if (level_queue.front().quantity == 0) {
        order_index_.erase(level_queue.front().id_);
        level_queue.pop_front();
      }
    }
    
    if (level_queue.empty()) {
      bids_.erase(level);
    }
  }
  
  return trades;
}

Orderbook::MarketResult Orderbook::add_market_order(MarketOrderRequest order_request) {
  std::vector<Trade> trades;
  MarketOrder order = {next_order_id++, std::chrono::steady_clock::now(), order_request.side_, order_request.quantity};
  try {
    if (order.side_ == side::bid) {
      trades = add_market_order_bid(order);
    } else {
      trades = add_market_order_ask(order);
    }
    
  } catch (const std::exception& e) {
    std::cout << std::format("market order fail: {}\n", e.what());
  }

  bool order_filled = (order.quantity > 0) ? false : true;
  return {order_filled, {order.id_, trades}};
}

Orderbook::ModifyResult Orderbook::modify_order(uint64_t id, int64_t price, uint64_t quantity) {
  auto it = order_index_.find(id);
  if (it == order_index_.end() || price <= 0) {
    return {false, {}};
  }

  if (quantity == 0) { // cancel the order if quantity is 0
    cancel_order(id);
    return {true, {}};
  }

  Order& entry = *it->second;

  if (entry.price == price && quantity <= entry.quantity) { // modify order in place no cancel
    entry.quantity = quantity;
    return {true, {}};

  }
  
  side order_side = entry.side_;
  [[maybe_unused]] bool ok = cancel_order(id);
  assert(ok);

  Order new_order {
    id,
    std::chrono::steady_clock::now(),
    order_side,
    quantity,
    price,
  };
  
  auto trades = route_existing_order(new_order);
  return {true, trades};
}

std::ostream& operator<<(std::ostream& os, const Order& order) {
  return os << std::format("\tID: {} qty {}\n", order.id_, order.quantity);
}

void Orderbook::print_orderbook() const {
  std::cout << std::format("--- BIDS ---\n");
  for (const auto& [price, entries] : bids_) {
    std::cout << std::format("Price ${}.{:04}\n", price / tick_scale, price % tick_scale);
    for (const auto& entry : entries) {
      std::cout << entry;
    }
  }

  std::cout << std::format("--- ASKS ---\n");
  for (const auto& [price, entries] : asks_) {
    std::cout << std::format("Price ${}.{:04}\n", price / tick_scale, price % tick_scale);
    for (const auto& entry : entries) {
      std::cout << entry;
    }
  }
}
