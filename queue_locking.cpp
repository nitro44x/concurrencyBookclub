#include <condition_variable>
#include <iostream>
#include <mutex>
#include <optional>
#include <queue>
#include <thread>
#include <chrono>

using namespace std::chrono_literals;

// Thread-safe queue using mutex and condition variable
template <typename T>
class LockingQueue {
public:
    void push(T value) {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_queue.push(std::move(value));
        m_cv.notify_one();
    }

    // Blocking pop - waits until an element is available
    T pop() {
        std::unique_lock<std::mutex> lock(m_mutex);
        m_cv.wait(lock, [this] { return !m_queue.empty(); });
        T value = std::move(m_queue.front());
        m_queue.pop();
        return value;
    }

    // Non-blocking pop - returns empty optional if queue is empty
    std::optional<T> try_pop() {
        std::lock_guard<std::mutex> lock(m_mutex);
        if (m_queue.empty()) {
            return std::nullopt;
        }
        T value = std::move(m_queue.front());
        m_queue.pop();
        return value;
    }

    bool empty() const {
        std::lock_guard<std::mutex> lock(m_mutex);
        return m_queue.empty();
    }

    size_t size() const {
        std::lock_guard<std::mutex> lock(m_mutex);
        return m_queue.size();
    }

private:
    std::queue<T> m_queue;
    mutable std::mutex m_mutex;
    std::condition_variable m_cv;
};

// Demo: Producer-Consumer pattern
void queue_locking_demo() {
    LockingQueue<int> queue;
    constexpr int NUM_ITEMS = 10;

    // Producer thread
    std::thread producer([&queue]() {
        for (int i = 0; i < NUM_ITEMS; ++i) {
            std::this_thread::sleep_for(100ms); // Simulate work
            queue.push(i);
            std::cout << "Produced: " << i << std::endl;
        }
    });

    // Consumer thread
    std::thread consumer([&queue]() {
        for (int i = 0; i < NUM_ITEMS; ++i) {
            int value = queue.pop();
            std::cout << "Consumed: " << value << std::endl;
        }
    });

    producer.join();
    consumer.join();
}

// Demo: Multiple producers, single consumer
void queue_locking_mpsc_demo() {
    LockingQueue<std::string> queue;
    constexpr int ITEMS_PER_PRODUCER = 5;

    auto producer = [&queue](const std::string& name) {
        for (int i = 0; i < ITEMS_PER_PRODUCER; ++i) {
            std::this_thread::sleep_for(50ms);
            std::string msg = name + "-" + std::to_string(i);
            queue.push(msg);
            std::cout << "Produced: " << msg << std::endl;
        }
    };

    std::thread p1(producer, "P1");
    std::thread p2(producer, "P2");
    std::thread p3(producer, "P3");

    std::thread consumer([&queue]() {
        for (int i = 0; i < ITEMS_PER_PRODUCER * 3; ++i) {
            std::string value = queue.pop();
            std::cout << "Consumed: " << value << std::endl;
        }
    });

    p1.join();
    p2.join();
    p3.join();
    consumer.join();
}
