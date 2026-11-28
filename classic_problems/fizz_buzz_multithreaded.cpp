#include <bits/stdc++.h>
using namespace std;

class FooBar {
private:
  int n;

  binary_semaphore foosm{1};
  binary_semaphore barsm{0};

  int round = 0;

public:
  FooBar(int n) {
    this->n = n;
    round = 0;
  }

  void foo(function<void()> printFoo) {
    while (1) {
      foosm.acquire();
      if (round == n) {
        barsm.release();
        return;
      }
      printFoo();
      barsm.release();
    }
  }

  void bar(function<void()> printBar) {
    while (1) {
      barsm.acquire();
      if (round == n) {
        foosm.release();
        return;
      }
      printBar();
      round++;
      foosm.release();
    }
  }
};

int main() {
  FooBar fooBar(2);

  thread fooThread([&]() { fooBar.foo([]() { cout << "foo"; }); });
  thread barThread([&]() { fooBar.bar([]() { cout << "bar"; }); });

  fooThread.join();
  barThread.join();

  // The handoff enforces strict alternation, so this always
  // prints foobarfoobar.
  cout << endl;
  return 0;
}