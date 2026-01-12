#include <iostream>
#include <thread>
#include <chrono>

using namespace std::chrono_literals;

// Problem 1: Sequential output ordering
void p1_locking();
void p1_lockFree();

// Problem 2: Thread-safe queues
void queue_locking_demo();
void queue_locking_mpsc_demo();
void queue_lockfree_demo();
void queue_lockfree_mpmc_demo();

void problem1() {
  std::cout << "-- locking --" << std::endl;
  p1_locking();

  std::cout << std::endl << std::endl;
  std::this_thread::sleep_for(2s);

  std::cout << "-- lock free --" << std::endl;
  p1_lockFree();
}

void problem2() {
  std::cout << "=== Locking Queue Demo ===" << std::endl;
  queue_locking_demo();

  std::cout << std::endl;
  std::this_thread::sleep_for(1s);

  std::cout << "=== Locking Queue MPSC Demo ===" << std::endl;
  queue_locking_mpsc_demo();

  std::cout << std::endl;
  std::this_thread::sleep_for(1s);

  std::cout << "=== Lock-Free Queue Demo ===" << std::endl;
  queue_lockfree_demo();

  std::cout << std::endl;
  std::this_thread::sleep_for(1s);

  std::cout << "=== Lock-Free Queue MPMC Demo ===" << std::endl;
  queue_lockfree_mpmc_demo();
}

int main() {
    std::cout << "===== Problem 1: Sequential Ordering =====" << std::endl;
    problem1();

    std::cout << std::endl << std::endl;
    std::this_thread::sleep_for(2s);

    std::cout << "===== Problem 2: Thread-Safe Queues =====" << std::endl;
    problem2();

    return 0;
}
