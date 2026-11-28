#include <bits/stdc++.h>
using namespace std;

// h1(value) = (value * 31 + 7) % m
// h2(value) = (value * 131 + 17) % m
// h3(value) = (value * 1009 + 3) % m

class ConcurrentBloomFilter {
private:
  vector<int> bits;
  int mod;

  mutex mtx;

public:
  ConcurrentBloomFilter(int bitCount) : bits(bitCount) {
    mod = bitCount;
    for (int i = 0; i < mod; i++) {
      bits[i] = 0;
    }
  }

  void add(int value) {
    int h1 = (((value % mod) * (31 % mod)) % mod + 7) % mod;
    int h2 = (((value % mod) * (131 % mod)) % mod + 17) % mod;
    int h3 = (((value % mod) * (1009 % mod)) % mod + 3) % mod;

    unique_lock<mutex> lock(mtx);

    cerr << "inside add, value:" << value << " h1:" << h1 << " h2:" << h2
         << " h3:" << h3 << endl;

    // set these posotions
    if (!bits[h1]) {
      bits[h1] = 1;
    }
    if (!bits[h2]) {
      bits[h2] = 1;
    }
    if (!bits[h3]) {
      bits[h3] = 1;
    }
  }

  bool mightContain(int value) {
    int h1 = (((value % mod) * (31 % mod)) % mod + 7) % mod;
    int h2 = (((value % mod) * (131 % mod)) % mod + 17) % mod;
    int h3 = (((value % mod) * (1009 % mod)) % mod + 3) % mod;

    unique_lock<mutex> lock(mtx);

    cerr << "inside add, value:" << value << " h1:" << h1 << " h2:" << h2
         << " h3:" << h3 << endl;

    return (bits[h1] && bits[h2] && bits[h3]);
  }
};

// For reference, the judge creates and runs threads against your class
// along these lines, with more threads that all start at the same time
// to force contention. In an interview, you can write a driver like this
// yourself to demonstrate the full picture:

void addingWorker(ConcurrentBloomFilter &filter, int value) {
  filter.add(value);
}

void checkingWorker(ConcurrentBloomFilter &filter, int value) {
  filter.mightContain(value);
}

int main() {
  ConcurrentBloomFilter filter(1000);

  // filter.add(10);
  // filter.mightContain(10);
  // filter.mightContain(11);

  thread t1(addingWorker, ref(filter), 10);
  // thread t2(addingWorker, ref(filter), 10);
  // thread t3(addingWorker, ref(filter), 11);

  t1.join();
  // t2.join();
  // t3.join();

  int found = 0;
  if (filter.mightContain(10)) {
    found++;
  }
  if (filter.mightContain(11)) {
    found++;
  }

  cout << found << endl;

  return 0;
}
