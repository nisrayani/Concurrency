#include <bits/stdc++.h>
using namespace std;

class SenatorBus {
private:
  int passengers_waiting = 0;
  int passengers_inside = 0;

  int bus_cnt = 0;

  int capacity;

  condition_variable passenger_cv;
  condition_variable bus_cv;

  mutex mtx;

public:
  SenatorBus(int capacity) { this->capacity = capacity; }

  void person(function<void()> boardBus) {
    unique_lock<mutex> lock(mtx);
    // wait until previous bus leave
    passenger_cv.wait(
        lock, [&]() { return bus_cnt == 0 && passengers_waiting < capacity; });
    passengers_waiting++;

    // wait for bus to arrive, and make sure there are less passengers than
    // capcity inside the bus
    passenger_cv.wait(
        lock, [&]() { return bus_cnt == 1 && passengers_inside < capacity; });
    // move on to bus
    passengers_waiting--;
    passengers_inside++;
    // notify other threads that one passenger got added, if there are capacity
    // passengers
    passenger_cv.notify_all();

    boardBus();

    if (passengers_waiting == 0) {
      bus_cv.notify_all();
    }
  }

  void bus(function<void()> arrive, function<void()> depart) {

    unique_lock<mutex> lock(mtx);
    if (passengers_waiting == 0) {
      return;
    }

    // wait until previous bus leave
    bus_cv.wait(lock, [&]() { return bus_cnt == 0; });
    // arrive
    bus_cnt++;
    arrive();
    passenger_cv.notify_all();

    // all passengers boarded
    bus_cv.wait(lock, [&]() { return passengers_waiting == 0; });

    // leave
    bus_cnt--;
    passengers_inside = 0;
    passenger_cv.notify_all();
    bus_cv.notify_one();
  }
};

int main() {
  // Using a smaller capacity (e.g., 5) for easier testing of overflow behavior
  SenatorBus busStop(5);

  // Spawn a bus thread that runs a few bus cycles
  thread bus_thread([&]() {
    for (int i = 1; i <= 3; ++i) {
      this_thread::sleep_for(chrono::milliseconds(300));
      cout << "\n--- Bus #" << i << " arriving ---" << endl;
      busStop.bus(
          []() { cout << "[Bus] Arrived at the stop. Boarding begins.\n"; },
          []() { cout << "[Bus] Departed from the stop.\n"; });
    }
  });

  // Spawn multiple passenger threads arriving at staggered times
  vector<thread> passengers;
  for (int i = 1; i <= 15; ++i) {
    passengers.emplace_back([&busStop, i]() {
      // Stagger arrivals so some arrive before the bus and some while boarding
      this_thread::sleep_for(chrono::milliseconds(i * 40));
      cout << "Passenger " << i << " arrived at the bus stop.\n";

      busStop.person([i]() {
        cout << "    -> Passenger " << i << " successfully boarded.\n";
      });
    });
  }

  // Wait for all passengers to finish
  for (auto &t : passengers) {
    t.join();
  }

  // Wait for the bus thread to finish
  bus_thread.join();

  cout << "\nAll simulation threads completed." << endl;
  return 0;
}