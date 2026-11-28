/*
Design a synchronization primitive that coordinates read-only and write
callbacks around a shared resource.

Implement the ReadWriteCoordinator class:

read(readTask) waits for read access and then invokes readTask exactly once.
write(writeTask) waits for write access and then invokes writeTask exactly once.
Any number of read callbacks may execute simultaneously. A write callback must
execute alone: it cannot overlap another writer or any reader using the same
coordinator.

Access lasts for the callback's entire execution. If a callback throws an
unchecked exception or panics, the corresponding access must still be released
and the original failure must continue to the caller.

Different ReadWriteCoordinator instances must be independent. No particular
fairness policy or reader/writer ordering is required.

The judge creates all caller threads and supplies the callbacks. Standard
concurrency, callback, read-write-lock, and thread APIs are preloaded, so you do
not need import, include, package, or using statements.
*/

#include <bits/stdc++.h>

using namespace std;

class ReadWriteCoordinator {
public:
  int readers = 0;
  int writers = 0;
  condition_variable cv;
  mutex mtx;

  ReadWriteCoordinator() {
    int readers = 0;
    int writers = 0;
  }

  void read(function<void()> readTask) {
    unique_lock<mutex> lock(mtx);
    cv.wait(lock, [this]() { return writers == 0; });
    readers++;
    // we can read it, we dont have any writers, so release the lock for other
    // readers
    lock.unlock();

    try {
      readTask();
    } catch (...) {
      lock.lock();
      readers--;
      lock.unlock();
      cv.notify_all();
      throw;
    }

    lock.lock();
    readers--;
    lock.unlock();
    cv.notify_all();
  }

  void write(function<void()> writeTask) {
    unique_lock<mutex> lock(mtx);
    cv.wait(lock, [this]() { return writers == 0 && readers == 0; });
    writers++;

    try {
      writeTask();
    } catch (...) {
      writers--;
      cv.notify_all();
      throw;
    }

    writers--;
    cv.notify_all();
  }
};

void readTask(string threadName) {
  cout << threadName << " Reading the task" << endl;
}

void writeTask(string threadName) {
  cout << threadName << " writing the task" << endl;
}

void readerWorker(string threadName,
                  ReadWriteCoordinator &readwritecordinator) {
  readwritecordinator.read([threadName]() { return readTask(threadName); });
}

void writerWorker(string threadName,
                  ReadWriteCoordinator &readwritecordinator) {
  readwritecordinator.write([threadName]() { return writeTask(threadName); });
}

int main() {
  ReadWriteCoordinator readwritecordinator;
  int n = 5;
  vector<thread> readerThreads;
  vector<thread> writerThreads;

  for (int i = 0; i < n; i++) {
    string threadName = "THREAD " + to_string(i) + "";
    readerThreads.emplace_back(readerWorker, "[READER " + threadName + "]",
                               ref(readwritecordinator));
    writerThreads.emplace_back(writerWorker, "[WRITER " + threadName + "]",
                               ref(readwritecordinator));
  }

  for (int i = 0; i < n; i++) {
    readerThreads[i].join();
    writerThreads[i].join();
  }

  return 0;
}