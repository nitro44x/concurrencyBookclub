#include <atomic>
#include <iostream>
#include <thread>
#include <chrono>
#include <optional>
#include <vector>

using namespace std::chrono_literals;

// Lock-free queue using atomic operations (Michael-Scott style)
// This is a simplified MPMC (multi-producer, multi-consumer) queue
template <typename T>
class LockFreeQueue {
private:
    struct Node {
        T data;
        std::atomic<Node*> next;

        Node() : next(nullptr) {}
        Node(T value) : data(std::move(value)), next(nullptr) {}
    };

    std::atomic<Node*> m_head;
    std::atomic<Node*> m_tail;

public:
    LockFreeQueue() {
        // Create a dummy node to simplify the algorithm
        Node* dummy = new Node();
        m_head.store(dummy);
        m_tail.store(dummy);
    }

    ~LockFreeQueue() {
        // Clean up remaining nodes
        while (try_pop().has_value()) {}
        // Delete the dummy node
        delete m_head.load();
    }

    // Lock-free push using CAS (Compare-And-Swap)
    void push(T value) {
        Node* newNode = new Node(std::move(value));

        while (true) {
            Node* tail = m_tail.load(std::memory_order_acquire);
            Node* next = tail->next.load(std::memory_order_acquire);

            // Check if tail is still the actual tail
            if (tail == m_tail.load(std::memory_order_acquire)) {
                if (next == nullptr) {
                    // Try to link the new node at the end
                    if (tail->next.compare_exchange_weak(next, newNode,
                            std::memory_order_release, std::memory_order_relaxed)) {
                        // Successfully linked, try to swing tail to the new node
                        m_tail.compare_exchange_strong(tail, newNode,
                            std::memory_order_release, std::memory_order_relaxed);
                        return;
                    }
                } else {
                    // Tail is falling behind, try to advance it
                    m_tail.compare_exchange_weak(tail, next,
                        std::memory_order_release, std::memory_order_relaxed);
                }
            }
        }
    }

    // Lock-free pop using CAS - returns empty optional if queue is empty
    std::optional<T> try_pop() {
        while (true) {
            Node* head = m_head.load(std::memory_order_acquire);
            Node* tail = m_tail.load(std::memory_order_acquire);
            Node* next = head->next.load(std::memory_order_acquire);

            // Check if head is still consistent
            if (head == m_head.load(std::memory_order_acquire)) {
                if (head == tail) {
                    // Queue might be empty or tail is falling behind
                    if (next == nullptr) {
                        // Queue is empty
                        return std::nullopt;
                    }
                    // Tail is falling behind, try to advance it
                    m_tail.compare_exchange_weak(tail, next,
                        std::memory_order_release, std::memory_order_relaxed);
                } else {
                    // Read value before CAS, otherwise another pop might free the node
                    T value = next->data;

                    // Try to swing head to the next node
                    if (m_head.compare_exchange_weak(head, next,
                            std::memory_order_release, std::memory_order_relaxed)) {
                        delete head; // Free old dummy node
                        return value;
                    }
                }
            }
        }
    }

    // Spin-wait pop - keeps trying until an element is available
    T pop() {
        while (true) {
            auto result = try_pop();
            if (result.has_value()) {
                return result.value();
            }
            // Yield to avoid burning CPU cycles
            std::this_thread::yield();
        }
    }

    bool empty() const {
        Node* head = m_head.load(std::memory_order_acquire);
        Node* tail = m_tail.load(std::memory_order_acquire);
        Node* next = head->next.load(std::memory_order_acquire);
        return (head == tail && next == nullptr);
    }
};

// Demo: Producer-Consumer pattern with lock-free queue
void queue_lockfree_demo() {
    LockFreeQueue<int> queue;
    constexpr int NUM_ITEMS = 10;

    // Producer thread
    std::thread producer([&queue]() {
        for (int i = 0; i < NUM_ITEMS; ++i) {
            std::this_thread::sleep_for(100ms); // Simulate work
            queue.push(i);
            std::cout << "Produced (LF): " << i << std::endl;
        }
    });

    // Consumer thread
    std::thread consumer([&queue]() {
        for (int i = 0; i < NUM_ITEMS; ++i) {
            int value = queue.pop();
            std::cout << "Consumed (LF): " << value << std::endl;
        }
    });

    producer.join();
    consumer.join();
}

// Demo: Multiple producers, multiple consumers (stress test)
void queue_lockfree_mpmc_demo() {
    LockFreeQueue<int> queue;
    constexpr int NUM_PRODUCERS = 3;
    constexpr int NUM_CONSUMERS = 2;
    constexpr int ITEMS_PER_PRODUCER = 10;

    std::atomic<int> consumed_count{0};
    std::atomic<int> produced_count{0};

    auto producer = [&](int id) {
        for (int i = 0; i < ITEMS_PER_PRODUCER; ++i) {
            int value = id * 100 + i;
            queue.push(value);
            produced_count.fetch_add(1, std::memory_order_relaxed);
            std::this_thread::sleep_for(10ms);
        }
    };

    auto consumer = [&](int id) {
        while (consumed_count.load(std::memory_order_relaxed) < NUM_PRODUCERS * ITEMS_PER_PRODUCER) {
            auto result = queue.try_pop();
            if (result.has_value()) {
                consumed_count.fetch_add(1, std::memory_order_relaxed);
                std::cout << "Consumer " << id << " got: " << result.value() << std::endl;
            } else {
                std::this_thread::yield();
            }
        }
    };

    std::vector<std::thread> threads;

    // Start producers
    for (int i = 0; i < NUM_PRODUCERS; ++i) {
        threads.emplace_back(producer, i);
    }

    // Start consumers
    for (int i = 0; i < NUM_CONSUMERS; ++i) {
        threads.emplace_back(consumer, i);
    }

    for (auto& t : threads) {
        t.join();
    }

    std::cout << "Total produced: " << produced_count.load() << std::endl;
    std::cout << "Total consumed: " << consumed_count.load() << std::endl;
}
