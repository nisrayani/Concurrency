/*Design a reusable concurrency limiter that allows at most a fixed number of
callbacks to execute simultaneously.

Implement the ConcurrencyLimiter class:

ConcurrencyLimiter(maxConcurrent) creates a limiter containing maxConcurrent
permits. run(task) waits for one permit, executes task, and releases the permit
when the task finishes. At most maxConcurrent callbacks passed to the same
limiter may be executing at once. A caller for which no permit is available must
block until another callback releases one.

Permits must be reusable across any number of calls. The permit must also be
released if the callback throws an unchecked exception or panics; the original
failure should continue to the caller after cleanup.

Different ConcurrencyLimiter instances must have independent permit pools.

The judge creates all caller threads and supplies the callbacks. Standard
concurrency, callback, and thread APIs are preloaded, so you do not need import,
include, or using statements.
*/

#include <bits/stdc++.h>

using namespace std;

class ConcurrencyLimiter {
public:
  counting_semaphore<> permits;
  ConcurrencyLimiter(int maxConcurrent) : permits(maxConcurrent) {}

  void run(function<void()> task) {
    permits.acquire();
    task();
    permits.release();
  }
};

mutex print_mtx;

void task(string threadname) {
  {
    lock_guard<mutex> lk(print_mtx);
    cout << threadname << " ACQUIRED permit and started executing.\n";
  }

  // Simulate doing work (hold the permit for 100ms)
  this_thread::sleep_for(chrono::milliseconds(100));

  {
    lock_guard<mutex> lk(print_mtx);
    cout << threadname << " FINISHED task and released permit.\n";
  }
}

void worker(string threadname, ConcurrencyLimiter &concurrenylimiter) {
  concurrenylimiter.run([threadname]() { return task(threadname); });
}

int main() {
  ConcurrencyLimiter concurrenylimiter(3);

  // thread t1(worker, "[THREAD 1]", ref(concurrenylimiter));
  // thread t2(worker, "[THREAD 2]", ref(concurrenylimiter));
  // thread t3(worker, "[THREAD 3]", ref(concurrenylimiter));
  // thread t4(worker, "[THREAD 4]", ref(concurrenylimiter));
  // thread t5(worker, "[THREAD 5]", ref(concurrenylimiter));

  // t1.join();
  // t2.join();
  // t3.join();
  // t4.join();
  // t5.join();
  int n = 5;
  vector<thread> threads;

  for (int i = 0; i < n; i++) {
    string threadname = "[THREAD " + to_string(i) + "]";
    threads.emplace_back(worker, threadname, ref(concurrenylimiter));
  }

  for (int i = 0; i < n; i++) {
    threads[i].join();
  }

  return 0;
}
