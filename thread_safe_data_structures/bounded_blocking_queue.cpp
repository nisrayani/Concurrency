#include <bits/stdc++.h>
using namespace std;

class BoundedBlockingQueue {
public:
  queue<int> q;
  int n;

  counting_semaphore<> empty;
  counting_semaphore<> full{0};
  binary_semaphore access{1};

  BoundedBlockingQueue(int capacity) : empty(capacity) { n = capacity; }

  void enqueue(int element) {
    empty.acquire();
    access.acquire();
    q.push(element);
    access.release();
    full.release();
  }

  int dequeue() {
    full.acquire();
    access.acquire();
    int x = q.front();
    q.pop();
    access.release();
    empty.release();
    return x;
  }

  int size() {
    access.acquire();
    int x = q.size();
    access.release();

    return x;
  }
};

// For reference, the judge creates one thread per producer and consumer
// along these lines. In an interview, you can write a driver like this
// yourself to demonstrate the full picture:

int main() {
  BoundedBlockingQueue queue(5);
  long long totals[2] = {0, 0};

  thread firstProducer([&]() {
    for (int value = 1; value <= 300; value++) {
      queue.enqueue(value);
    }
  });
  thread secondProducer([&]() {
    for (int value = 301; value <= 600; value++) {
      queue.enqueue(value);
    }
  });
  thread firstConsumer([&]() {
    for (int count = 0; count < 300; count++) {
      totals[0] += queue.dequeue();
    }
  });
  thread secondConsumer([&]() {
    for (int count = 0; count < 300; count++) {
      totals[1] += queue.dequeue();
    }
  });

  firstProducer.join();
  secondProducer.join();
  firstConsumer.join();
  secondConsumer.join();

  // Every produced value from 1 to 600 is consumed exactly once,
  // so this always prints 180300.
  cout << totals[0] + totals[1] << endl;
  return 0;
}
