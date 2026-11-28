#include <bits/stdc++.h>
using namespace std;

class ConcurrentPriorityQueue {
public:
  mutex mtx;
  condition_variable consumer_cv;
  priority_queue<int, vector<int>, greater<int>> pq;
  int waiting_producers = 0;
  int waiting_consumers = 0;

  int producers_inside = 0;
  int consumers_inside = 0;

  ConcurrentPriorityQueue() {}

  void put(int value) {
    // get the access to pq;
    unique_lock<mutex> lock(mtx);
    pq.push(value);
    consumer_cv.notify_one();
  }

  int take() {
    unique_lock<mutex> lock(mtx);
    consumer_cv.wait(lock, [this]() { return pq.size() > 0; });
    int x = pq.top();
    pq.pop();

    consumer_cv.notify_all();

    return x;
  }

  int peek() {
    unique_lock<mutex> lock(mtx);
    if (pq.empty()) {
      return -1;
    }
    return pq.top();
  }

  int size() {
    unique_lock<mutex> lock(mtx);
    return pq.size();
  }
};

// For reference, the judge creates and runs threads against your class
// along these lines, with more threads that all start at the same time
// to force contention. In an interview, you can write a driver like this
// yourself to demonstrate the full picture:

int main() {
  ConcurrentPriorityQueue queue;

  auto producer = [&queue](int start) {
    for (int value = start; value < 1000; value += 2) {
      queue.put(value);
    }
  };

  thread evens(producer, 0);
  thread odds(producer, 1);

  evens.join();
  odds.join();

  int sum = 0;
  for (int i = 0; i < 1000; i++) {
    sum += queue.take();
  }

  // The producers insert 0 through 999 exactly once, so this always prints
  // 499500.
  cout << sum << endl;
  return 0;
}
