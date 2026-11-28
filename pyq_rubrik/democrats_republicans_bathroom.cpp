// Problem 1SetupOne bathroom, max capacity = 3 people.
// Two parties: Democrats (D) and Republicans (R).
// Each person takes f(name) seconds inside (deterministic function of their
// name). People arrive over time and wait in a queue.

// Hard Rules
// No mixing at any instant:
// bathroom must be all-D or all-R (or empty).
// Capacity constraint: at most 3 occupants.
// Allowed states: (empty), (1D/2D/3D), (1R/2R/3R).
// Disallowed states: any mix (e.g.,(2D,1R), (1D,1R)).

#include <bits/stdc++.h>
using namespace std;

class ManagerBathroom {
private:
  int capacity;

  mutex mtx;
  condition_variable republican_cv;
  condition_variable democrat_cv;

  int republicans_inside = 0;
  int democrats_inside = 0;

  int republicans_waiting = 0;
  int democrats_waiting = 0;

public:
  ManagerBathroom(int capacity) { this->capacity = capacity; }

  void republican(function<void()> use) {
    unique_lock<mutex> lock(mtx);
    republican_cv.wait(lock, [&]() {
      if (democrats_inside > 0) {
        return false;
      }

      if (republicans_inside < capacity) {
        return true;
      }

      return false;
    });

    republicans_inside++;
    republican_cv.notify_all();
    lock.unlock();

    use();

    lock.lock();
    republicans_inside--;
    republican_cv.notify_all();
    democrat_cv.notify_all();
  }

  void democrat(function<void()> use) {
    unique_lock<mutex> lock(mtx);
    democrat_cv.wait(lock, [&]() {
      if (republicans_inside > 0) {
        return false;
      }

      if (democrats_inside < capacity) {
        return true;
      }

      return false;
    });

    democrats_inside++;
    democrat_cv.notify_all();
    lock.unlock();

    use();

    lock.lock();
    democrats_inside--;
    democrat_cv.notify_all();
    republican_cv.notify_all();
  }
};

void democratWorker(ManagerBathroom &manage) {
  manage.democrat([&]() {
    cout << "democrats using washroom" << endl;
    this_thread::sleep_for(chrono::milliseconds(100));
    cout << "democrats used washroom" << endl;
  });
}

void republicanWorker(ManagerBathroom &manage) {
  manage.republican([&]() {
    cout << "republicans using washroom" << endl;
    this_thread::sleep_for(chrono::milliseconds(100));
    cout << "republicans used washroom" << endl;
  });
}

int main() {

  ManagerBathroom manage(3);
  vector<thread> democratThread, republicanThread;

  for (int i = 0; i < 5; i++) {
    democratThread.emplace_back(democratWorker, ref(manage));
    republicanThread.emplace_back(republicanWorker, ref(manage));
  }

  for (int i = 0; i < 5; i++) {
    democratThread[i].join();
    republicanThread[i].join();
  }

  return 0;
}