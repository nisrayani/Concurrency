#include <bits/stdc++.h>
using namespace std;

class BarberShop {
private:
  int limit;

  int id = 0; // Initialized customer ID counter

  // Queue storing pointers to customer semaphores for waking them up
  queue<binary_semaphore *> customerStatus;

  // Explicit waiting queue to track the IDs of waiting customers
  queue<int> waiting_queue;

  binary_semaphore customerFallbackFinished{0};
  binary_semaphore barberFallbackFinished{0};

  counting_semaphore<> barber_ready{0};

  binary_semaphore barber_lock{1};

  binary_semaphore mtx{1};

public:
  BarberShop(int chairs) { this->limit = chairs; }

  bool customer(function<void()> takeSeat, function<void()> receiveHaircut) {

    mtx.acquire();

    // Check if the waiting room is full based on current queue size
    if (waiting_queue.size() == limit) {
      mtx.release();
      return false;
    }

    // Customer takes a seat in the waiting room
    takeSeat();

    int myId = id;
    id++;

    // Push customer ID into the waiting queue
    waiting_queue.push(myId);
    cerr << "DEBUG: Customer " << myId
         << " took a seat. Waiting queue size: " << waiting_queue.size()
         << endl;

    binary_semaphore status{0};
    customerStatus.push(&status);

    // Notify the barber that a customer is ready
    barber_ready.release();

    mtx.release();

    // Wait until the barber selects this specific customer
    status.acquire();
    cerr << "DEBUG: Customer " << myId << " was selected by the barber."
         << endl;

    // Receive the haircut
    receiveHaircut();

    // Synchronize completion with the barber
    customerFallbackFinished.release();
    barberFallbackFinished.acquire();

    return true;
  }

  void barber(function<void()> cutHair) {
    // Wait until at least one customer is ready
    barber_ready.acquire();

    // acquire barber lock
    barber_lock.acquire();

    mtx.acquire();

    // Pop the customer ID from the waiting queue
    int servedId = waiting_queue.front();
    waiting_queue.pop();
    cerr << "DEBUG: Barber picked customer ID " << servedId
         << " from waiting queue." << endl;

    binary_semaphore *sm = customerStatus.front();
    customerStatus.pop();

    mtx.release();

    // Signal the customer that they have been selected
    sm->release();

    // Perform the haircut
    cutHair();

    // Synchronize completion with the customer
    barberFallbackFinished.release();
    customerFallbackFinished.acquire();

    cerr << "DEBUG: Barber is done with the fallbacks" << servedId << endl;

    barber_lock.release();
  }
};

// For reference,
//     the judge creates one thread per customer and
//         separate barber threads along these lines.In an interview,
//     you can write a driver like this yourself to demonstrate the full picture
//     :

int main() {
  BarberShop shop(4);
  bool admitted[4] = {false, false, false, false};
  int haircuts = 0;

  thread barber([&] {
    for (int i = 0; i < 4; i++) {
      shop.barber([&] { haircuts++; });
    }
  });

  vector<thread> customers;
  for (int i = 0; i < 4; i++) {
    customers.emplace_back(
        [&shop, &admitted, i] { admitted[i] = shop.customer([] {}, [] {}); });
  }

  for (thread &customer : customers) {
    customer.join();
  }
  barber.join();

  int served = 0;
  for (bool wasAdmitted : admitted) {
    if (wasAdmitted) {
      served++;
    }
  }

  // Four chairs fit all four customers,
  // so this always prints admitted=4 haircuts=4.
  cout << "admitted=" << served << " haircuts=" << haircuts << endl;
  return 0;
}
