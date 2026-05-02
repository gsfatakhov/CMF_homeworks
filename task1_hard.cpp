#include <algorithm>
#include <chrono>
#include <condition_variable>
#include <cstdint>
#include <deque>
#include <exception>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <memory>
#include <mutex>
#include <queue>
#include <string>
#include <thread>
#include <vector>

#include "MarketDataEvent.h"
#include "processMarketDataEvent.cpp"

namespace fs = std::filesystem;

constexpr size_t QUEUE_CAPACITY = 4096;

template <typename T>
class BlockingQueue {
public:
    explicit BlockingQueue(size_t capacity) : capacity_(capacity) {}

    void push(T value) {
        std::unique_lock<std::mutex> lock(mutex_);
        not_full_.wait(lock, [&]() {
            return closed_ || queue_.size() < capacity_;
        });

        if (closed_) {
            return;
        }

        queue_.push_back(std::move(value));
        not_empty_.notify_one();
    }

    bool pop(T& value) {
        std::unique_lock<std::mutex> lock(mutex_);
        not_empty_.wait(lock, [&]() {
            return closed_ || !queue_.empty();
        });

        if (queue_.empty()) {
            return false;
        }

        value = std::move(queue_.front());
        queue_.pop_front();
        not_full_.notify_one();
        return true;
    }

    void close() {
        {
            std::lock_guard<std::mutex> lock(mutex_);
            closed_ = true;
        }
        not_empty_.notify_all();
        not_full_.notify_all();
    }

private:
    size_t capacity_;
    std::deque<T> queue_;
    std::mutex mutex_;
    std::condition_variable not_empty_;
    std::condition_variable not_full_;
    bool closed_ = false;
};

using EventQueue = BlockingQueue<MarketDataEvent>;
using EventQueuePtr = std::shared_ptr<EventQueue>;

struct BenchmarkResult {
    uint64_t total_messages = 0;
    double seconds = 0.0;
    double throughput = 0.0;
};

struct ErrorState {
    std::mutex mutex;
    std::exception_ptr error = nullptr;

    void capture() {
        std::lock_guard<std::mutex> lock(mutex);
        if (error == nullptr) {
            error = std::current_exception();
        }
    }

    void rethrowIfAny() {
        if (error != nullptr) {
            std::rethrow_exception(error);
        }
    }
};

bool earlierEvent(const MarketDataEvent& lhs, const MarketDataEvent& rhs) {
    return lhs.ts_event.value_or("") < rhs.ts_event.value_or("");
}

std::vector<fs::path> listJsonFiles(const fs::path& folder) {
    std::vector<fs::path> files;

    for (const auto& entry : fs::directory_iterator(folder)) {
        const std::string filename = entry.path().filename().string();
        if (entry.is_regular_file() && filename.ends_with(".mbo.json")) {
            files.push_back(entry.path());
        }
    }

    std::sort(files.begin(), files.end());
    return files;
}

std::vector<EventQueuePtr> makeQueues(size_t count) {
    std::vector<EventQueuePtr> queues;
    queues.reserve(count);

    for (size_t i = 0; i < count; ++i) {
        queues.push_back(std::make_shared<EventQueue>(QUEUE_CAPACITY));
    }

    return queues;
}

void produceFile(const fs::path& path, const EventQueuePtr& output) {
    std::ifstream input(path);
    if (!input.is_open()) {
        throw std::runtime_error("Failed to open file: " + path.string());
    }

    std::string line;
    uint64_t line_number = 0;

    while (std::getline(input, line)) {
        ++line_number;
        if (line.empty()) {
            continue;
        }

        try {
            output->push(MarketDataEvent::fromJson(line));
        } catch (const std::exception& error) {
            throw std::runtime_error(
                path.string()
                + ":"
                + std::to_string(line_number)
                + ": "
                + error.what()
            );
        }
    }
}

std::vector<std::thread> startProducers(
    const std::vector<fs::path>& files,
    const std::vector<EventQueuePtr>& outputs,
    ErrorState& errors
) {
    std::vector<std::thread> producers;
    producers.reserve(files.size());

    for (size_t i = 0; i < files.size(); ++i) {
        producers.emplace_back([&, i]() {
            try {
                produceFile(files[i], outputs[i]);
            } catch (...) {
                errors.capture();
            }
            outputs[i]->close();
        });
    }

    return producers;
}

void joinAll(std::vector<std::thread>& threads) {
    for (auto& thread : threads) {
        if (thread.joinable()) {
            thread.join();
        }
    }
}

void flatMergeQueues(const std::vector<EventQueuePtr>& inputs, const EventQueuePtr& output) {
    struct QueueItem {
        MarketDataEvent event;
        size_t input_index;
    };

    struct Compare {
        bool operator()(const QueueItem& lhs, const QueueItem& rhs) const {
            const std::string lhs_ts = lhs.event.ts_event.value_or("");
            const std::string rhs_ts = rhs.event.ts_event.value_or("");

            if (lhs_ts == rhs_ts) {
                return lhs.input_index > rhs.input_index;
            }

            return lhs_ts > rhs_ts;
        }
    };

    std::priority_queue<QueueItem, std::vector<QueueItem>, Compare> pending;

    for (size_t i = 0; i < inputs.size(); ++i) {
        MarketDataEvent event;
        if (inputs[i]->pop(event)) {
            pending.push({std::move(event), i});
        }
    }

    while (!pending.empty()) {
        QueueItem current = pending.top();
        pending.pop();

        const size_t input_index = current.input_index;
        output->push(std::move(current.event));

        MarketDataEvent next_event;
        if (inputs[input_index]->pop(next_event)) {
            pending.push({std::move(next_event), input_index});
        }
    }

    output->close();
}

