#include <bits/stdc++.h>
using namespace std;

/* Implement the TwoKeyTaskExecutor class:

TwoKeyTaskExecutor(keyCount) creates an executor for keys from 0 through
keyCount - 1. execute(firstKey, secondKey, task) waits until it owns both
requested keys, invokes task exactly once while holding them, then returns. Two
callbacks must not overlap if their key pairs share either key. Callbacks whose
key pairs are disjoint must be independent and capable of executing at the same
time.

Callers may provide the keys in any order. Requests such as (1, 2) and (2, 1)
must never deadlock. Acquire distinct keys in one consistent global order, such
as the smaller key before the larger key.

If both arguments contain the same key, acquire that key only once. The
implementation must work with non-reentrant locks.

If task throws an unchecked exception or panics, both locks must still be
released and the original failure must continue to the caller. Different
executor instances must be independent. No fairness or execution-order policy is
required.

The judge creates all caller threads and supplies the callbacks. Standard
concurrency, callback, lock, and thread APIs are preloaded, so you do not need
import, include, package, or using statements
*/

class TwoKeyTaskExecutor
{
public:
  vector<mutex> mtx;
  mutex sharedmtx;
  condition_variable cv;

  TwoKeyTaskExecutor(int keyCount) : mtx(keyCount) {}

  void execute(int firstKey, int secondKey, function<void()> task)
  {

    vector<int> validNeededkeys;
    if (firstKey > secondKey)
    {
      swap(firstKey, secondKey);
    }

    validNeededkeys.push_back(firstKey);
    if (firstKey != secondKey)
    {
      validNeededkeys.push_back(secondKey);
    }

    // try to acquire both locks
    unique_lock<mutex> lock(sharedmtx);
    cv.wait(lock, [this, &validNeededkeys]()
            {
      for (int i = 0; i < validNeededkeys.size(); i++) {
        int key = validNeededkeys[i];
        // try to acquire that lock
        if (!mtx[key].try_lock()) {
          // unlock prev
          for (int j = 0; j < i; j++) {
            mtx[validNeededkeys[j]].unlock();
          }
          return false;
        }
      }
      return true; });

    // we have got both all keys lock
    lock.unlock();

    try
    {
      // task() executes while both keys are locked. Do not change or remove
      // this line.
      task();
    }
    catch (...)
    {
      for (int i = 0; i < validNeededkeys.size(); i++)
      {
        int key = validNeededkeys[i];
        mtx[key].unlock();
      }
      cv.notify_all();
      throw;
    }

    for (int i = 0; i < validNeededkeys.size(); i++)
    {
      int key = validNeededkeys[i];
      mtx[key].unlock();
    }
    cv.notify_all();
  }
};

// For reference, the judge creates and runs threads against your class
// along these lines, with more threads that all start at the same time
// to force contention. In an interview, you can write a driver like this
// yourself to demonstrate the full picture:

void task(string threadname, int firstKey, int secondKey)
{
  cout << threadname << " is exeuting task for " << firstKey << " " << secondKey
       << endl;
}

void worker(string threadname, TwoKeyTaskExecutor &executor, int firstKey,
            int secondKey)
{
  executor.execute(firstKey, secondKey, [threadname, firstKey, secondKey]()
                   { return task(threadname, firstKey, secondKey); });
}

int main()
{
  TwoKeyTaskExecutor executor(4);
  int counter = 0;

  // auto worker = [&executor, &counter](int firstKey, int secondKey) {
  //   for (int i = 0; i < 1000; i++) {
  //     executor.execute(firstKey, secondKey, [&counter]() { counter++; });
  //   }
  // };

  // thread first(worker, 1, 2);
  // thread second(worker, 2, 1);

  thread first(worker, "[THREAD 1]", ref(executor), 0, 1);
  thread second(worker, "[THREAD 2]", ref(executor), 2, 3);

  first.join();
  second.join();

  // Both pairs lock key 1 before key 2, so the increments serialize
  // without deadlock and this always prints 2000.
  cout << counter << endl;
  return 0;
}
