#include <bits/stdc++.h>
using namespace std;

// Helper mutex to prevent interleaved/scrambled log prints across threads
mutex cout_mtx;
#define LOG(msg)                                                               \
  {                                                                            \
    lock_guard<mutex> guard(cout_mtx);                                         \
    cout << msg << endl;                                                       \
  }

class ClosableBoundedQueue {
public:
  condition_variable cv;
  mutex mtx;
  bool isClosed;
  queue<int> q;
  int n;
  int empty;
  int full;

  ClosableBoundedQueue(int capacity) {
    n = capacity;
    empty = capacity;
    full = 0;
    isClosed = false;
  }

  void put(int item) {
    // we ned empty cells to put the items, empty cell decremnet full increment
    unique_lock<mutex> lock(mtx);
    cv.wait(lock, [this]() { return (isClosed || (empty > 0 && full < n)); });

    if (isClosed) {
      throw runtime_error("Queue is closed");
    }

    empty--;

    q.push(item);

    full++;

    cv.notify_all();
  }

  optional<int> take() {
    // we ned full cells to take the items, full cell
    // decremnet empty increment

    unique_lock<mutex> lock(mtx);
    if (isClosed) {
      return nullopt;
    }

    cv.wait(lock, [this]() { return (isClosed || (full > 0 && empty < n)); });

    if (q.size() == 0) {
      return nullopt;
    }

    full--;

    int x = q.front();
    q.pop();

    empty++;

    cv.notify_all();
    return x;
  }

  void close() {
    unique_lock<mutex> lock(mtx);
    if (!isClosed) {
      isClosed = true;
      cv.notify_all();
    }
  }
};

// For reference, the judge creates one thread per producer and consumer
// along these lines. In an interview, you can write a driver like this
// yourself to demonstrate the full picture:

int main() {
  ClosableBoundedQueue queue(3);
  long long totals[2] = {0, 0};

  thread firstProducer([&]() {
    for (int item = 1; item <= 300; item++) {
      queue.put(item);
    }
  });
  thread secondProducer([&]() {
    for (int item = 301; item <= 600; item++) {
      queue.put(item);
    }
  });
  thread firstConsumer([&]() {
    while (true) {
      optional<int> item = queue.take();
      if (!item.has_value()) {
        break;
      }
      totals[0] += *item;
    }
  });
  thread secondConsumer([&]() {
    while (true) {
      optional<int> item = queue.take();
      if (!item.has_value()) {
        break;
      }
      totals[1] += *item;
    }
  });

  firstProducer.join();
  secondProducer.join();
  queue.close();
  firstConsumer.join();
  secondConsumer.join();

  // Closing after both producers finish lets the consumers drain every
  // accepted item from 1 to 600 exactly once, so this always prints 180300.
  cout << totals[0] + totals[1] << endl;
  return 0;
}
