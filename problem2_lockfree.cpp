#include <atomic>
#include <array>
#include <chrono>
#include <iostream>
#include <thread>
#include <vector>

using namespace std::chrono_literals;

constexpr size_t BUFFER_SIZE_LF = 5;
constexpr int ITEMS_TO_PRODUCE_LF = 10;

// Lock-free ring buffer using atomic indices
std::array<std::atomic<int>, BUFFER_SIZE_LF> g_ringBuffer;
std::atomic<size_t> g_head{0};  // Next position to write
std::atomic<size_t> g_tail{0};  // Next position to read
std::atomic<size_t> g_count{0}; // Current item count

void producer_lockfree(int id) {
  for (int i = 0; i < ITEMS_TO_PRODUCE_LF; ++i) {
    int item = id * 100 + i;

    // Spin until buffer has space
    while (g_count.load() >= BUFFER_SIZE_LF) {
    }

    // Claim a write position
    size_t writePos = g_head.fetch_add(1) % BUFFER_SIZE_LF;
    g_ringBuffer[writePos].store(item);
    g_count.fetch_add(1);

    std::cout << "Producer " << id << " produced: " << item
              << " (count: " << g_count.load() << ")\n";

    std::this_thread::sleep_for(50ms);
  }
}

void consumer_lockfree(int id) {
  for (int i = 0; i < ITEMS_TO_PRODUCE_LF; ++i) {
    // Spin until buffer has items
    while (g_count.load() == 0) {
    }

    // Claim a read position
    size_t readPos = g_tail.fetch_add(1) % BUFFER_SIZE_LF;
    int item = g_ringBuffer[readPos].load();
    g_count.fetch_sub(1);

    std::cout << "Consumer " << id << " consumed: " << item
              << " (count: " << g_count.load() << ")\n";

    std::this_thread::sleep_for(75ms);
  }
}

void p2_lockFree() {
  // Initialize ring buffer
  for (auto& slot : g_ringBuffer) {
    slot.store(0);
  }
  g_head.store(0);
  g_tail.store(0);
  g_count.store(0);

  std::vector<std::thread> threads;

  // Start 2 producers and 2 consumers
  threads.emplace_back(producer_lockfree, 1);
  threads.emplace_back(producer_lockfree, 2);
  threads.emplace_back(consumer_lockfree, 1);
  threads.emplace_back(consumer_lockfree, 2);

  for (auto& t : threads) {
    t.join();
  }
}
