#include <bits/stdc++.h>
using namespace std;

class VersionedValueStore {
public:
  mutex mtx;
  condition_variable cv;
  int version;
  int val;

  VersionedValueStore(int initialValue) {
    version = 0;
    val = initialValue;
  }

  vector<int> read() {
    lock_guard<mutex> lock(mtx);

    return {val, version};
  }

  bool tryUpdate(int expectedVersion, function<int(int)> update) {

    if (version != expectedVersion) {
      return false;
    }
    unique_lock<mutex> lock(mtx);
    if (version != expectedVersion) {
      return false;
    }
    int curr_val = val;
    lock.unlock();

    int updated_val = update(curr_val);

    if (expectedVersion != version) {
      return false;
    }
    lock.lock();
    if (expectedVersion != version) {
      return false;
    }

    version = expectedVersion;
    val = updated_val;

    return true;
  }

  void updateExclusive(function<int(int)> update) {
    unique_lock<mutex> lock(mtx);
    int updated_val = update(val);

    version++;
    val = updated_val;
  }
};

// For reference, the judge creates and runs threads against your class
// along these lines, mixing optimistic and exclusive updates. In an
// interview, you can write a driver like this yourself to demonstrate the
// full picture:

int main() {
  VersionedValueStore store(0);

  auto optimistic = [&]() {
    for (int i = 0; i < 500; i++) {
      while (true) {
        vector<int> snapshot = store.read();
        if (store.tryUpdate(snapshot[1], [](int value) { return value + 1; })) {
          break;
        }
      }
    }
  };
  auto exclusive = [&]() {
    for (int i = 0; i < 500; i++) {
      store.updateExclusive([](int value) { return value + 1; });
    }
  };

  thread first(optimistic);
  thread second(exclusive);

  first.join();
  second.join();

  // All 1000 increments commit exactly once, so this always
  // prints 1000 1000.
  vector<int> snapshot = store.read();
  cout << snapshot[0] << " " << snapshot[1] << endl;
  return 0;
}
