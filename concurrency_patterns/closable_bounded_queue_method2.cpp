#include <bits/stdc++.h>
using namespace std;

// Helper mutex to prevent interleaved/scrambled log prints across threads
// mutex cout_mtx;
// #define LOG(msg)
// {
//   lock_guard<mutex> guard(cout_mtx);
//   cout << msg << endl;
// }

class ClosableBoundedQueue {
public:
  // segregrate producerrs and consumers queue -> so cv variables for each
  // when producer comes, it will check whether the producers waiting queue is
  // empty if yes, the producer will prodcuer and notifies one consumer with
  // notify_one on consumer queue
  // when consumer comes, it will check whether the
  // consumers waiting queue is empty
  // if yes, the consumer will consume and notifies one producer with
  // notify_one on producer queue

  // now question: what happens when producer produce and consumer consuming at
  // tha very same time?

  // Let's trace what happens with capacity $N = 3$, queue size = 2 (one space
  // left, not empty), and both a producer and consumer arriving at once:The
  // Lock Race:Suppose the consumer wins the mutex first. It enters take(),
  // removes an item, drops the queue size from 2 to 1, calls
  // notFull.notify_one(), and releases the lock.Meanwhile, the producer was
  // blocked waiting for the mutex. The instant the consumer releases it, the
  // producer grabs the mutex, enters put(), checks its predicate (items.size()
  // < capacity || closed), sees that space is available (size is now 1,
  // capacity is 3), pushes its new item, calls notEmpty.notify_one(), and
  // releases the lock.The Net Result:The queue size went from 2 $\rightarrow$ 1
  // $\rightarrow$ 2.Because both operations happened in rapid succession, they
  // didn't collide; they cleanly complemented each other.What if the queue was
  // completely full (capacity = 3, size = 3) when they arrived?The producer
  // would find the queue full, evaluate its notFull.wait(guard, ...) predicate
  // as false, and go to sleep on the notFull condition variable queue.The
  // consumer would acquire the lock, take an item (size drops to 2), call
  // notFull.notify_one(), and release the lock.That notify_one() awakens the
  // sleeping producer, which then acquires the lock and successfully inserts
  // its item.

  // eason of using notify_one instaed of notify_all()
  // as we knoe consuming or producing happens one per unit
  // i.e if a producer produces then we definteintly know atmax only one
  // consumer acn make use of it so we wake up only one consumer thread

  // if we use notify_all here, then when one producer consumers we wake up all
  // consumer threads even though we know only one can use it so lets say there
  // are 50 consumer threads wiating, with notify_all() we are waking up all 50
  // eveytime, 49 goes to sleep again -> huge cpu overhead

  condition_variable prodcuer_cv;
  condition_variable consumer_cv;
  mutex mtx;
  queue<int> q;
  int n;
  bool isClosed;

  ClosableBoundedQueue(int capacity) {
    n = capacity;
    isClosed = true;
  }

  void put(int item) {
    // we ned empty cells to put the items, empty cell decremnet full increment
    unique_lock<mutex> lock(mtx);
    // hey producer check if the queue has space to produce
    prodcuer_cv.wait(lock, [this]() { return (q.size() < n || isClosed); });

    if (isClosed) {
      throw runtime_error("Queue is closed");
    }
    // have space
    // produce
    q.push(item);
    // notify a consumer
    consumer_cv.notify_one();
  }

  optional<int> take() {
    // we ned full cells to take the items, full cell
    // decremnet empty increment

    unique_lock<mutex> lock(mtx);
    // check whether queue is empty, and if empty wait until producer produces
    // something

    consumer_cv.wait(lock, [this]() {
      return (q.size() > 0 || (isClosed && q.size() == 0));
    });

    if (isClosed && q.size() == 0) {
      return nullopt;
    }

    int x = q.front();
    q.pop();

    prodcuer_cv.notify_one();

    return x;
  }

  void close() {
    unique_lock<mutex> lock(mtx);
    // clsoe the queue stop all new producers from producing
    isClosed = true;
    prodcuer_cv.notify_all();
    consumer_cv.notify_all();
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
