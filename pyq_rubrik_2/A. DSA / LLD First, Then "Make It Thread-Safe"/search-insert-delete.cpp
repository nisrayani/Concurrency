#include <bits/stdc++.h>
using namespace std;

class ManageLinkedList {
private:
  int searchers_inside = 0, deleters_inside = 0, inserters_inside = 0;

  mutex mtx;
  condition_variable cv;

public:
  ManageLinkedList() {}

  void search() {
    unique_lock<mutex> lock(mtx);

    cv.wait(lock, [&]() { return deleters_inside == 0; });

    searchers_inside++;

    lock.unlock();

    performSearch();

    lock.lock();

    searchers_inside--;

    cv.notify_all();
  }

  void delete_() {
    unique_lock<mutex> lock(mtx);

    cv.wait(lock, [&]() {
      return deleters_inside == 0 && searchers_inside == 0 &&
             inserters_inside == 0;
    });

    deleters_inside++;

    lock.unlock();

    performSearch();

    lock.lock();

    deleters_inside--;

    cv.notify_all();
  }

  void insert() {
    unique_lock<mutex> lock(mtx);

    cv.wait(lock, [&]() { return deleters_inside == 0; });

    inserters_inside++;

    lock.unlock();

    performSearch();

    lock.lock();

    inserters_inside--;

    cv.notify_all();
  }
}

int main() {
  return 0;
}