// Your DependencyTask, with the minimum changes needed for the bugs found in
// review. Every change is marked with // FIX.
#include <bits/stdc++.h>
using namespace std;
using namespace std::chrono_literals;

class DependencyTask {
  // pool lifetime state vs. per-run state are kept SEPARATE (FIX: you used
  // isShutdown for both)
  bool stopPool = false; // set only by the destructor

  // per-run state, reset at the start of every run()
  queue<int> q;
  vector<function<void()>> tasks;
  vector<vector<int>> adj;
  vector<int> indegree;
  int n = 0;
  int finished = 0;
  int running = 0; // FIX: tasks in flight, counted in the same critical section
                   // as the pop
  bool aborted = false; // FIX: this run failed; the pool itself stays alive
  exception_ptr error;

  mutex mtx;
  mutex runMtx; // FIX: one run() at a time
  condition_variable workCv, doneCv;
  vector<thread> threads;

  void worker() {
    unique_lock<mutex> lk(mtx);
    while (true) {
      workCv.wait(lk, [&] { return stopPool || !q.empty(); });
      if (q.empty())
        return; // only reachable when stopPool

      int u = q.front();
      q.pop();
      ++running;
      lk.unlock();

      exception_ptr ep;
      try {
        tasks[u]();
      } catch (...) {
        ep = current_exception();
      }

      lk.lock();
      --running;
      if (ep) {
        if (!aborted) { // FIX: first failure wins; stop starting NEW tasks,
                        // keep the worker alive
          aborted = true;
          error = ep;
        }
        queue<int>().swap(q);
      } else {
        ++finished;
        if (!aborted)
          for (int v : adj[u])
            if (--indegree[v] == 0)
              q.push(v);
      }
      workCv.notify_all();
      // FIX: done = everything finished, OR failed and no task is still
      // running. (Returning while a task is still in flight would let the
      // caller free what it uses.)
      if (finished == n || (aborted && running == 0))
        doneCv.notify_all();
    }
  }

public:
  explicit DependencyTask(int workerCount) {
    for (int i = 0; i < workerCount; i++)
      threads.emplace_back([this] { worker(); });
  }

  ~DependencyTask() {
    {
      lock_guard<mutex> lk(mtx);
      stopPool = true; // FIX: no early return; threads are ALWAYS joined
    }
    workCv.notify_all();
    for (auto &t : threads)
      t.join();
  }

  bool run(int n_, const vector<vector<int>> &deps,
           const vector<function<void()>> &t) {
    lock_guard<mutex> oneRun(runMtx);

    // FIX: detect cycles BEFORE starting anything (Kahn's algorithm on a local
    // copy).
    vector<vector<int>> g(n_);
    vector<int> deg(n_, 0);
    for (auto &e : deps) {
      g[e[0]].push_back(e[1]);
      deg[e[1]]++;
    }
    {
      vector<int> d = deg, stack;
      for (int i = 0; i < n_; i++)
        if (d[i] == 0)
          stack.push_back(i);
      int seen = 0;
      while (!stack.empty()) {
        int u = stack.back();
        stack.pop_back();
        ++seen;
        for (int v : g[u])
          if (--d[v] == 0)
            stack.push_back(v);
      }
      if (seen != n_)
        return false;
    }

    unique_lock<mutex> lk(mtx);
    n = n_;
    tasks = t;
    adj = std::move(g);
    indegree = std::move(deg);
    finished = 0;
    running = 0;
    aborted = false;
    error = nullptr;
    for (int i = 0; i < n; i++)
      if (indegree[i] == 0)
        q.push(i);
    workCv.notify_all();

    doneCv.wait(lk, [&] { return finished == n || (aborted && running == 0); });
    return !aborted;
  }
};

// ------------------------------------------------------------------ tests
static void check(bool ok, const char *msg) {
  if (!ok) {
    fprintf(stderr, "FAIL: %s\n", msg);
    exit(1);
  }
}

