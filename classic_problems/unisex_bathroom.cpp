#include <bits/stdc++.h>
using namespace std;

class UnisexBathroom {
private:
  mutex mtx;
  condition_variable female_cv;
  condition_variable male_cv;

  int female_waiting = 0;
  int male_waiting = 0;
  int female_inside = 0;
  int male_inside = 0;

  int last_used_group = 0; // 0-none, 1-female, 2-male

  int n;

public:
  UnisexBathroom(int capacity) { n = capacity; }

  void useMale(function<void()> useBathroom) {
    unique_lock<mutex> lock(mtx);
    male_waiting++;

    male_cv.wait(lock, [this]() {
      if (female_inside != 0) {
        return false;
      }

      if (male_inside == n) {
        return false;
      }

      if (female_waiting == 0) {
        return true;
      }

      // no male inside, female inside <n (if there), and male >0
      if (female_waiting > 0 && last_used_group == 1) {
        // even though female are wiaiting, but last used group is also female's
        return true;
      }

      return false;
    });

    male_waiting--;

    // entered
    male_inside++;

    male_cv.notify_all();

    lock.unlock();

    useBathroom();

    lock.lock();
    male_inside--;
    if (male_inside == 0) {
      last_used_group = 2;
    }

    male_cv.notify_all();
    female_cv.notify_all();
  }

  void useFemale(function<void()> useBathroom) {
    unique_lock<mutex> lock(mtx);
    female_waiting++;

    female_cv.wait(lock, [this]() {
      if (male_inside != 0) {
        return false;
      }

      if (female_inside == n) {
        return false;
      }

      if (male_waiting == 0) {
        return true;
      }

      // no male inside, female inside <n (if there), and male >0
      if (male_waiting > 0 && last_used_group != 1) {
        // even though male are wiaiting but female batch doesnot use the last
        return true;
      }

      return false;
    });

    female_waiting--;

    // entered
    female_inside++;

    female_cv.notify_all();

    lock.unlock();

    useBathroom();

    lock.lock();
    female_inside--;
    if (female_inside == 0) {
      last_used_group = 1;
    }

    female_cv.notify_all();
    male_cv.notify_all();
  }
};

// For reference, the judge creates and runs threads against your class
// along these lines, with more threads that all start at the same time
// to force contention. In an interview, you can write a driver like this
// yourself to demonstrate the full picture:

int main() {
  UnisexBathroom bathroom(1);
  int visits = 0;
  auto useBathroom = [&] { visits++; };

  auto man = [&]() {
    for (int i = 0; i < 500; i++) {
      bathroom.useMale(useBathroom);
    }
  };
  auto woman = [&]() {
    for (int i = 0; i < 500; i++) {
      bathroom.useFemale(useBathroom);
    }
  };

  thread firstMan(man);
  thread secondMan(man);
  thread firstWoman(woman);
  thread secondWoman(woman);

  firstMan.join();
  secondMan.join();
  firstWoman.join();
  secondWoman.join();

  // With capacity 1 every visit is exclusive, so no increment is lost
  // and this always prints 2000.
  cout << visits << endl;
  return 0;
}
