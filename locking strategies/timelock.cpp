#include <bits/stdc++.h>

using namespace std;

class TimedLock {
public:
  binary_semaphore sm{1};
  TimedLock() {}

  bool tryRun(function<void()> task, int timeoutMillis) {
    if (sm.try_acquire_for(chrono::milliseconds(timeoutMillis))) {
      try {
        task();
      } catch (...) {
        sm.release();
        throw;
      }
      sm.release();
      return true;
    }
    return false;
  }
};
