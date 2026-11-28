#include <bits/stdc++.h>
using namespace std;

class SenatorBus {
private:
  int ticket = 0;
  int capacity;
  int alreadyonBoarded = 0;
  int bus_cnt = 0;
  int allowedTicketLimit = 0;

  bool allOnBoarded = false;

  condition_variable bus_cv;
  condition_variable passenger_cv;

  mutex mtx;

public:
  SenatorBus(int capacity) { this->capacity = capacity; }

  void person(function<void()> boardBus) {
    unique_lock<mutex> lock(mtx);
    ticket++;
    int myTicket = ticket;

    // wait until i am allowed to get into bus
    passenger_cv.wait(lock, [&]() { return myTicket <= allowedTicketLimit; });
    lock.unlock();

    // i can onboard
    boardBus();

    lock.lock();
    if (myTicket == allowedTicketLimit) {
      allOnBoarded = true;
      bus_cv.notify_all();
    }
  }

  void bus(function<void()> arrive, function<void()> depart) {
    unique_lock<mutex> lock(mtx);
    bus_cv.wait(lock, [&]() { return bus_cnt == 0; });

    arrive();

    if (ticket == alreadyonBoarded) {
      depart();
      return;
    }

    bus_cnt++;

    int passengers_waiting_currently = ticket;

    allowedTicketLimit =
        alreadyonBoarded +
        min(passengers_waiting_currently - alreadyonBoarded, capacity);

    passenger_cv.notify_all();

    bus_cv.wait(lock, [&]() { return allOnBoarded; });

    // all are onboarded
    lock.unlock();

    depart();

    lock.lock();

    bus_cnt--;
    alreadyonBoarded = allowedTicketLimit;
    allOnBoarded = false;

    bus_cv.notify_one();
    passenger_cv.notify_all();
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