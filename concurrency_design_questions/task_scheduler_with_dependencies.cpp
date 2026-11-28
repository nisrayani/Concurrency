#include <bits/stdc++.h>
using namespace std;

class TaskScheduler {

private:
  struct ExecutionContext {
    vector<function<void()>> tasks;
    vector<vector<int>> dependencies;
    vector<vector<int>> adj;
    vector<int> indegree;

    int finished_tasks;
    int total_tasks;
  };

  struct TaskContext {
    int taskId;
    function<void()> callback;
    shared_ptr<ExecutionContext> executionContext;
  };

  condition_variable producer_cv;
  condition_variable consumer_cv;
  mutex mtx;

  bool isClosed = false;

  vector<thread> workerThread;

  queue<TaskContext> taskQueue;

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

  void runTaskWorker() {
    while (1) {
      unique_lock<mutex> lock(mtx);

      consumer_cv.wait(lock, [&]() {
        return !taskQueue.empty() || (taskQueue.empty() && isClosed);
      });

      if (taskQueue.empty() && isClosed) {
        return;
      }

      TaskContext taskcontext = taskQueue.front();
      taskQueue.pop();

      int taskId = taskcontext.taskId;
      function<void()> callback = taskcontext.callback;
      shared_ptr<ExecutionContext> exec = taskcontext.executionContext;

      lock.unlock();

      callback();

      lock.lock();

      cerr << "processed taskId:" << taskId << endl;

      exec->finished_tasks++;

      for (auto v : exec->adj[taskId]) {
        exec->indegree[v]--;
        if (exec->indegree[v] == 0) {
          TaskContext taskcontext;
          taskcontext.taskId = v;
          taskcontext.callback = exec->tasks[v];
          taskcontext.executionContext = exec;

          taskQueue.push(taskcontext);
        }
      }

      producer_cv.notify_all();
      consumer_cv.notify_all();
    }
  }

public:
  TaskScheduler(int workerCount) {
    isClosed = false;

    for (int i = 0; i < workerCount; i++) {
      workerThread.emplace_back([&]() { return runTaskWorker(); });
    }
  }

  ~TaskScheduler() {
    {
      unique_lock<mutex> lock(mtx);
      isClosed = true;
    }
    consumer_cv.notify_all();
    for (auto &t : workerThread) {
      if (t.joinable()) {
        t.join();
      }
    }
  }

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

    shared_ptr<ExecutionContext> executionContext =
        make_shared<ExecutionContext>();

    executionContext->adj = adj;
    executionContext->indegree = indegree;
    executionContext->tasks = tasks;
    executionContext->dependencies = dependencies;

    executionContext->finished_tasks = 0;
    executionContext->total_tasks = n;

    unique_lock<mutex> lock(mtx);

    // push the data to taskQueue
    for (int i = 0; i < n; i++) {
      if (indegree[i] == 0) {

        TaskContext taskcontext;
        taskcontext.taskId = i;
        taskcontext.callback = tasks[i];
        taskcontext.executionContext = executionContext;

        taskQueue.push(taskcontext);
      }
    }

    consumer_cv.notify_all();

    producer_cv.wait(lock,
                     [&]() { return executionContext->finished_tasks == n; });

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
