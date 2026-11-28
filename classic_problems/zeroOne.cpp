#include <bits/stdc++.h>
using namespace std;

class ZeroEvenOdd {
private:
  int n;
  int i;

  binary_semaphore zerosm{1};
  binary_semaphore oddsm{0};
  binary_semaphore evensm{0};

public:
  ZeroEvenOdd(int n) {
    this->n = n;
    i = 1;
  }

  void zero(function<void(int)> printNumber) {
    while (1) {
      zerosm.acquire();

      if (i > n) {
        // release both
        oddsm.release();
        evensm.release();
        return;
      }
      printNumber(0);
      if (i % 2 == 0) {
        evensm.release();
      } else {
        oddsm.release();
      }
    }
  }

  void even(function<void(int)> printNumber) {
    if (n < 2) {
      // we can never acquire odd semaphore
      return;
    }

    while (1) {
      evensm.acquire();
      if (i > n) {
        return;
      }
      printNumber(i);
      i++;
      if (i > n) {
        zerosm.release();
        return;
      }
      zerosm.release();
    }
  }

  void odd(function<void(int)> printNumber) {

    if (n < 1) {
      // we can never acquire odd semaphore
      return;
    }

    while (1) {
      oddsm.acquire();
      if (i > n) {
        return;
      }
      printNumber(i);
      i++;

      if (i > n) {
        // release both
        // come out of the loop
        zerosm.release();
        return;
      }
      zerosm.release();
    }
  }
};

// For reference, the judge creates one thread per method (zero, even, odd)
// along these lines. In an interview, you can write a driver like this
// yourself to demonstrate the full picture:

int main() {
  ZeroEvenOdd zeroEvenOdd(5);
  string output;
  auto printNumber = [&](int value) { output += to_string(value); };

  thread zero([&] { zeroEvenOdd.zero(printNumber); });
  thread even([&] { zeroEvenOdd.even(printNumber); });
  thread odd([&] { zeroEvenOdd.odd(printNumber); });

  zero.join();
  even.join();
  odd.join();

  // The handoff protocol fixes the callback order,
  // so this always prints 0102030405.
  cout << output << endl;
  return 0;
}
