#pragma once

#include <fstream>
#include <optional>
#include "../engine/event.hpp"


struct L2Snapshot {
  struct Level { 
    int64_t price;
    uint64_t size;
    bool operator==(const Level&) const = default;
  };

  void print_snapshot();
  
  static constexpr size_t levels = 10;
  std::array<Level, levels> bids;
  std::array<Level, levels> asks;
  bool operator==(const L2Snapshot&) const = default;
};

class LobsterSnapshot {
public:
  LobsterSnapshot(const std::string& orderbook_file);
  std::optional<L2Snapshot> read_entry();
  
  
private:
  std::ifstream file_;
};

class LobsterParser {
public:
  LobsterParser(const std::string& message_file);
  std::optional<EventEngine> read_entry(); // gets nullopt on EOF
  
private:
  std::ifstream file_; 
};
