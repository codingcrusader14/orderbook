#include "../book/orderbook.hpp" 
#include "order.hpp"
#include <gtest/gtest.h>

TEST(OrderbookTest, BidRestOnBook) {
  Orderbook book;
  OrderRequest order1 = {side::bid, 30, 1000000};
  
  auto add_request = book.add_limit_order(order1);

  EXPECT_TRUE(add_request.trades.empty());

  auto bb = book.best_bid();
  ASSERT_TRUE(bb.has_value());
  ASSERT_EQ(*bb, order1.price);

  
  ASSERT_EQ(book.bids_size(), 1);
  EXPECT_FALSE(book.best_ask().has_value());
}

TEST(OrderbookTest, AskRestOnBook) {
  Orderbook book;
  OrderRequest order1 = {side::ask, 30, 1000000};
  
  auto add_request = book.add_limit_order(order1);

  EXPECT_TRUE(add_request.trades.empty());

  auto bb = book.best_ask();
  ASSERT_TRUE(bb.has_value());
  ASSERT_EQ(*bb, order1.price);

  
  ASSERT_EQ(book.asks_size(), 1);
  EXPECT_FALSE(book.best_bid().has_value());
}

TEST(OrderbookTest, ExactBidAskMatch) {
  Orderbook book;
  OrderRequest order1 = {side::ask, 30, 1000000};
  std::vector<std::vector<Trade>> trades;
  std::vector<Trade> trade;
  Orderbook::AddResult add_request = book.add_limit_order(order1);
  trade = add_request.trades;

  if (!trade.empty()) {
    trades.push_back(trade);
  }
  
  OrderRequest order2 = {side::bid, 30, 1000000};
  add_request = book.add_limit_order(order2);
  trade = add_request.trades;

  if (!trade.empty()) {
    trades.push_back(trade);
  }

  EXPECT_TRUE(!trades.empty());
  ASSERT_EQ(trades.size(), 1);

  ASSERT_EQ(book.asks_size(), 0);
  ASSERT_EQ(book.bids_size(), 0);

  ASSERT_EQ(trades[0][0].buy_order_id, 2);
  ASSERT_EQ(trades[0][0].sell_order_id, 1);

}

TEST(OrderbookTest, BidCrossesAskBidRest) {
  Orderbook book;
  OrderRequest order1 = {side::ask, 30, 1400000};
  std::vector<std::vector<Trade>> trades;
  std::vector<Trade> trade;
  auto add_request = book.add_limit_order(order1);
  trade = add_request.trades;

  if (!trade.empty()) {
    trades.push_back(trade);
  }
  
  OrderRequest order2 = {side::bid, 100, 1400000};
  add_request = book.add_limit_order(order2);
  trade = add_request.trades;

  if (!trade.empty()) {
    trades.push_back(trade);
  }

  EXPECT_TRUE(!trades.empty());
  ASSERT_EQ(trades.size(), 1);

  ASSERT_EQ(book.asks_size(), 0);
  ASSERT_EQ(book.bids_size(), 1);

  auto bb = book.best_bid();
  ASSERT_TRUE(bb.has_value());
  ASSERT_EQ(*bb, order2.price);

  ASSERT_EQ(book.bid_depth_at(1400000), 70);

  ASSERT_EQ(trades[0][0].buy_order_id, 2);
  ASSERT_EQ(trades[0][0].sell_order_id, 1);

}

TEST(OrderbookTest, BidCrossesAskAskRest) {
  Orderbook book;
  OrderRequest order1 = {side::ask, 30, 1400000};
  std::vector<std::vector<Trade>> trades;
  std::vector<Trade> trade;
  auto add_result = book.add_limit_order(order1);
  trade = add_result.trades;

  
  if (!trade.empty()) {
    trades.push_back(trade);
  }
  
  OrderRequest order2 = {side::bid, 29, 1400000};
  add_result = book.add_limit_order(order2);
  trade = add_result.trades;

  if (!trade.empty()) {
    trades.push_back(trade);
  }

  EXPECT_TRUE(!trades.empty());
  ASSERT_EQ(trades.size(), 1);

  ASSERT_EQ(book.asks_size(), 1);
  ASSERT_EQ(book.bids_size(), 0);

  auto bb = book.best_ask();
  ASSERT_TRUE(bb.has_value());
  ASSERT_EQ(*bb, order1.price);

  ASSERT_EQ(book.ask_depth_at(1400000), 1);

  ASSERT_EQ(trades[0][0].buy_order_id, 2);
  ASSERT_EQ(trades[0][0].sell_order_id, 1);

}

TEST(OrderbookTest, BidAskEqualPartial) {
  Orderbook book;
  std::vector<std::vector<Trade>> trades;
  std::vector<Trade> trade;

  OrderRequest order1 = {side::bid, 100, 1400000};
  book.add_limit_order(order1);
  OrderRequest order2 = {side::bid, 30, 1400000};
  book.add_limit_order(order2);
  OrderRequest order3 = {side::bid, 130, 1400000};
  book.add_limit_order(order3);

  ASSERT_EQ(book.bid_depth_at(1400000), 260);

  OrderRequest order4 = {side::ask, 100, 1400000};
  book.add_limit_order(order4);
  OrderRequest order5 = {side::ask, 100, 1400000};
  book.add_limit_order(order5);
  OrderRequest order6 = {side::ask, 29, 1400000};
  book.add_limit_order(order6);

  ASSERT_EQ(book.bid_depth_at(1400000), 31);
  ASSERT_EQ(book.ask_depth_at(1400000), 0);
}

