#include <bits/stdc++.h>
using namespace std;

class Promise {
public:
  int p;
  bool isComplete;
  condition_variable cv;
  mutex mtx;

  Promise() {
    isComplete = false;
    p = 0;
  }

  bool complete(int value) {
    unique_lock<mutex> lock(mtx);
    if (isComplete) {
      return false;
    }

    p = value;
    isComplete = true;
    cv.notify_all();
    return true;
  }

  int get() {
    unique_lock<mutex> lock(mtx);
    cv.wait(lock, [this]() { return isComplete; });

    return p;
  }

  bool isDone() {
    unique_lock<mutex> lock(mtx);

    return isComplete;
  }
};

// For reference, the judge creates and runs threads against your class
// along these lines, with more threads that all start at the same time
// to force contention. In an interview, you can write a driver like this
// yourself to demonstrate the full picture:

int main() {
  Promise promise;
  int seen[3] = {0, 0, 0};

  vector<thread> consumers;
  for (int slot = 0; slot < 3; slot++) {
    consumers.emplace_back([&, slot]() { seen[slot] = promise.get(); });
  }

  promise.complete(7);

  for (thread &consumer : consumers) {
    consumer.join();
  }

  // Every consumer receives the single completed value 7, so this
  // always prints 21.
  cout << seen[0] + seen[1] + seen[2] << endl;
  return 0;
}
