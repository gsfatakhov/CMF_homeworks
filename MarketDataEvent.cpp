#include "MarketDataEvent.h"

#include <stdexcept>

#include <nlohmann/json.hpp>

using json = nlohmann::json;

namespace {
std::optional<int32_t> getOptionalInt32(const json& value, const std::string& field_name) {
    if (value.is_null()) {
        return std::nullopt;
    }

    if (!value.is_number_integer()) {
        throw std::runtime_error(field_name + " must be a 32-bit signed integer");
    }

    return value.get<int32_t>();
}
}

MarketDataEvent MarketDataEvent::fromJson(const std::string& json_string) {
    json j = json::parse(json_string);

    MarketDataEvent event;

    event.ts_recv = j["ts_recv"].get<std::string>();
    event.ts_event = j["hd"]["ts_event"].get<std::string>();

    event.rtype = j["hd"]["rtype"];
    event.publisher_id = j["hd"]["publisher_id"];
    event.instrument_id = j["hd"]["instrument_id"];

    event.action = j["action"].get<std::string>()[0];
    event.side = j["side"].get<std::string>()[0];

    if (j["price"].is_null()) {
        event.price = std::nullopt;
    } else {
        event.price = std::stod(j["price"].get<std::string>());
    }

    event.size = j["size"];
    event.channel_id = j["channel_id"];
    event.order_id = j["order_id"];

    event.flags = j["flags"];

    event.ts_in_delta = getOptionalInt32(j["ts_in_delta"], "ts_in_delta");
    event.sequence = j["sequence"];

    event.symbol = j["symbol"];

    return event;
}