TEST(OrderbookTest, BidWalksTwoAskLevels) {
  Orderbook book;

  std::vector<std::vector<Trade>> trades;

  OrderRequest order1 = {side::bid, 100, 1380000};
  OrderRequest order2 = {side::bid, 100, 1380000};
  OrderRequest order3 = {side::ask, 200, 1000000};

  book.add_limit_order(order1);
  book.add_limit_order(order2);
  trades.push_back(book.add_limit_order(order3).trades);

  ASSERT_EQ(trades.size(), 1);
  ASSERT_EQ(trades[0][0].price, 1380000);
  ASSERT_EQ(trades[0][1].price, 1380000);
  

  ASSERT_EQ(book.asks_size(), 0);
  ASSERT_EQ(book.bids_size(), 0);
  
}

TEST(OrderbookTest, FIFOSamePriceLevel) {
  Orderbook book;

  std::vector<std::vector<Trade>> trades;

  OrderRequest order1 = {side::bid, 10, 1000000};
  OrderRequest order2 = {side::bid, 10, 1000000};
  OrderRequest order3 = {side::bid, 10, 1000000};

  book.add_limit_order(order1);
  book.add_limit_order(order2);
  book.add_limit_order(order3);

  OrderRequest order4 = {side::ask, 15, 1000000};

  trades.push_back(book.add_limit_order(order4).trades);

  ASSERT_EQ(book.bid_depth_at(1000000), 15);
  ASSERT_EQ(trades[0].size(), 2);
  ASSERT_EQ(trades[0][0].buy_order_id, 1);
  ASSERT_EQ(trades[0][1].buy_order_id, 2);
}

TEST(OrderbookTest, BidAskOnDifferentLevel) {
  Orderbook book;
  std::vector<std::vector<Trade>> trades;

  OrderRequest order1 = {side::bid, 10, 500000};
  OrderRequest order2 = {side::ask, 10, 1000000};

  book.add_limit_order(order1);
  book.add_limit_order(order2);

  ASSERT_EQ(book.bids_size(), 1);
  ASSERT_EQ(book.asks_size(), 1);
  ASSERT_EQ(book.bid_depth_at(500000), 10);
  ASSERT_EQ(book.ask_depth_at(1000000), 10); 
}

TEST(OrderbookTest, BidAskOnDiffrentLevel1Tick) {
  Orderbook book;
  std::vector<std::vector<Trade>> trades;

  OrderRequest order1 = {side::bid, 10, 500000};
  OrderRequest order2 = {side::ask, 10, 501000};

  book.add_limit_order(order1);
  book.add_limit_order(order2);

  ASSERT_EQ(book.bids_size(), 1);
  ASSERT_EQ(book.asks_size(), 1);
  ASSERT_EQ(book.bid_depth_at(500000), 10);
  ASSERT_EQ(book.ask_depth_at(501000), 10); 

}

TEST(OrderbookTest, CancelOrderSimpleBidAsk) {
  Orderbook book;

  OrderRequest order1 = {side::bid, 10, 500000};
  book.add_limit_order(order1);;
  bool outcome = book.cancel_order(1);
  ASSERT_TRUE(outcome);
  ASSERT_EQ(book.bids_size(), 0);
  ASSERT_EQ(book.bid_depth_at(500000), 0);

  OrderRequest order2 = {side::ask, 100, 1000000};
  book.add_limit_order(order2);;
  outcome = book.cancel_order(2);
  ASSERT_TRUE(outcome);
  ASSERT_EQ(book.asks_size(), 0);
  ASSERT_EQ(book.ask_depth_at(1000000), 0);
}

TEST(OrderbookTest, CancelNonExistentOrder) {
  Orderbook book;

  OrderRequest order1 = {side::bid, 10, 500000};
  OrderRequest order2 = {side::ask, 10, 510000};
  book.add_limit_order(order1);
  book.add_limit_order(order2);

  ASSERT_EQ(book.asks_size(), 1);
  ASSERT_EQ(book.bids_size(), 1);

  book.cancel_order(3);
  book.cancel_order(4);

  ASSERT_EQ(book.asks_size(), 1);
  ASSERT_EQ(book.bids_size(), 1);
}

TEST(OrderbookTest, CancelOrderFIFOStructureRemains) {
  Orderbook book;
  OrderRequest order1 = {side::bid, 10, 5000000};
  OrderRequest order2 = {side::bid, 10, 5000000};
  OrderRequest order3 = {side::bid, 10, 5000000};

  book.add_limit_order(order1);
  book.add_limit_order(order2);
  book.add_limit_order(order3);

  ASSERT_EQ(book.bids_size(), 1);
  ASSERT_EQ(book.bid_depth_at(5000000), 30);

  book.cancel_order(2);
  ASSERT_EQ(book.bids_size(), 1);
  ASSERT_EQ(book.bid_depth_at(5000000), 20);
}


