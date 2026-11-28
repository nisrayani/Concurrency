#include <atomic>
#include <cctype>
#include <condition_variable>
#include <functional>
#include <iostream>
#include <mutex>
#include <queue>
#include <string>
#include <thread>
#include <vector>

using namespace std;

class DemocratRepublicanBathroom {
private:
  int capacity;

  // 1. Define a Task struct so we can explicitly control priority queue
  // ordering
  struct Task {
    int duration;
    function<void()> useBathroom;

    // Min-heap comparator: smallest duration comes first
    bool operator>(const Task &other) const {
      return duration > other.duration;
    }
  };

  priority_queue<Task, vector<Task>, greater<Task>> republic_pq;
  priority_queue<Task, vector<Task>, greater<Task>> democrat_pq;

  queue<Task> republican_waiting_queue;
  queue<Task> democrat_waiting_queue;

  int party_inside = -1; // -1: NONE, 0: Republicans, 1: Democrats
  int occupants_inside = 0;

  condition_variable democrat_cv;
  condition_variable republican_cv;
  condition_variable cv;

  mutex mtx;
  bool isServiceShutDown = false;
  vector<thread> worker_threads;

  void fill_pq() {
    while (true) {
      unique_lock<mutex> lock(mtx);
      cv.wait(lock, [&]() {
        return isServiceShutDown || (!democrat_waiting_queue.empty() ||
                                     !republican_waiting_queue.empty());
      });

      if (isServiceShutDown && democrat_waiting_queue.empty() &&
          republican_waiting_queue.empty()) {
        return;
      }

      while (!democrat_waiting_queue.empty()) {
        democrat_pq.push(democrat_waiting_queue.front());
        democrat_waiting_queue.pop();
      }

      while (!republican_waiting_queue.empty()) {
        republic_pq.push(republican_waiting_queue.front());
        republican_waiting_queue.pop();
      }

      republican_cv.notify_all();
      democrat_cv.notify_all();
    }
  }

  void republicans_try_consuming() {
    while (true) {
      unique_lock<mutex> lock(mtx);

      republican_cv.wait(lock, [&]() {
        if (isServiceShutDown && party_inside == -1 && republic_pq.empty() &&
            republican_waiting_queue.empty()) {
          return true;
        }
        if (party_inside == 1)
          return false;
        if (republic_pq.empty()) {
          cv.notify_all();
          return false;
        }
        return (party_inside == -1 || party_inside == 0) &&
               occupants_inside < capacity;
      });

      if (isServiceShutDown && party_inside == -1 && republic_pq.empty() &&
          republican_waiting_queue.empty()) {
        return;
      }

      if ((party_inside == -1 || party_inside == 0) && !republic_pq.empty() &&
          occupants_inside < capacity) {
        Task task = republic_pq.top();
        republic_pq.pop();

        occupants_inside++;
        if (party_inside == -1) {
          party_inside = 0;
        }

        lock.unlock();
        task.useBathroom(); // Execute useBathroom()
        lock.lock();

        occupants_inside--;
        if (occupants_inside == 0) {
          party_inside = -1;
        }

        if (republic_pq.empty() && democrat_pq.empty()) {
          cv.notify_all();
        }

        republican_cv.notify_all();
        democrat_cv.notify_all();
      }
    }
  }

  void democrats_try_consuming() {
    while (true) {
      unique_lock<mutex> lock(mtx);

      democrat_cv.wait(lock, [&]() {
        if (isServiceShutDown && party_inside == -1 && democrat_pq.empty() &&
            democrat_waiting_queue.empty()) {
          return true;
        }
        if (party_inside == 0)
          return false;
        if (democrat_pq.empty()) {
          cv.notify_all();
          return false;
        }
        return (party_inside == -1 || party_inside == 1) &&
               occupants_inside < capacity;
      });

      if (isServiceShutDown && party_inside == -1 && democrat_pq.empty() &&
          democrat_waiting_queue.empty()) {
        return;
      }

      if ((party_inside == -1 || party_inside == 1) && !democrat_pq.empty() &&
          occupants_inside < capacity) {
        Task task = democrat_pq.top();
        democrat_pq.pop();

        occupants_inside++;
        if (party_inside == -1) {
          party_inside = 1;
        }

        lock.unlock();
        task.useBathroom(); // Execute useBathroom()
        lock.lock();

        occupants_inside--;
        if (occupants_inside == 0) {
          party_inside = -1;
        }

        if (republic_pq.empty() && democrat_pq.empty()) {
          cv.notify_all();
        }

        republican_cv.notify_all();
        democrat_cv.notify_all();
      }
    }
  }

public:
  DemocratRepublicanBathroom(int capacity) : capacity(capacity) {
    // Spawn background worker threads
    worker_threads.emplace_back(&DemocratRepublicanBathroom::fill_pq, this);
    worker_threads.emplace_back(
        &DemocratRepublicanBathroom::republicans_try_consuming, this);
    worker_threads.emplace_back(
        &DemocratRepublicanBathroom::democrats_try_consuming, this);
  }

  ~DemocratRepublicanBathroom() {
    {
      lock_guard<mutex> lock(mtx);
      isServiceShutDown = true;
    }
    cv.notify_all();
    republican_cv.notify_all();
    democrat_cv.notify_all();

    for (auto &t : worker_threads) {
      if (t.joinable())
        t.join();
    }
  }

  int f(const string &name) {
    long long h = 0;
    for (char c : name)
      h = (h * 131 + tolower(c)) % 1000003;
    return 10 + (h % 20);
  }

  void useRepublican(function<void()> useBathroom, string name = "Republican") {
    int duration = f(name);
    {
      unique_lock<mutex> lock(mtx);
      republican_waiting_queue.push({duration, useBathroom});
    }
    cv.notify_all();
  }

  void useDemocrat(function<void()> useBathroom, string name = "Democrat") {
    int duration = f(name);
    {
      unique_lock<mutex> lock(mtx);
      democrat_waiting_queue.push({duration, useBathroom});
    }
    cv.notify_all();
  }
};

int main() {
  DemocratRepublicanBathroom bathroom(3);
  atomic<int> total_visits(0);

  auto useBathroom = [&] { total_visits++; };

  auto democrat_worker = [&]() {
    for (int i = 0; i < 200; i++) {
      bathroom.useDemocrat(useBathroom, "Democrat_" + to_string(i));
    }
  };

  auto republican_worker = [&]() {
    for (int i = 0; i < 200; i++) {
      bathroom.useRepublican(useBathroom, "Republican_" + to_string(i));
    }
  };

  thread d_thread1(democrat_worker);
  thread d_thread2(democrat_worker);
  thread r_thread1(republican_worker);
  thread r_thread2(republican_worker);

  d_thread1.join();
  d_thread2.join();
  r_thread1.join();
  r_thread2.join();

  cout << "Total successful visits: " << total_visits << endl;
  return 0;
}