#include <bits/stdc++.h>
using namespace std;

class RateLimiter {
private:
  int limit;
  long long windowMillis;
  function<long long()> clock;
  int currWindow = -1;
  unordered_map<int, int> mp;

  mutex mtx;

public:
  RateLimiter(int limit, long long windowMillis, function<long long()> clock) {
    this->limit = limit;
    this->windowMillis = windowMillis;
    this->clock = clock;
  }

  bool allow(int clientId) {
    unique_lock<mutex> lock(mtx);
    long long time = clock();
    int window = time / windowMillis;

    if (currWindow < window) {
      // Reset for the new window
      mp.clear();
      currWindow = window;
    }

    if (mp[clientId] == limit) {
      return false;
    }
    mp[clientId]++;
    return true;
  }
};

int main() {
  long long now = 0;
  RateLimiter limiter(100, 1000, [&now]() -> long long { return now; });
  vector<int> allowed(4, 0);

  vector<thread> clients;
  for (int t = 0; t < 4; t++) {
    clients.emplace_back([&limiter, &allowed, t] {
      for (int i = 0; i < 100; i++) {
        if (limiter.allow(7)) {
          allowed[t]++;
        }
      }
    });
  }
  for (thread &client : clients) {
    client.join();
  }

  cout << allowed[0] + allowed[1] + allowed[2] + allowed[3] << endl;

  now = 1000;
  if (limiter.allow(7)) {
    cout << "allowed again" << endl;
  }
  return 0;
}