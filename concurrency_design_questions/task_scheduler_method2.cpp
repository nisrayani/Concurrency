#include <bits/stdc++.h>
using namespace std;

class TaskScheduler {

private:
  int workerCount;

  bool hasCycle(vector<vector<int>> &adj, vector<int> indegree) {
    int n = adj.size();

    queue<int> q;

    for (int i = 0; i < n; i++) {
      if (indegree[i] == 0) {
        q.push(i);
      }
    }

    while (!q.empty()) {
      int taskId = q.front();
      q.pop();

      for (auto v : adj[taskId]) {
        indegree[v]--;
        if (indegree[v] == 0) {
          q.push(v);
        }
      }
    }

    // has a cycle
    for (int i = 0; i < n; i++) {
      if (indegree[i] > 0) {
        return true;
      }
    }

    return false;
  }

  void runTaskWorker(vector<function<void()>> &tasks, vector<vector<int>> &adj,
                     vector<int> &indegree, queue<int> &q, int &finished_tasks,
                     mutex &mtx, condition_variable &consumer_cv,
                     condition_variable &producer_cv) {
    int n = tasks.size();

    while (1) {
      unique_lock<mutex> lock(mtx);

      consumer_cv.wait(lock,
                       [&]() { return (!q.empty() || finished_tasks == n); });

      if (finished_tasks == n) {
        return;
      }

      int taskId = q.front();
      q.pop();
      cerr << "Processing taskId:" << taskId << endl;

      function<void()> callback = tasks[taskId];

      lock.unlock();

      callback();

      lock.lock();
      finished_tasks++;

      cerr << "Processing taskId:" << taskId
           << " finished_tasks:" << finished_tasks << endl;

      for (auto v : adj[taskId]) {
        indegree[v]--;
        if (indegree[v] == 0) {
          q.push(v);
        }
      }

      producer_cv.notify_all();
      consumer_cv.notify_all();
    }
  }

public:
  TaskScheduler(int workerCount) { this->workerCount = workerCount; }

  bool execute(vector<function<void()>> tasks,
               vector<vector<int>> dependencies) {

    int n = tasks.size();
    if (n == 0) {
      return true;
    }

    vector<vector<int>> adj(n);
    vector<int> indegree(n, 0);

    for (auto v : dependencies) {
      indegree[v[1]]++;
      adj[v[0]].push_back(v[1]);
    }

    bool cycle = hasCycle(adj, indegree);

    cerr << "hasCycle:" << cycle << endl;

    if (cycle) {
      return false;
    }

    // if no cycle then start processing
    int requiredWorkers = min(workerCount, n);

    queue<int> q;
    int finished_tasks = 0;

    for (int i = 0; i < n; i++) {
      if (indegree[i] == 0) {
        q.push(i);
      }
    }

    mutex mtx;
    condition_variable consumer_cv;
    condition_variable producer_cv;

    vector<thread> workerThread;

    unique_lock<mutex> lock(mtx);

    for (int i = 0; i < requiredWorkers; i++) {
      workerThread.emplace_back([&]() {
        runTaskWorker(tasks, adj, indegree, q, finished_tasks, mtx, consumer_cv,
                      producer_cv);
      });
    }

    producer_cv.wait(lock, [&]() { return finished_tasks == n; });

    // joinworkers
    consumer_cv.notify_all(); // in case any consumer is still sleeping
    lock.unlock();

    for (int i = 0; i < requiredWorkers; i++) {
      if (workerThread[i].joinable()) {
        workerThread[i].join();
      }
    }

    return true;
  }
};

// For reference, the judge calls your class along these lines. In an
// interview, you can write a driver like this yourself to demonstrate the
// full picture:

int main() {
  TaskScheduler scheduler(3);
  atomic<int> completed(0);

  vector<function<void()>> tasks(4, [&completed]() { completed.fetch_add(1); });
  vector<vector<int>> dependencies = {{0, 2}, {1, 2}, {2, 3}};

  bool finished = scheduler.execute(tasks, dependencies);

  // A valid dependency graph runs every task exactly once, so this
  // always prints true and then 4.
  cout << (finished ? "true" : "false") << endl;
  cout << completed.load() << endl;
  return 0;
}
