#include <chrono>
#include <condition_variable>
#include <iostream>
#include <mutex>
#include <queue>
#include <thread>
#include <vector>

using namespace std::chrono_literals;

constexpr size_t BUFFER_SIZE = 5;
constexpr int ITEMS_TO_PRODUCE = 10;

std::queue<int> g_buffer;
std::mutex g_bufferMux;
std::condition_variable g_notFull;
std::condition_variable g_notEmpty;

void producer(int id) {
  for (int i = 0; i < ITEMS_TO_PRODUCE; ++i) {
    int item = id * 100 + i;

    std::unique_lock<std::mutex> lock(g_bufferMux);
    g_notFull.wait(lock, []() { return g_buffer.size() < BUFFER_SIZE; });

    g_buffer.push(item);
    std::cout << "Producer " << id << " produced: " << item
              << " (buffer size: " << g_buffer.size() << ")\n";

    lock.unlock();
    g_notEmpty.notify_one();

    std::this_thread::sleep_for(50ms);
  }
}

void consumer(int id) {
  for (int i = 0; i < ITEMS_TO_PRODUCE; ++i) {
    std::unique_lock<std::mutex> lock(g_bufferMux);
    g_notEmpty.wait(lock, []() { return !g_buffer.empty(); });

    int item = g_buffer.front();
    g_buffer.pop();
    std::cout << "Consumer " << id << " consumed: " << item
              << " (buffer size: " << g_buffer.size() << ")\n";

    lock.unlock();
    g_notFull.notify_one();

    std::this_thread::sleep_for(75ms);
  }
}

void p2_locking() {
  std::vector<std::thread> threads;

  // Start 2 producers and 2 consumers
  threads.emplace_back(producer, 1);
  threads.emplace_back(producer, 2);
  threads.emplace_back(consumer, 1);
  threads.emplace_back(consumer, 2);

  for (auto& t : threads) {
    t.join();
  }
}
