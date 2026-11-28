/*
Design a task executor that uses fine-grained locking to coordinate operations
by key.

Implement the KeyedTaskExecutor class:

KeyedTaskExecutor(keyCount) creates an executor for keys from 0 through keyCount
- 1. execute(key, task) waits for exclusive access to key, then invokes task
exactly once before returning. Tasks submitted with the same key must never
overlap. Tasks using different keys must be independent and capable of executing
at the same time; an operation on one key must not be blocked solely because
another key is busy.

The key's lock must remain held for the callback's entire execution. If task
throws an unchecked exception or panics, the lock must still be released and the
original failure must continue to the caller.

Different KeyedTaskExecutor instances must also be independent. No fairness or
same-key ordering policy is required.

The judge creates all caller threads and supplies the callbacks. Standard
concurrency, callback, lock, and thread APIs are preloaded, so you do not need
import, include, package, or using statements.
*/

#include <bits/stdc++.h>
using namespace std;

class KeyedTaskExecutor {
public:
  vector<mutex> mtx;

  KeyedTaskExecutor(int keyCount) : mtx(keyCount) {}

  void execute(int key, function<void()> task) {
    // Lock that particular keyed mutex; automatically released when out of
    // scope, even if task() throws an exception or panics.
    lock_guard<mutex> lock(mtx[key]);
    task();
  }
};

mutex print_mtx;
void task(string threadName, int key) {
  {
    lock_guard<mutex> lock(print_mtx);
    cout << threadName << " (Key " << key << ") is executing task" << endl;
  }

  // Simulate some work / duration so threads overlap
  this_thread::sleep_for(chrono::milliseconds(100));

  {
    lock_guard<mutex> lock(print_mtx);
    cout << threadName << " (Key " << key << ") is completed task" << endl;
  }
}

void taskWorker(string threadName, int key, KeyedTaskExecutor &keytaskexe) {
  keytaskexe.execute(key, [threadName, key]() { task(threadName, key); });
}

int main() {
  int n = 3;
  KeyedTaskExecutor keytaskexe(n);

  // Initialize outer vector with size n (containing empty thread vectors)
  // to avoid copying std::thread objects (which are move-only).
  vector<vector<thread>> keyThreads(n);

  for (int i = 0; i < n; i++) {
    string threadname1 = "[THREAD 1, Key " + to_string(i) + "]";
    string threadname2 = "[THREAD 2, Key " + to_string(i) + "]";

    // Use emplace_back to construct threads in-place
    keyThreads[i].emplace_back(taskWorker, threadname1, i, ref(keytaskexe));
    keyThreads[i].emplace_back(taskWorker, threadname2, i, ref(keytaskexe));
  }

  // Join all threads safely
  for (int i = 0; i < n; i++) {
    for (auto &th : keyThreads[i]) {
      if (th.joinable()) {
        th.join();
      }
    }
  }

  return 0;
}