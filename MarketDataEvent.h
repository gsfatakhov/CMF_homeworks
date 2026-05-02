#pragma once

#include <cstdint>
#include <optional>
#include <string>


class MarketDataEvent {
public:
    std::optional<std::string> ts_recv; // Databento receive timestamp
    std::optional<std::string> ts_event; // Event timestamp

    int rtype;
    int publisher_id;
    int instrument_id;

    char action;
    char side;

    std::optional<double> price;
    int size;

    int channel_id;
    std::string order_id;

    int flags;
    std::optional<int32_t> ts_in_delta;
    int sequence;

    std::string symbol;

    static MarketDataEvent fromJson(const std::string& json_string);
};
