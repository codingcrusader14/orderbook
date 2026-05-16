#include <chrono>
#include <cstdlib>
#include <iostream>
#include <format>
#include <filesystem>
#include "book/orderbook.hpp"
#include "parser/parser.hpp"

// std::ostream& operator<<(std::ostream& os, const Trade& t) {
//   return os << std::format("Trade ID: {} Bid ID {} Ask ID {} Quantity {} Price {}\n",
//      t.trade_id, t.buy_order_id, t.sell_order_id, t.quantity, t.price);
// }

int main (int argc, char* argv[]) {
  if (argc != 3) {
    std::cout << std::format("Usage <message_file> <orderbook_file\n");
    return 1;
  }

  Orderbook book;

  const std::filesystem::path message_path = argv[1];
  const std::filesystem::path orderbook_path = argv[2];

  LobsterParser msg_parser(message_path.c_str());
  LobsterSnapshot snap_reader(orderbook_path.c_str());

  std::optional<L2Snapshot> start = snap_reader.read_entry(); // bootstrap first row
  if (start.has_value()) {
    book.bootstrap_from_snapshot(*start);

  } else {
    exit(EXIT_FAILURE);
  }

  [[maybe_unused]] auto first_msg = msg_parser.read_entry();

  uint64_t events{0}, mismatch {0};
  auto t_start = std::chrono::steady_clock::now();

  while (auto event = msg_parser.read_entry()) {
    book.apply_event(*event);

    auto expected = snap_reader.read_entry();
    if (!expected.has_value()) break;

    auto actual = book.top_n_snapshot();
    bool l1_match = (actual.asks[0] == expected->asks[0]) && (actual.bids[0] == expected->bids[0]);
    if (!l1_match) {
      ++mismatch;
    }
 
    ++events;
  }
  auto t_end = std::chrono::steady_clock::now();
  auto elapsed_ms = std::chrono::duration_cast<std::chrono::milliseconds>(t_end - t_start).count();
  auto events_per_sec = (events * 1000) / std::max(elapsed_ms, int64_t(1)); 

  
  std::cout << std::format("Processed {} events in {}ms\n", events, elapsed_ms);
  std::cout << std::format("Throughput: {} events/sec\n", events_per_sec);
  std::cout << std::format("Total Events {} Total Mismatches {}\n", events, mismatch);
    
  return 0;
}
