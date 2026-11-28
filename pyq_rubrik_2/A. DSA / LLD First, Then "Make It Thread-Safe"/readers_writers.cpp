#include <bits/stdc++.h>
using namespace std;

class ReadWriteLock {
private:
  int readers = 0, writers = 0;
  condition_variable readers_cv;
  condition_variable writers_cv;

  mutex mtx;

  int ticket = 0;

  int turn = 0;

public:
  ReadWriteLock() {}

  lock_shared() {
    unique_lock<mutex> lock(mtx);
    int myTicket = ticket;
    ticket++;
    readers_cv.wait(lock, [&]() { return writers == 0 && turn == myTicket; });
    readers++;
    turn++;
  }

  unlock_shared() {
    unique_lock<mutex> lock(mtx);
    readers--;

    if (readers == 0) {
      readers_cv.notify_all();
      writers_cv.notify_one();
    }
  }

  lock() {
    unique_lock<mutex> lock(mtx);
    int myTicket = ticket;
    ticket++;
    readers_cv.wait(lock, [&]() {
      return writers == 0 && readers == 0 && turn == myTicket;
    });
    writers++;
  }

  unlock() {

    unique_lock<mutex> lock(mtx);
    writers--;

    if (writers == 0) {
      readers_cv.notify_all();
      writers_cv.notify_one();
    }
    turn++;
  }
}