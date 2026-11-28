#include <bits/stdc++.h>
using namespace std;

class ReusableBarrier {
private:
  int parties;

  int round = 0;

  int arrived = 0;

  mutex mtx;

  condition_variable cv;

public:
  ReusableBarrier(int parties) { this->parties = parties; }

  void await() {
    unique_lock<mutex> lock(mtx);

    cv.wait(lock, [&]() { return arrived < parties; });

    int curr_round = round;

    arrived++;

    if (arrived == parties) {
      round++;
      arrived = 0;

      cv.notify_all();
    } else {
      cv.wait(lock, [&]() { return curr_round < round; });
    }
  }
};

int main() {
  ReusableBarrier barrier(3);
  atomic<int> completions(0);

  auto participant = [&]() {
    for (int round = 0; round < 5; round++) {
      barrier.await();
      completions.fetch_add(1);
    }
  };

  thread first(participant);
  thread second(participant);
  thread third(participant);

  first.join();
  second.join();
  third.join();

  // All 3 participants pass the barrier in each of the 5 rounds, so
  // this always prints 15.
  cout << completions.load() << endl;
  return 0;
}
