#include <bits/stdc++.h>
using namespace std;

// exception handling

class DependencyTask {
private:
  queue<int> q;
  vector<function<void()>> tasks;

  int finished_tasks = 0;
  int n;
  int workerCount;
  bool isShutdown = false;

  vector<vector<int>> adj;
  vector<int> indegree;

  condition_variable consumer_cv;
  condition_variable producer_cv;
  mutex mtx;

  mutex runMtx;

  exception_ptr ep;

  int running = 0;

  bool aborted = false;

  vector<thread> threads;

  void runtask() {
    while (1) {
      unique_lock<mutex> lock(mtx);
      consumer_cv.wait(lock, [&]() { return !q.empty() || isShutdown; });

      if (q.empty() && isShutdown) {
        return;
      }

      int node = q.front();

      q.pop();
      running++;

      lock.unlock();

      try {
        tasks[node]();
      } catch (...) {
        lock.lock();
        running--;
        ep = current_exception();
        aborted = true;

        // remove any existing tasks in queue
        while (!q.empty()) {
          q.pop();
        }

        // notify other threads

        consumer_cv.notify_all();
        producer_cv.notify_all();
        return;
      }

      lock.lock();
      running--;
      finished_tasks++;

      // handle previous exceptions

      if (ep && aborted) {
        if (running > 0) {
          // wait intil the other threads completes their tasks
          consumer_cv.wait(lock, [&]() { return running == 0; });
          return;
        } else if (running == 0) {
          consumer_cv.notify_all();
          return;
        }
      }

      if (finished_tasks == n) {
        producer_cv.notify_all();
      }

      for (auto v : adj[node]) {
        indegree[v]--;

        if (indegree[v] == 0) {
          q.push(v);
        }
      }

      consumer_cv.notify_all();
    }
  }

public:
  DependencyTask(int workerCount) {
    this->workerCount = workerCount;

    for (int i = 0; i < workerCount; i++) {
      threads.emplace_back([&]() { return runtask(); });
    }
  }

  ~DependencyTask() {
    unique_lock<mutex> lock(mtx);

    if (isShutdown) {
      return;
    }
    isShutdown = true;
    consumer_cv.notify_all();

    lock.unlock();

    for (int i = 0; i < workerCount; i++) {
      if (threads[i].joinable()) {
        threads[i].join();
      }
    }
  }

  bool run(int n, vector<vector<int>> &deps, vector<function<void()>> &tasks) {
    unique_lock<mutex> lk(runMtx);

    unique_lock<mutex> lock(mtx);

    this->n = n;
    this->tasks = tasks;
    this->finished_tasks = 0;

    adj.clear();
    indegree.clear();

    adj.resize(n);
    indegree.assign(n, 0);

    for (auto v : deps) {
      indegree[v[1]]++;
      adj[v[0]].push_back(v[1]);
    }

    for (int i = 0; i < n; i++) {
      if (indegree[i] == 0) {
        q.push(i);
      }
    }

    consumer_cv.notify_all();

    producer_cv.wait(lock, [&]() { return finished_tasks == n || isShutdown; });

    if (isShutdown)
      return false;

    return true;
  }
};

istatic void check(bool ok, const char *msg) {
  if (!ok) {
    fprintf(stderr, "FAIL: %s\n", msg);
    exit(1);
  }
}

int main() {
  // Test 1: Normal DAG execution (Valid dependencies)
  {
    DependencyTask ex(4);
    atomic<int> ran{0};
    vector<function<void()>> tasks(4, [&]() { ran++; });
    // 0 -> 1 -> 2, and 0 -> 3
    vector<vector<int>> deps = {{0, 1}, {1, 2}, {0, 3}};

    bool success = ex.run(4, deps, tasks);
    check(success, "Normal DAG should succeed");
    check(ran == 4, "All 4 tasks should have run");
    printf("Test 1 Passed: Normal DAG execution.\n");
  }

  // Test 2: Exception Scenario (A task throws an error)
  {
    DependencyTask ex(4);
    vector<function<void()>> tasks(3);
    tasks[0] = []() { throw runtime_error("Task 0 failed!"); };
    tasks[1] = []() { /* normal task */ };
    tasks[2] = []() { /* dependent task */ };

    vector<vector<int>> deps = {{0, 2}}; // Task 2 depends on Task 0

    bool success = ex.run(3, deps, tasks);
    check(!success, "Run should return false when an exception occurs");
    printf("Test 2 Passed: Exception scenario handled correctly.\n");
  }

  // Test 3: Edge Cases (n = 0, no dependencies)
  {
    DependencyTask ex(2);
    vector<function<void()>> none;
    vector<vector<int>> nodeps;

    bool success = ex.run(0, nodeps, none);
    check(success, "n=0 should return true");
    printf("Test 3 Passed: Edge case n=0 handled.\n");
  }

  printf("\nAll test scenarios executed successfully!\n");
  return 0;
}