int main() {
  // 1. random DAGs: every task runs exactly once and only after all its
  // prerequisites
  {
    mt19937 rng(7);
    for (int rep = 0; rep < 60; ++rep) {
      int n = 150;
      vector<vector<int>> deps, pre(n);
      for (int i = 0; i < n; ++i)
        for (int j = i + 1; j < n; ++j)
          if (rng() % 40 == 0) {
            deps.push_back({i, j});
            pre[j].push_back(i);
          }
      vector<atomic<int>> runs(n);
      vector<atomic<bool>> done(n);
      for (int i = 0; i < n; ++i) {
        runs[i] = 0;
        done[i] = false;
      }
      atomic<int> bad{0};
      vector<function<void()>> t(n);
      for (int i = 0; i < n; ++i)
        t[i] = [&, i] {
          for (int a : pre[i])
            if (!done[a])
              ++bad; // prerequisite not finished yet
          ++runs[i];
          if (i % 7 == 0)
            this_thread::yield();
          done[i] = true;
        };
      DependencyTask ex(8);
      check(ex.run(n, deps, t), "valid DAG must return true");
      check(bad == 0, "a task ran before its prerequisites");
      for (int i = 0; i < n; ++i)
        check(runs[i] == 1, "task did not run exactly once");
    }
    printf("1. random DAGs ok (60 runs, 150 tasks each, 8 workers)\n");
  }
  // 2. cycle -> false immediately, executor still usable, nothing ran
  {
    DependencyTask ex(4);
    atomic<int> ran{0};
    vector<function<void()>> t(4, [&] { ++ran; });
    vector<vector<int>> cyc = {{0, 1}, {1, 2}, {2, 1}};
    check(!ex.run(3, cyc, t), "cycle must return false");
    check(ran == 0, "no task should start when a cycle exists");
    vector<vector<int>> ok = {{0, 1}, {1, 2}};
    check(ex.run(3, ok, t) && ran == 3, "executor unusable after a cycle");
    printf("2. cycle rejected up front, executor still usable\n");
  }
  // 3. a task throws: descendants never run, run() waits for in-flight tasks,
  // no terminate
  {
    atomic<bool> slowStarted{false}, slowDone{false}, childRan{false};
    {
      DependencyTask ex(4);
      vector<function<void()>> t(3);
      t[0] =
          [&] { // throw only once the independent task is definitely in flight
            while (!slowStarted)
              this_thread::yield();
            throw runtime_error("boom");
          };
      t[1] = [&] {
        slowStarted = true;
        this_thread::sleep_for(200ms);
        slowDone = true;
      };
      t[2] = [&] { childRan = true; };
      vector<vector<int>> deps = {{0, 2}};
      check(!ex.run(3, deps, t), "failed run must return false");
      check(slowDone,
            "run() returned while an independent task was still in flight");
      check(!childRan, "a descendant of the failed task ran");
    } // destructor joins cleanly
    printf("3. failure: false returned only after in-flight tasks finished; "
           "descendant skipped; clean destruction\n");
  }
  // 4. executor is reusable after a failed run
  {
    DependencyTask ex(4);
    vector<function<void()>> bad(1, [] { throw runtime_error("boom"); });
    vector<vector<int>> none;
    check(!ex.run(1, none, bad), "first run should fail");
    atomic<int> ran{0};
    vector<function<void()>> good(3, [&] { ++ran; });
    vector<vector<int>> chain = {{0, 1}, {1, 2}};
    check(ex.run(3, chain, good) && ran == 3,
          "executor bricked after a failure");
    printf("4. executor reusable after a failed run\n");
  }
  // 5. two threads call run() on the same executor at once: serialized, both
  // correct
  {
    DependencyTask ex(4);
    atomic<int> ranA{0}, ranB{0};
    vector<function<void()>> ta(5, [&] { ++ranA; }), tb(5, [&] { ++ranB; });
    vector<vector<int>> da = {{0, 1}, {1, 2}, {2, 3}, {3, 4}},
                        db = {{0, 4}, {1, 4}, {2, 4}};
    bool ra = false, rb = false;
    thread a([&] {
      for (int i = 0; i < 100; ++i)
        ra = ex.run(5, da, ta);
    });
    thread b([&] {
      for (int i = 0; i < 100; ++i)
        rb = ex.run(5, db, tb);
    });
    a.join();
    b.join();
    check(ra && rb && ranA == 500 && ranB == 500,
          "concurrent run() corrupted state");
    printf("5. concurrent run() calls serialized correctly\n");
  }
  // 6. edge cases
  {
    DependencyTask ex(2);
    vector<function<void()>> none;
    vector<vector<int>> nodeps;
    check(ex.run(0, nodeps, none), "n=0 should return true");
    atomic<int> ran{0};
    vector<function<void()>> t(10, [&] { ++ran; });
    check(ex.run(10, nodeps, t) && ran == 10, "independent tasks");
    printf("6. edge cases ok (n=0, no dependencies)\n");
  }
  printf("all tests passed\n");
}