#include <bits/stdc++.h>
using namespace std;

class ConnectionPool {
private:
  int capacity;
  vector<int> connection; // 0 = free, 1 = leased
  bool isPoolAvl;
  int freeConections;
  mutex mtx; // FIXED: Added missing mutex declaration
  condition_variable cv;

public:
  ConnectionPool(int capacity) : connection(capacity, 0) {
    this->capacity = capacity;
    isPoolAvl = true;
    freeConections = capacity;
  }

  int acquire() {
    unique_lock<mutex> lock(mtx);
    if (!isPoolAvl) {
      throw runtime_error("Pool is closed");
    }

    cv.wait(lock, [&]() { return !isPoolAvl || freeConections > 0; });

    if (!isPoolAvl) {
      throw runtime_error("Pool is closed");
    }

    int ans = -1;
    for (int i = 0; i < capacity; i++) {
      if (!connection[i]) {
        connection[i] = 1;
        ans = i;
        freeConections--;
        break;
      }
    }
    cv.notify_all();
    return ans;
  }

  optional<int> tryAcquire(int timeoutMillis) {
    unique_lock<mutex> lock(mtx);
    if (!isPoolAvl) {
      throw runtime_error("Pool is closed");
    }

    bool success =
        cv.wait_for(lock, chrono::milliseconds(timeoutMillis),
                    [&]() { return !isPoolAvl || freeConections > 0; });

    if (!isPoolAvl) {
      throw runtime_error("Pool is closed");
    }

    // If we timed out or no connections became available
    if (!success || freeConections == 0) {
      return nullopt; // FIXED: Corrected typo 'nullpot' to 'nullopt'
    }

    int ans = -1;
    for (int i = 0; i < capacity; i++) {
      if (!connection[i]) {
        connection[i] = 1;
        ans = i;
        freeConections--;
        break;
      }
    }
    cv.notify_all();
    return ans;
  }

  void release(int connectionId) {
    unique_lock<mutex> lock(mtx);

    // Validate connection ID range and check if it is actually leased
    // (connection[id] == 1)
    if (connectionId < 0 || connectionId >= capacity ||
        connection[connectionId] == 0) {
      throw invalid_argument("Invalid or unleased connection ID");
    }

    connection[connectionId] = 0;

    // Released connections are NOT made available again if the pool is closed
    if (isPoolAvl) {
      freeConections++;
      cv.notify_all();
    }
  }

  void close() {
    unique_lock<mutex> lock(mtx);
    if (!isPoolAvl) {
      return;
    }
    isPoolAvl = false;
    cv.notify_all();
  }
};

int main() {
  ConnectionPool pool(2);
  vector<int> cycles(4, 0);

  vector<thread> clients;
  for (int t = 0; t < 4; t++) {
    clients.emplace_back([&pool, &cycles, t] {
      for (int i = 0; i < 500; i++) {
        int connectionId = pool.acquire();
        cycles[t]++;
        pool.release(connectionId);
      }
    });
  }
  for (thread &client : clients) {
    client.join();
  }

  cout << cycles[0] + cycles[1] + cycles[2] + cycles[3] << endl;

  pool.close();
  try {
    pool.acquire();
  } catch (const runtime_error &rejected) {
    cout << "closed" << endl;
  }
  return 0;
}