void mergeTwoQueues(const EventQueuePtr& left, const EventQueuePtr& right, const EventQueuePtr& output) {
    MarketDataEvent left_event;
    MarketDataEvent right_event;
    bool has_left = left->pop(left_event);
    bool has_right = right->pop(right_event);

    while (has_left && has_right) {
        if (earlierEvent(left_event, right_event)) {
            output->push(std::move(left_event));
            has_left = left->pop(left_event);
        } else {
            output->push(std::move(right_event));
            has_right = right->pop(right_event);
        }
    }

    while (has_left) {
        output->push(std::move(left_event));
        has_left = left->pop(left_event);
    }

    while (has_right) {
        output->push(std::move(right_event));
        has_right = right->pop(right_event);
    }

    output->close();
}

EventQueuePtr startHierarchyMergers(
    std::vector<EventQueuePtr> current_level,
    std::vector<std::thread>& mergers
) {
    while (current_level.size() > 1) {
        std::vector<EventQueuePtr> next_level;

        for (size_t i = 0; i < current_level.size(); i += 2) {
            if (i + 1 == current_level.size()) {
                next_level.push_back(current_level[i]);
                continue;
            }

            auto output = std::make_shared<EventQueue>(QUEUE_CAPACITY);
            mergers.emplace_back(mergeTwoQueues, current_level[i], current_level[i + 1], output);
            next_level.push_back(output);
        }

        current_level = std::move(next_level);
    }

    return current_level.front();
}

uint64_t dispatchEvents(const EventQueuePtr& input) {
    uint64_t count = 0;
    std::deque<MarketDataEvent> last_events;
    MarketDataEvent event;

    std::cout << "First 10 events:\n";

    while (input->pop(event)) {
        if (count < 10) {
            processMarketDataEvent(event);
        }

        if (last_events.size() == 10) {
            last_events.pop_front();
        }
        last_events.push_back(event);

        ++count;
    }

    if (count > 10) {
        std::cout << "Last 10 events:\n";
        for (const auto& last_event : last_events) {
            processMarketDataEvent(last_event);
        }
    }

    return count;
}

BenchmarkResult runFlatBenchmark(const std::vector<fs::path>& files) {
    ErrorState errors;
    const auto input_queues = makeQueues(files.size());
    const auto output_queue = std::make_shared<EventQueue>(QUEUE_CAPACITY);

    const auto start = std::chrono::steady_clock::now();

    auto producers = startProducers(files, input_queues, errors);
    std::thread merger(flatMergeQueues, input_queues, output_queue);

    uint64_t total_messages = 0;
    std::thread dispatcher([&]() {
        total_messages = dispatchEvents(output_queue);
    });

    joinAll(producers);
    merger.join();
    dispatcher.join();
    errors.rethrowIfAny();

    const auto finish = std::chrono::steady_clock::now();
    const double seconds = std::chrono::duration<double>(finish - start).count();
    const double throughput = seconds > 0.0 ? total_messages / seconds : 0.0;

    return {total_messages, seconds, throughput};
}

BenchmarkResult runHierarchyBenchmark(const std::vector<fs::path>& files) {
    ErrorState errors;
    const auto input_queues = makeQueues(files.size());
    std::vector<std::thread> merger_threads;

    const auto start = std::chrono::steady_clock::now();

    auto producers = startProducers(files, input_queues, errors);
    const auto output_queue = startHierarchyMergers(input_queues, merger_threads);

    uint64_t total_messages = 0;
    std::thread dispatcher([&]() {
        total_messages = dispatchEvents(output_queue);
    });

    joinAll(producers);
    joinAll(merger_threads);
    dispatcher.join();
    errors.rethrowIfAny();

    const auto finish = std::chrono::steady_clock::now();
    const double seconds = std::chrono::duration<double>(finish - start).count();
    const double throughput = seconds > 0.0 ? total_messages / seconds : 0.0;

    return {total_messages, seconds, throughput};
}

void printBenchmark(const std::string& name, const BenchmarkResult& result) {
    std::cout << name << " messages: " << result.total_messages << '\n';
    std::cout << name << " seconds: " << result.seconds << '\n';
    std::cout << name << " throughput: " << result.throughput << " messages/sec\n";
}

int main(int argc, char* argv[]) {
    if (argc != 2) {
        std::cerr << "Usage: " << argv[0] << " <folder_with_ndjson_files>\n";
        return 1;
    }

    const fs::path folder = argv[1];
    const auto files = listJsonFiles(folder);

    if (files.empty()) {
        std::cerr << "No .mbo.json files found in folder: " << folder << '\n';
        return 1;
    }

    std::cout << "Files: " << files.size() << '\n';

    const auto flat_result = runFlatBenchmark(files);
    printBenchmark("Flat merger", flat_result);

    const auto hierarchy_result = runHierarchyBenchmark(files);
    printBenchmark("Hierarchy merger", hierarchy_result);

    return 0;
}
