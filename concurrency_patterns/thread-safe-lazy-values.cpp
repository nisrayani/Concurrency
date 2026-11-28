#include <bits/stdc++.h>
using namespace std;

class LazyValue {
public:
  function<int()> init;
  mutex mtx;
  bool isInvoked;
  int result;

  LazyValue(function<int()> initializer) {
    init = initializer;
    isInvoked = false;
  }

  int get() {
    // cerr << "inside get" << endl;
    if (isInvoked) {
      // cerr << "already invoked" << endl;
      return result;
    }
    unique_lock<mutex> lock(mtx);
    if (isInvoked) {
      // cerr << "already invoked,inide mutexx" << endl;
      return result;
    }
    // cerr << "executing init" << endl;
    result = init();
    // cerr << "result " << result << endl;
    isInvoked = true;
    return result;
  }
};

// For reference,
//     the judge creates and runs threads against your class along these lines,
//     with more threads that all start at the same time to force contention.In
//         an interview,
//     you can write a driver like this yourself to demonstrate the full picture
//     :

int main() {
  int calls = 0;
  LazyValue lazy([&calls] {
    calls++;
    return 42;
  });

  // auto reader = [&lazy] {
  //   for (int i = 0; i < 1000; i++) {
  //     lazy.get();
  //   }
  // };

  // thread first(reader);
  // thread second(reader);

  thread first([&lazy]() {
    cout << lazy.get() << endl;
    return;
  });
  thread second([&lazy]() {
    cout << lazy.get() << endl;
    return;
  });

  first.join();
  second.join();

  // // Every call returns the initialized value, so this always prints 42.
  // cout << lazy.get() << endl;

  // // The initializer runs exactly once across all threads, so this always
  // cout << calls << endl;
  return 0;
}
