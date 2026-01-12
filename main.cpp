#include <iostream>
#include <thread>
#include <chrono>

using namespace std::chrono_literals;

void p1_locking();
void p1_lockFree();
void p2_locking();
void p2_lockFree();

void problem1() {
  std::cout << "-- locking --" << std::endl;
  void p1_locking();
  p1_locking();

  std::cout << std::endl << std::endl;
  std::this_thread::sleep_for(2s);

  std::cout << "-- lock free --" << std::endl;
  p1_lockFree();
}

void problem2() {
  std::cout << "-- locking --" << std::endl;
  p2_locking();

  std::cout << std::endl << std::endl;
  std::this_thread::sleep_for(2s);

  std::cout << "-- lock free --" << std::endl;
  p2_lockFree();
}

int main() {
    std::cout << "Problem 1: Print in Order" << std::endl;
    problem1();

    std::cout << std::endl << std::endl;
    std::this_thread::sleep_for(2s);

    std::cout << "Problem 2: Producer-Consumer" << std::endl;
    problem2();
}