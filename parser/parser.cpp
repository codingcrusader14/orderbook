#include "parser.hpp"

#include <format>
#include <cassert>
#include <optional>
#include <sstream>
#include <string>
#include <iostream>

void L2Snapshot::print_snapshot() {
  for (size_t i {0}; i < 10; i++) {
    std::cout << std::format("{}) ASK price {} size {}\n", i + 1, asks[i].price, asks[i].size);
  }

  for (size_t i {0}; i < 10; i++) {
    std::cout << std::format("{}) BID price {} size {}\n", i + 1, bids[i].price, bids[i].size);
  }
}

LobsterSnapshot::LobsterSnapshot(const std::string& orderbook_file) : file_ {orderbook_file} {
  if (!file_.is_open()) {
    throw std::runtime_error(std::format("Could not open file: {}", orderbook_file));
  }
}

static L2Snapshot parse_L2_row(const std::string& row) {
  L2Snapshot snapshot;
  std::istringstream iss(row);
  std::string ask_price, ask_size, bid_price, bid_size;
  for (size_t i {0}; i < snapshot.levels; i++) {
    std::getline(iss, ask_price, ',');
    std::getline(iss, ask_size, ',');
    std::getline(iss, bid_price, ',');
    std::getline(iss, bid_size, ',');

    snapshot.asks[i].price = std::stoll(ask_price);
    snapshot.asks[i].size = std::stoull(ask_size);
    snapshot.bids[i].price = std::stoull(bid_price);
    snapshot.bids[i].size = std::stoull(bid_size);
  }
  return snapshot;
}

std::optional<L2Snapshot> LobsterSnapshot::read_entry() {
  std::string line; 
  getline(file_, line);
  
  if (!line.empty()) {
    return parse_L2_row(line);
  }

  return std::nullopt;
}

LobsterParser::LobsterParser(const std::string& csv_file) : file_(csv_file) {
  if (!file_.is_open()) {
    throw std::runtime_error(std::format("Could not open file: {}", csv_file));
  }
}

std::optional<EventEngine::EventType> to_event(int event) {
  switch (event) {
    case 1 : return EventEngine::EventType::Submit;
    case 2 : return EventEngine::EventType::PartialCancel;
    case 3 : return EventEngine::EventType::Delete;
    case 4 : return EventEngine::EventType::VisibleExecution;
    case 5 : return EventEngine::EventType::HiddenExecution;
    case 6 : return EventEngine::EventType::CrossTrade;
    case 7 : return EventEngine::EventType::Halt;
    default : return std::nullopt;
  }
}

static std::optional<side> to_side(int direction) {
  switch (direction) {
    case 1 : return side::bid;
    case -1 : return side::ask;
    default : return std::nullopt;
  }
}

std::optional<EventEngine> LobsterParser::read_entry() {
  std::string line;
  if (!getline(file_, line))
    return std::nullopt;

  std::vector<std::string> tokens;
  size_t start = 0;
  for (size_t i = 0; i < line.size(); ++i) {
    if (line[i] == ',') {
      tokens.push_back(line.substr(start, i - start));
      start = i + 1;
    }
  }
  tokens.push_back(line.substr(start));
  
  assert(tokens.size() == 6);
  auto type_event = to_event(stoi(tokens[1]));
  if (!type_event) return std::nullopt;
  
  auto event_side = to_side(stoi(tokens[5]));
  if (!type_event) return std::nullopt;  
  
  EventEngine event {
    .time_ = stod(tokens[0]),
    .event_type_ = *type_event,
    .order_id_ = stoull(tokens[2]),
    .share_size_ = stoull(tokens[3]),
    .price_ = stoll(tokens[4]),
    .side_ = *event_side,
  };
  return event; 
}



