#include <bits/stdc++.h>
using namespace std;

class BarberShop {
private:
  queue<int> waiting_queue;

  int id = 0;

  int selectedCustomerId = -1;

  // not arrived to barber yet, 0- admitted to barber, 2-done with fallbacks;
  int customerStatus = -1;

  bool isBarberActive = false;

  int limit;

  bool customerFallbackFinished = false;
  bool barberFallbackFinished = false;

  condition_variable barber_cv;
  condition_variable customer_cv;

  mutex mtx;

public:
  BarberShop(int chairs) { this->limit = chairs; }

  bool customer(function<void()> takeSeat, function<void()> receiveHaircut) {

    unique_lock<mutex> lock(mtx);

    if (waiting_queue.size() == limit) {
      return false;
    }

    // takes seat in wiating room

    takeSeat();

    int myId = id;

    waiting_queue.push(id);
    id++;

    barber_cv.notify_all();

    customer_cv.wait(lock, [&]() { return selectedCustomerId == myId; });

    cerr << "myId:" << myId << " is admitted by Barber" << endl;

    lock.unlock();

    receiveHaircut();

    lock.lock();
    customerFallbackFinished = true;

    cerr << "myId:" << myId << " is done with my callback" << endl;

    if (barberFallbackFinished && customerStatus != 2) {
      // move the status
      customerStatus = 2; // done;
      barber_cv.notify_all();
    }

    customer_cv.wait(lock, [&]() { return customerStatus == 2; });

    return true;
  }

  void barber(function<void()> cutHair) {
    unique_lock<mutex> lock(mtx);

    barber_cv.wait(
        lock, [&]() { return !isBarberActive && waiting_queue.size() > 0; });

    isBarberActive = true;

    selectedCustomerId = waiting_queue.front();
    waiting_queue.pop();

    // admit this customer
    customerStatus = 0;

    cerr << "atmitted selectedCustomerId:" << selectedCustomerId << endl;

    customer_cv.notify_all();

    lock.unlock();

    cutHair();

    lock.lock();

    barberFallbackFinished = true;

    cerr << "barber is done with its callback for, selectedCustomerId:"
         << selectedCustomerId << endl;

    if (customerFallbackFinished && customerStatus != 2) {
      // move the status
      customerStatus = 2; // done;
      customer_cv.notify_all();
    }

    cerr << "done with selectedCustomerId:" << selectedCustomerId << endl;

    barber_cv.wait(lock, [&]() { return customerStatus == 2; });

    if (isBarberActive) {
      // reset
      isBarberActive = false;
      selectedCustomerId = -1;

      customerFallbackFinished = false;
      barberFallbackFinished = false;
    }

    barber_cv.notify_all();
    customer_cv.notify_all();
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
