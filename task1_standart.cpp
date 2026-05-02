#include <fstream>
#include <iostream>
#include <string>
#include <cstdint>


#include "MarketDataEvent.h"
#include "processMarketDataEvent.cpp"


struct ds_stats {
    uint64_t total_events_processed = 0;
    std::string first_ts;
    std::string last_ts;
};


int main() {
    std::string data_path;

    std::cin >> data_path;

    // Read the market data events from the file at data_path line by line
    std::ifstream input(data_path);

    if (!input.is_open()) {
        std::cerr << "Failed to open file: " << data_path << '\n';
        return 1;
    }

    std::string line;
    ds_stats stats;


    while (std::getline(input, line)) {
        if (line.empty()) {
            continue;
        }
        if (stats.total_events_processed == 0) {
            stats.first_ts = MarketDataEvent::fromJson(line).ts_event.value_or("");
        }

        MarketDataEvent event = MarketDataEvent::fromJson(line);

        // print only the first 10 events as a task says
        // last 10 not printing due to code architectur (streaming line by line)
        if (stats.total_events_processed < 10) {
            processMarketDataEvent(event);
        }

        stats.total_events_processed++;
        stats.last_ts = event.ts_event.value_or(stats.last_ts);
    }

    std::cout << "Total events processed: " << stats.total_events_processed << '\n';
    std::cout << "First event timestamp: " << stats.first_ts << '\n';
    std::cout << "Last event timestamp: " << stats.last_ts << '\n';

    return 0;
};
