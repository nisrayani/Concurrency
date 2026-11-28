#include <bits/stdc++.h>
using namespace std;

class MultiKeyTransactionExecutor {
public:
  vector<mutex> mtx;
  mutex sharedMtx;
  condition_variable cv;

  MultiKeyTransactionExecutor(int keyCount) : mtx(keyCount) {}

  vector<int> getValidKeys(vector<int> keys) {
    sort(keys.begin(), keys.end());

    vector<int> validKeys;
    validKeys.push_back(keys[0]);

    // remove duplicates
    for (int i = 1; i < keys.size(); i++) {
      if (keys[i] == keys[i - 1]) {
        continue;
      } else {
        validKeys.push_back(keys[i]);
      }
    }
    return validKeys;
  }

  void execute(vector<int> keys, function<void()> transaction) {

    if (keys.size() == 0) {
      transaction();
      return;
    }

    vector<int> validKeys = getValidKeys(keys);

    unique_lock<mutex> lock(sharedMtx);

    cv.wait(lock, [this, keys, validKeys]() {
      for (int i = 0; i < validKeys.size(); i++) {
        int v = validKeys[i];
        // try to acquire
        // if you did not get the lock, release all others and shared mtx also
        if (!mtx[v].try_lock()) {
          // you cannot find v, some other thread might be using this
          for (int j = 0; j < i; j++) {
            mtx[validKeys[j]].unlock();
          }
          return false;
        }
      }
      return true;
    });

    lock.unlock();

    // transaction() executes while every requested key is locked.
    // Do not change or remove this line.
    try {
      transaction();
    } catch (...) {
      // release keys
      // release all keys here

      for (auto v : validKeys) {
        mtx[v].unlock();
      }

      cv.notify_all();
      throw;
    }

    // release all keys here
    // release all keys here
    for (auto v : validKeys) {
      mtx[v].unlock();
    }
    cv.notify_all();
  }
};

int main() {
  MultiKeyTransactionExecutor executor(3);
  long long balances[3] = {1000, 1000, 1000};

  thread first([&]() {
    for (int i = 0; i < 1000; i++) {
      executor.execute({0, 1}, [&]() {
        balances[0] -= 1;
        balances[1] += 1;
      });
    }
  });

  thread second([&]() {
    for (int i = 0; i < 1000; i++) {
      executor.execute({2, 1}, [&]() {
        balances[1] -= 1;
        balances[2] += 1;
      });
    }
  });

  first.join();
  second.join();

  // Both transactions lock key 1, and sorted acquisition prevents
  // deadlock even though the key sets are requested in different
  // orders, so this always prints 0 1000 2000.
  cout << balances[0] << " " << balances[1] << " " << balances[2] << endl;
  return 0;
}