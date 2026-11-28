
#include <bits/stdc++.h>
using namespace std;

class DiningPhilosophers {
public:
  mutex waiter;
  condition_variable cv;
  vector<bool> isForkAvl;

  DiningPhilosophers() : isForkAvl(5, true) {}

  void wantsToEat(int philosopher, function<void()> pickLeftFork,
                  function<void()> pickRightFork, function<void()> eat,
                  function<void()> putLeftFork, function<void()> putRightFork) {
    int leftfork = philosopher;
    int rightfork = (philosopher + 1) % 5;

    unique_lock<mutex> lock(waiter);
    cv.wait(lock, [this, leftfork, rightfork]() {
      if (isForkAvl[leftfork] && isForkAvl[rightfork]) {
        return true;
      }
      return false;
    });

    isForkAvl[leftfork] = false;
    isForkAvl[rightfork] = false;

    pickLeftFork();
    pickRightFork();

    waiter.unlock();

    eat();

    waiter.lock();

    putLeftFork();
    putRightFork();
    isForkAvl[leftfork] = true;
    isForkAvl[rightfork] = true;
    cv.notify_all();
  }
};

// For reference, the judge creates one thread per philosopher along these
// lines. In an interview, you can write a driver like this yourself to
// demonstrate the full picture:

int main() {
  DiningPhilosophers table;
  int meals[5] = {0, 0, 0, 0, 0};

  auto philosopher = [&](int seat) {
    auto noop = []() {};
    for (int round = 0; round < 100; round++) {
      table.wantsToEat(seat, noop, noop, [&]() { meals[seat]++; }, noop, noop);
    }
  };

  vector<thread> threads;
  for (int seat = 0; seat < 5; seat++) {
    threads.emplace_back(philosopher, seat);
  }
  for (thread &worker : threads) {
    worker.join();
  }

  // Each philosopher eats 100 times, so this always prints 500.
  cout << meals[0] + meals[1] + meals[2] + meals[3] + meals[4] << endl;
  return 0;
}