TEST(OrderbookTest, MarketBuyFullyConsumesTopAsk) {
  Orderbook book;

  OrderRequest order2 {side::ask, 10, 1000000};
  book.add_limit_order(order2);
  
  MarketOrderRequest order1 = {side::bid, 10};
  auto result = book.add_market_order(order1);

  ASSERT_EQ(result.order_result.id, 2);
  ASSERT_TRUE(result.order_fill);
  ASSERT_EQ(result.order_result.trades.size(), 1);
  ASSERT_EQ(result.order_result.trades[0].quantity, 10);
  ASSERT_EQ(result.order_result.trades[0].price, 1000000);
  ASSERT_EQ(book.ask_depth_at(1000000), 0);
}

TEST(OrderbookTest, MarketBuyWalksTwoAskLevels) {
  Orderbook book;

  OrderRequest order1 {side::ask, 10, 1000000};
  OrderRequest order2 {side::ask, 10, 1100000};
  book.add_limit_order(order1);
  book.add_limit_order(order2);
  
  MarketOrderRequest order3 = {side::bid, 20};
  auto result = book.add_market_order(order3);

  ASSERT_EQ(result.order_result.id, 3);
  ASSERT_TRUE(result.order_fill);
  ASSERT_EQ(result.order_result.trades.size(), 2);
  ASSERT_EQ(result.order_result.trades[0].quantity, 10);
  ASSERT_EQ(result.order_result.trades[0].price, 1000000);
  ASSERT_EQ(book.ask_depth_at(1000000), 0);
  ASSERT_EQ(result.order_result.trades[1].quantity, 10);
  ASSERT_EQ(result.order_result.trades[1].price, 1100000);
  ASSERT_EQ(book.ask_depth_at(1100000), 0);
}

TEST(OrderbookTest, MarketBuyWithNoAvailableAsks) {
  Orderbook book;

  MarketOrderRequest order1 = {side::bid, 20};
  auto result = book.add_market_order(order1);

  ASSERT_FALSE(result.order_fill);
  ASSERT_EQ(result.order_result.id, 1);
  ASSERT_EQ(result.order_result.trades.size(), 0);
}

TEST(OrderbookTest, MarketBuyWithSizeGreaterThanTotalAsks) {
  Orderbook book;

  OrderRequest order1 {side::ask, 10, 1000000};
  OrderRequest order2 {side::ask, 10, 1100000};
  book.add_limit_order(order1);
  book.add_limit_order(order2);
  
  MarketOrderRequest order3 = {side::bid, 300};
  auto result = book.add_market_order(order3);

  ASSERT_EQ(result.order_result.id, 3);
  ASSERT_FALSE(result.order_fill);
  ASSERT_EQ(result.order_result.trades.size(), 2);
  ASSERT_EQ(result.order_result.trades[0].quantity, 10);
  ASSERT_EQ(result.order_result.trades[0].price, 1000000);
  ASSERT_EQ(book.ask_depth_at(1000000), 0);
  ASSERT_EQ(result.order_result.trades[1].quantity, 10);
  ASSERT_EQ(result.order_result.trades[1].price, 1100000);
  ASSERT_EQ(book.ask_depth_at(1100000), 0);
}

TEST(OrderbookTest, ModifyOrderInPlace) {
  Orderbook book;

  OrderRequest order1 {side::bid, 15, 1000000};
  OrderRequest order2 {side::bid, 15, 1000000};
  book.add_limit_order(order1);
  book.add_limit_order(order2);

  book.modify_order(1, 1000000, 12);

  OrderRequest order3 {side::ask, 12, 1000000};
  auto result = book.add_limit_order(order3);

  ASSERT_EQ(result.trades.size(), 1);
  ASSERT_EQ(result.trades[0].buy_order_id, 1);
}

TEST(OrderbookTest, ModifyOrderIncreaseQty) {
  Orderbook book;

  OrderRequest order1 {side::bid, 15, 1000000};
  OrderRequest order2 {side::bid, 15, 1000000};
  book.add_limit_order(order1);
  book.add_limit_order(order2);

  book.modify_order(1, 1000000, 20);

  OrderRequest order3 {side::ask, 15, 1000000};
  auto result = book.add_limit_order(order3);

  ASSERT_EQ(result.trades.size(), 1);
  ASSERT_EQ(result.trades[0].buy_order_id, 2);
}

TEST(OrderbookTest, ModifyPriceUp) {
  Orderbook book;
  
  OrderRequest order1 {side::bid, 15, 1000000};
  OrderRequest order2 {side::bid, 15, 1000000};
  book.add_limit_order(order1);
  book.add_limit_order(order2);

  book.modify_order(1, 10000000, 100);

  ASSERT_EQ(book.bids_size(), 2);
  ASSERT_EQ(book.best_bid(), 10000000);
}















