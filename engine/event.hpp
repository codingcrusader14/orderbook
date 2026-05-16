#pragma once

#include <cstdint>
#include "../book/order.hpp"

struct EventEngine {
  enum class EventType : uint8_t {
    Submit = 1,
    PartialCancel = 2,
    Delete = 3,
    VisibleExecution = 4,
    HiddenExecution = 5,
    CrossTrade = 6,
    Halt = 7,
  };
  
  double time_; // seconds after midnight with decimal precision of at least millisecond to nano seconds
  EventType event_type_;
  uint64_t order_id_;
  uint64_t share_size_;
  int64_t  price_;
  side     side_; // bid or ask
};
