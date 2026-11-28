#include <atomic>
#include <chrono>
#include <functional>
#include <iostream>
#include <thread>
#include <vector>

using namespace std;

class FIFOBarbershop {
private:
  queue<int> waiting_queue;

  condition_variable barber_waiting_line;
  condition_variable customer_waiting_line;

  int avl;

  mutex mtx;

  int selected = -1;

int statu

    public : FIFOBarbershop(int n) {
    avl = n;
  }

  void customer(int id, function<void()> getHairCut, function<void()> balk) {
    // Implement customer synchronization
  }

  void barber(function<void()> cutHair) {
    // Implement barber synchronization
  }
};

int main() {
  FIFOBarbershop shop(3); // Total capacity: 3 (1 chair + 2 waiting)
  atomic<int> haircuts(0);
  atomic<int> balks(0);

  vector<thread> threads;

  // 1 Barber serving 4 customers
  threads.emplace_back([&] {
    for (int i = 0; i < 4; i++) {
      shop.barber([&] {
        cout << "Barber cutting hair...\n";
        this_thread::sleep_for(chrono::milliseconds(50));
      });
    }
  });

  // 6 Customers arriving
  for (int i = 1; i <= 6; i++) {
    threads.emplace_back([&, i] {
      shop.customer(
          i,
          [&] {
            haircuts++;
            cout << "Customer " << i << " getting haircut.\n";
          },
          [&] {
            balks++;
            cout << "Customer " << i << " balked.\n";
          });
    });
    this_thread::sleep_for(chrono::milliseconds(10));
  }

  for (auto &t : threads) {
    if (t.joinable())
      t.join();
  }

  cout << "Haircuts: " << haircuts << ", Balks: " << balks << endl;
  return 0;
}