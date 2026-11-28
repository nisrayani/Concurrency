#include <bits/stdc++.h>
using namespace std;

class ClosableBoundedQueue {
private:
  int capacity;

  vector<int> a;

  mutex mtx;

  condition_variable producer_cv;
  condition_variable consumer_cv;

  // head : start of full
  // tail: end+1 of full, new element comes add at tail
  int head;
  int tail;
  int filled = 0;

  bool isShutdown = false;

public:
  ClosableBoundedQueue(int capacity) {
    this->capacity = capacity;
    a.resize(capacity);
    head = 0;
    tail = 0;
  }

  void put(int item) {
    unique_lock<mutex> lock(mtx);
    producer_cv.wait(lock, [&]() { return (filled < capacity) || isShutdown; });
    if (isShutdown) {
      throw runtime_error("queue is closed");
    }

    // add at tail
    a[tail] = item;

    // increment tail and filled
    tail = (tail + 1) % capacity;
    filled++;

    consumer_cv.notify_one();
  }

  optional<int> take() {
    unique_lock<mutex> lock(mtx);
    consumer_cv.wait(
        lock, [&]() { return filled > 0 || (isShutdown && filled == 0); });

    if (isShutdown && filled == 0) {
      return nullopt;
    }

    int x = a[head]; // consume the first one
    filled--;
    head = (head + 1) % capacity;

    producer_cv.notify_one();
    // consumer_cv.notify_one();

    return x;
  }

  void close() {
    unique_lock<mutex> lock(mtx);
    if (isShutdown) {
      return;
    }
    isShutdown = true;
    producer_cv.notify_all();
    consumer_cv.notify_all();
  }
};

int main() {
  ClosableBoundedQueue queue(1);

  // Fill the queue with 7
  queue.put(7);

  // Thread A tries to insert 8 and blocks because capacity = 1
  thread A([&]() {
    cout << "Thread A: Trying to put 8\n";
    queue.put(8);
    cout << "Thread A: put(8) completed\n";
  });

  // Give Thread A time to reach the wait
  this_thread::sleep_for(chrono::milliseconds(100));

  // Close the queue, waking up Thread A
  cout << "Main: Closing queue\n";
  queue.close();

  A.join();

  // Consume the already existing element
  optional<int> item = queue.take();

  if (item.has_value()) {
    cout << "Consumed: " << *item << endl;
  }

  // Queue is closed and empty
  item = queue.take();

  if (!item.has_value()) {
    cout << "Queue is closed and empty\n";
  }

  return 0;
}