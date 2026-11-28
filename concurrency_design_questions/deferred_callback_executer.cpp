#include <bits/stdc++.h>
using namespace std;

class DeferredExecutor {
private:
  priority_queue<pair<long long, pair<int, function<void()>>>,
                 vector<pair<long long, pair<int, function<void()>>>>,
                 greater<pair<long long, pair<int, function<void()>>>>>
      pq;

  long long starttime = 0;
  mutex mtx;
  condition_variable cv;

  long long getCurrMilliSeconds() {
    auto now = chrono::system_clock::now();
    auto duration = now.time_since_epoch();
    auto milliseconds =
        chrono::duration_cast<chrono::milliseconds>(duration).count();
    return milliseconds;
  }

public:
  DeferredExecutor() { starttime = getCurrMilliSeconds(); }

  void schedule(int delayMillis, int sequence, function<void()> callback) {
    unique_lock<mutex> lock(mtx);
    long long expiry = starttime + delayMillis;

    pq.push({expiry, {sequence, callback}});
    cv.notify_all();
  }

  void runNext() {
    unique_lock<mutex> lock(mtx);
    if (pq.empty()) {
      return;
    }
    cv.wait(lock, [&]() { return pq.top().first < getCurrMilliSeconds; });

    function<void()> task = pq.top().second.second;
    pq.pop();
    lock.unlock();

    task();
  }
};

// For reference, the judge calls your class along these lines. In an
// interview, you can write a driver like this yourself to demonstrate the
// full picture:

int main() {
  DeferredExecutor executor;
  string output;

  executor.schedule(40, 0, [&output]() { output += "C"; });
  executor.schedule(10, 1, [&output]() { output += "B"; });
  executor.schedule(10, 0, [&output]() { output += "A"; });

  executor.runNext();
  executor.runNext();
  executor.runNext();

  // Tasks run in (delay, sequence) order, so this always prints ABC.
  cout << output << endl;
  return 0;
}
