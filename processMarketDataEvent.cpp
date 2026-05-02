#include <iostream>

# include "MarketDataEvent.h"


void processMarketDataEvent (const MarketDataEvent& order) {
    /*
    simply prints some of the events (timestamp,
    order_id, side, price, size, action) for verification.
    */

    std::cout << "Timestamp: " << order.ts_event.value_or("null")
              << ", Order ID: " << order.order_id
              << ", Side: " << order.side
              << ", Price: " << (order.price.has_value() ? std::to_string(order.price.value()) : "null")
              << ", Size: " << order.size
              << ", Action: " << order.action
              << '\n';
}
