
#include <bits/stdc++.h>
using namespace std;

class AutoResetSignal {
public:
  bool canpermit;
  mutex mtx;
  condition_variable cv;

  AutoResetSignal(bool initiallySignaled) { canpermit = initiallySignaled; }

  void wait() {
    unique_lock<mutex> lock(mtx);
    cv.wait(lock, [this]() { return canpermit; });

    canpermit = false;
    return;
  }

  void signal() {
    unique_lock<mutex> lock(mtx);
    if (canpermit)
      return;
    canpermit = true;
    cv.notify_one();
  }
};

// For reference, the judge creates waiter threads that block on the signal
// and releases them one at a time along these lines. In an interview, you
// can write a driver like this yourself to demonstrate the full picture:

int main() {
  AutoResetSignal pingTurn(true);
  AutoResetSignal pongTurn(false);

  thread pinger([&]() {
    for (int round = 0; round < 3; round++) {
      pingTurn.wait();
      cout << "ping" << endl;
      pongTurn.signal();
    }
  });
  thread ponger([&]() {
    for (int round = 0; round < 3; round++) {
      pongTurn.wait();
      cout << "pong" << endl;
      pingTurn.signal();
    }
  });

  pinger.join();
  ponger.join();

  // Each signal releases exactly one waiter and then resets, so this
  // always prints ping and pong alternating: ping, pong, ping, pong,
  // ping, pong.
  return 0;
}
