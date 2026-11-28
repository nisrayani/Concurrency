#include <bits/stdc++.h>
using namespace std;

class Foo {
public:
  binary_semaphore f{1};
  binary_semaphore s{0};
  binary_semaphore t{0};
  Foo() {}

  void first(function<void()> printFirst) {
    f.acquire();
    // printFirst() outputs "first". Do not change or remove this line.
    printFirst();
    f.release();
    s.release();
  }

  void second(function<void()> printSecond) {
    s.acquire();
    // printSecond() outputs "second". Do not change or remove this line.
    printSecond();
    s.release();
    t.release();
  }

  void third(function<void()> printThird) {
    t.acquire();
    // printThird() outputs "third". Do not change or remove this line.
    printThird();
    t.release();
  }
};

// For reference, the judge creates one thread per method (first, second,
// third) along these lines. In an interview, you can write a driver like
// this yourself to demonstrate the full picture:

int main() {
  Foo foo;
  string output;

  thread third([&] { foo.third([&] { output += "third"; }); });
  thread second([&] { foo.second([&] { output += "second"; }); });
  thread first([&] { foo.first([&] { output += "first"; }); });

  third.join();
  second.join();
  first.join();

  // The synchronization enforces the order first, second, third,
  // so this always prints firstsecondthird.
  cout << output << endl;
  return 0;
}
