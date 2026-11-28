#include <bits/stdc++.h>
using namespace std;

// exception handling

class DependencyTask {
private:
  queue<int> q;
  vector<function<void()>> tasks;
  vector<vector<int>> adj;

  vector<int> indegree;

  int n;

  atomic<int> finished_nodes;
  atomic<int> running;

  mutex mtx;
  mutex runMtx;

  atomic<bool> isShutDown;
  atomic<bool> isAborted;

  condition_variable producer_cv;
  condition_variable consumer_cv;

  void runtask() {
    while (1) {
      unique_lock<mutex> lock(mtx);

      int node = q.front();
      q.pop();
      running.fetch_add(1);
      lock.unlock();

      try {
        tasks[node]();
      } catch (...) {
        lock.lock();
        isAborted = true;
        while (!q.empty()) {
          q.pop();
        }

        lock.unlock();
        if (running.fetch_sub(1) == 0) {
          consumer_cv.notify_all();
          return;
        }
      }

      finished_nodes.fetch_sub(1);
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

    this->n = n;
    this->tasks = tasks;

    vector<vector<int>> adj;
    vector<int> indegree;

    adj.resize(n);
    indegree.assign(n, 0);

    for (auto v : deps) {
      indegree[v[1]]++;
      adj[v[0]].push_back(v[1]);
    }

    this->adj = adj;
    this->indegree = indegree;
    this->finished_nodes.store(0);
    this->isAborted.store(false);

    unique_lock<mutex> lock(mtx);

    for (int i = 0; i < n; i++) {
      if (indegree[i] == 0) {
        q.push(i);
      }
    }

    producer_cv.wait(lock, [&]() {
      (isAborted && running.load() == 0) || (finished_nodes.load() == 0) ||
          (isShutdown && q.empty());
    });

    if ((isAborted && running.load() == 0) || (isShutdown && q.empty())) {
      return false;
    }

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