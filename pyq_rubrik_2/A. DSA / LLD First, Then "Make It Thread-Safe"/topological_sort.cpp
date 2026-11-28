#include <bits/stdc++.h>
using namespace std;

class Graph {
private:
  vector<thread> threads;

  int workerCount = 4;

  mutex mtx;
  condition_variable cv;
  condition_variable producer_cv;

  bool isShutdown = false;

  struct TaskContext {
    shared_ptr<int> finished_nodes;
    int node;
    shared_ptr<vector<vector<int>>> adj;
    shared_ptr<vector<int>> indegree;
  };

  queue<TaskContext> q;

  void runtask() {
    unique_lock<mutex> lock(mtx);
    cv.wait(lock, [&]() { return (!q.empty() || isShutdown); });

    if (isShutdown && q.empty()) {
      return;
    }

    TaskContext taskContext = q.front();
    q.pop();

    lock.unlock();

    cout << "node:" << taskContext.node << endl;

    lock.lock();

    taskContext->finished_nodes++;

    if (taskContext->finished_nodes == taskContext->adj.size()) {
      // all nodes are finished
      producer_cv.notify_all();
    }

    for (auto v : taskContext->adj[taskContext.node]) {
      taskContext->indegree[v]--;
      if (taskContext->indegree[v] == 0) {
        // add thsi to queue
        TaskContext t;
        t->finished_nodes = taskContext->finished_nodes;
        t.node = v;
        t->adj = taskContext->adj;
        t->indegree = taskContext->indegree;

        q.push(t);
      }
    }

    cv.notify_all();
  }

public:
  Graph() {
    // initilase few threads
    for (int i = 0; i < workerCount; i++) {
      threads.emplace_back([&]() { runtask(); });
    }
  }

  ~Graph() {
    unique_lock<mutex> lock(mtx);
    if (!isShutdown) {
      isShutdown = true;
      cv.notify_all();
      lock.unlock();

      for (int i = 0; i < 4; i++) {
        if (threads[i].joinable()) {
          threads[i].join();
        }
      }
    }
  }

  void exploreGraph(int n, const vector<vector<int>> &edges) {
    // build adj
    // build indegree
    // go though all node,
    // if indegree[node]==0, create a Task context with finished_nodes=0, adj,
    // indegree, n notify cv and producer.wait until finished_nodes==n
  }
};

int main() {

  int n, m;
  cin >> n >> m;
  vector<vector<int>> edges(m, vector<int>(2));

  for (int i = 0; i < m; i++) {
    cin >> edges[i][0] >> edges[i][1];
  }

  Graph g;
  g.exploreGraph(n, edges);
  return 0;
}