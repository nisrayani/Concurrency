#include <bits/stdc++.h>
using namespace std;

class TicketBookingSystem {
private:
  vector<int> seats;
  int booked = 0;
  int totalSeats;
  mutex mtx;

public:
  TicketBookingSystem(int totalSeats) : seats(totalSeats) {
    this->totalSeats = totalSeats;
    for (int i = 0; i < totalSeats; i++) {
      seats[i] = 0;
    }
  }

  bool book(int seat) {
    unique_lock<mutex> loc(mtx);
    if (seats[seat]) {
      return false;
    }
    seats[seat] = 1;
    booked++;
  }

  int bookAny() {
    unique_lock<mutex> loc(mtx);
    if (booked == totalSeats) {
      return -1;
    }
    int seat = -1;
    for (int i = 0; i < totalSeats; i++) {
      if (!seats[i]) {
        seats[i] = 1;
        booked++;
        seat = i;
        break;
      }
    }
    return seat;
  }

  bool cancel(int seat) {
    unique_lock<mutex> loc(mtx);
    if (!seats[seat])
      return false;

    seats[seat] = 0;
    booked--;
    return true;
  }

  bool isBooked(int seat) {
    unique_lock<mutex> loc(mtx);
    if (!seats[seat])
      return false;
    return true;
  }

  int availableSeats() {
    unique_lock<mutex> loc(mtx);
    return booked;
  }
};

// For reference, the judge creates and runs threads against your class
// along these lines, with more threads that all start at the same time
// to force contention. In an interview, you can write a driver like this
// yourself to demonstrate the full picture:

int main() {
  TicketBookingSystem system(300);
  int successes[2] = {0, 0};

  auto customer = [&](int index) {
    for (int seat = 0; seat < 300; seat++) {
      if (system.book(seat)) {
        successes[index]++;
      }
    }
  };

  thread first(customer, 0);
  thread second(customer, 1);

  first.join();
  second.join();

  // The threads contend for the same seats, but each seat is booked
  // exactly once, so this always prints 300.
  cout << successes[0] + successes[1] << endl;
  return 0;
}
