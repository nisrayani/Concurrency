#include <bits/stdc++.h>
using namespace std;

class ConcurrentHashMap {
public:
  vector<mutex> mtx;
  int stripeCount;
  vector<map<int, int>> bucket;

  ConcurrentHashMap(int stripeCount) : mtx(stripeCount), bucket(stripeCount) {
    this->stripeCount = stripeCount;
  }

  void put(int key, int value) {
    int hash = ((key % stripeCount) + stripeCount) % stripeCount;

    mtx[hash].lock();

    bucket[hash][key] = value;

    mtx[hash].unlock();
  }

  int get(int key) {
    int hash = ((key % stripeCount) + stripeCount) % stripeCount;

    mtx[hash].lock();

    if (bucket[hash].find(key) == bucket[hash].end()) {
      mtx[hash].unlock();

      return -1;
    }

    int x = bucket[hash][key];

    mtx[hash].unlock();

    return x;
  }

  void remove(int key) {
    int hash = ((key % stripeCount) + stripeCount) %
               stripeCount; // wait until you acquire hte loc

    mtx[hash].lock();

    if (bucket[hash].find(key) == bucket[hash].end()) {
      mtx[hash].unlock();

      return;
    }

    bucket[hash].erase(bucket[hash].find(key));

    mtx[hash].unlock();
  }

  int increment(int key, int delta) {
    int hash = ((key % stripeCount) + stripeCount) %
               stripeCount; // wait until you acquire hte lock

    mtx[hash].lock();

    cerr << "inside increment hash:" << hash << endl;

    bucket[hash][key] += delta;

    int x = bucket[hash][key];

    mtx[hash].unlock();

    return x;
  }

  int size() {
    int x;

    for (int i = 0; i < stripeCount; i++) {
      mtx[i].lock();
    }

    x = 0;
    for (int i = 0; i < stripeCount; i++) {
      x += bucket[i].size();
    }

    for (int i = 0; i < stripeCount; i++) {
      mtx[i].unlock();
    }

    return x;
  }
};

// For reference, the judge creates and runs threads against your class
// along these lines, with more threads that all start at the same time
// to force contention. In an interview, you can write a driver like this
// yourself to demonstrate the full picture:

int main() {
  ConcurrentHashMap table(8);

  auto worker = [&table]() {
    for (int i = 0; i < 10; i++) {
      table.increment(-1000000, 1000);
    }
  };

  thread first(worker);
  thread second(worker);

  first.join();
  second.join();

  // Each increment is one atomic read-modify-write, so this always prints
  cout << table.get(-1000000) << endl;
  return 0;
}
