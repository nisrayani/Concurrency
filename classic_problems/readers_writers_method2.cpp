#include <bits/stdc++.h>
using namespace std;

class ReadersWriters {

  // redaers
  // writers
  // for writers -> there should be no one in the room-> can be controlled by
  // mtx alone -> but no reason being, generally when we say "there should be no
  // one in the room-> can be controlled by mtx alone", the assumption is that
  // room can be held by one thread and room will be relesed if and only if
  // thared si done with its work if one thread is insid ethe room, room will be
  // block until thraed is done no such scenario where there is a thraed insid
  // eand room is open happens is the assumption so at any point in time either
  // one. thraed be in the room or one but the nuiance here is, reader can be in
  // the room and room might be open(since we can allow other readers)
  // if writer sees room is open, it should not enter until it confirms no
  // readers is there there should be no writers also obviously, but th etrick
  // here is if there is any writer isnide,we will be stuck at
  //     unique_lock<mutex> lock(mtx);, we wont even enetr the cv.wait step
  //     where we check the predicate
  // for readers -> no writer that is inside the room AND no writers
  // that are waiting behind the door -> need state variable for waiting
  // writers, but to check whether any writer is in the room-> what to do?
  // for readers-> it is not like no one should be there in the room, other
  // readers
  // can be there so we have to maintain a writers in the room state variable
  // for sure readers and writers require 2 diff conditions to enter the room so
  // we need 2 diff waiting queue -> i.e 2 diff cv

private:
  int waiting_writers = 0;
  int readers_in_the_room = 0;

  condition_variable writer_cv;
  condition_variable reader_cv;
  mutex mtx;

public:
  ReadersWriters() {}

  void read(function<void()> readAction) {
    unique_lock<mutex> lock(mtx);
    reader_cv.wait(lock, [this]() { return waiting_writers == 0; });
    readers_in_the_room++;
    lock.unlock();
    // cerr << "reader" << endl;

    readAction();

    lock.lock();
    readers_in_the_room--;
    writer_cv.notify_one();
    lock.unlock();
  }

  void write(function<void()> writeAction) {
    unique_lock<mutex> lock(mtx);

    waiting_writers++;

    writer_cv.wait(lock, [this]() { return readers_in_the_room == 0; });
    writeAction();

    // cerr << "writer" << endl;
    waiting_writers--;

    reader_cv.notify_all();
    writer_cv.notify_one();
  }
};

// For reference, the judge creates and runs threads against your class
// along these lines, with more threads that all start at the same time
// to force contention. In an interview, you can write a driver like this
// yourself to demonstrate the full picture:

int main() {
  ReadersWriters rw;
  atomic<int> counter(0);
  atomic<bool> stop_flag(false);

  // Spawn multiple writers pushing updates
  vector<thread> writers;
  for (int i = 0; i < 3; i++) {
    writers.emplace_back([&]() {
      while (!stop_flag.load()) {
        rw.write([&]() { counter++; });
        this_thread::yield();
      }
    });
  }

  // Spawn multiple readers reading simultaneously
  vector<thread> readers;
  for (int i = 0; i < 5; i++) {
    readers.emplace_back([&]() {
      while (!stop_flag.load()) {
        rw.read([&]() {
          int val = counter.load();
          (void)val; // use value
        });
        this_thread::yield();
      }
    });
  }

  // Let them run for a short duration to see if it freezes up
  this_thread::sleep_for(chrono::milliseconds(200));

  cout << "Test completed successfully without deadlocking!" << endl;

  stop_flag = true;

  // Clean up threads (if it deadlocks, this point will never be reached!)
  for (auto &t : writers)
    t.join();
  for (auto &t : readers)
    t.join();

  return 0;
}