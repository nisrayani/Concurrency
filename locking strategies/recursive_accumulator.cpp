/*
Design a thread-safe accumulator whose update operation is recursive.

Implement the RecursiveAccumulator class:

addRange(n, onAdd) adds n + (n - 1) + ... + 1 to the accumulated total. After
each individual value is added, it invokes onAdd exactly once. getTotal()
returns the current total. If n <= 0, addRange does nothing and must not invoke
onAdd.

Each call to addRange must be one exclusive operation. Calls using the same
accumulator cannot overlap each other, and getTotal cannot observe a partially
completed range. The intended implementation recursively calls the locked
operation, so languages with reentrant locks may let the same thread acquire the
lock again at every recursive level.

Go's standard mutex is not reentrant. In Go, acquire the mutex once in AddRange,
then perform the recursion in a private helper that assumes the mutex is already
held.

If onAdd throws an unchecked exception or panics, the original failure must
continue to the caller and the lock must still be released. Values added before
the failure remain in the total.

Different RecursiveAccumulator instances must be independent.

The judge creates all caller threads and supplies the callbacks. Standard
concurrency, callback, lock, and thread APIs are preloaded, so you do not need
import, include, package, or using statements.
*/
#include <bits/stdc++.h>

using namespace std;
class RecursiveAccumulator {
private:
  long long total = 0;

  //   i want first call to hold the lock
  // then release the room for others calls with same params to enter the room
  // when all recusrive calls finishes then it come sback to first call we will
  // relaese the lock o the function

  // can be done using semaphores/ condition variables

  mutex mtx;

public:
  RecursiveAccumulator() {}

  void addRecursively(int n, function<void()> onAdd) {
    if (n <= 0)
      return;

    total += n;

    // onAdd() records one completed addition. Do not change or remove this
    // line.
    onAdd();

    addRecursively(n - 1, onAdd);
  }

  void addRange(int n, function<void()> onAdd) {
    unique_lock<mutex> lock(mtx);
    addRecursively(n, onAdd);
  }

  long long getTotal() {
    lock_guard<mutex> lock(mtx);
    return total;
  }
};

int main() {
  RecursiveAccumulator accumulator;
  mutex
      print_mutex; // Prevents interleaved console prints from multiple threads

  // Worker function that accepts a thread name and an initial value of n
  auto worker = [&](string threadName, int startN) {
    for (int i = 0; i < 2; i++) {
      // Track the countdown of n specific to this invocation/thread
      int current_n = startN;

      // Define onAdd dynamically so it captures the thread name and current n
      // state
      auto onAdd = [&, threadName, current_n]() mutable {
        lock_guard<mutex> lock(print_mutex);
        cout << "[" << threadName
             << "] onAdd invoked | current n = " << current_n << endl;
        current_n--;
      };

      {
        lock_guard<mutex> lock(print_mutex);
        cout << "[" << threadName << "] Starting addRange(" << startN << ")"
             << endl;
      }

      accumulator.addRange(startN, onAdd);
    }
  };

  // Launch two threads with distinct names and starting values for n
  thread first(worker, "THREAD-1", 5);
  thread second(worker, "THREAD-2", 4);

  first.join();
  second.join();

  cout << "----------------------------------------" << endl;
  cout << "Final Total: " << accumulator.getTotal() << endl;

  return 0;
}