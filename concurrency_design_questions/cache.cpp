#include <condition_variable>
#include <functional>
#include <iostream>
#include <mutex>
#include <queue>
#include <thread>
#include <unordered_map>
#include <vector>

using namespace std;

class TTLCache {
private:
  // pq stores: {expiry_time, key} ordered by earliest expiry first (min-heap)
  priority_queue<pair<long, int>, vector<pair<long, int>>,
                 greater<pair<long, int>>>
      pq;

  // mp stores: key -> {value, expiry_time}
  unordered_map<int, pair<int, long>> mp;

  mutex mtx;
  condition_variable cv;
  function<long()> clock;

public:
  TTLCache(function<long()> clock) { this->clock = clock; }

  void put(int key, int value, long ttlMillis) {
    unique_lock<mutex> lock(mtx);
    long expiry = clock() + ttlMillis;

    pq.push({expiry, key});
    mp[key] = make_pair(value, expiry); // Fixed 'ttl' to 'expiry'
  }

  int get(int key) {
    unique_lock<mutex> lock(mtx);

    if (mp.find(key) == mp.end()) {
      return -1;
    }

    long curr = clock();
    long key_expiry = mp[key].second;

    if (key_expiry <= curr) {
      return -1;
    }

    return mp[key].first;
  }

  int size() {
    unique_lock<mutex> lock(mtx);
    long curr = clock();

    // Lazy deletion of expired items
    while (!pq.empty() && pq.top().first <= curr) {
      int key = pq.top().second;
      pq.pop();

      // If the key in the heap matches the current map entry's expiry, erase it
      auto it = mp.find(key);
      if (it != mp.end() && it->second.second <= curr) {
        mp.erase(it);
      }
    }

    return mp.size(); // Note: return map size, not pq size, because pq can have
                      // stale duplicate keys
  }
};

int main() {
  long long now = 100;
  TTLCache cache([&now]() -> long long { return now; });

  vector<thread> writers;
  for (int offset = 0; offset < 3; offset++) {
    writers.emplace_back([&cache, offset] {
      for (int key = offset; key < 300; key += 3) {
        cache.put(key, key * 2, 50);
      }
    });
  }
  for (thread &writer : writers) {
    writer.join();
  }

  // All 300 entries are live at time 100, so this always prints 300.
  cout << cache.size() << endl;

  now = 150;
  // Every entry expires at time 100 + 50 = 150, so this always prints 0.
  cout << cache.size() << endl;
  return 0;
}
