
#include <bits/stdc++.h>
using namespace std;

class DiningPhilosophers
{
public:
  vector<mutex> mtx{5};
  mutex sharedmtx;
  condition_variable cv;

  DiningPhilosophers() {}

  void wantsToEat(int philosopher, function<void()> pickLeftFork,
                  function<void()> pickRightFork, function<void()> eat,
                  function<void()> putLeftFork, function<void()> putRightFork)
  {
    int leftfork = philosopher;
    int rightfork = (philosopher + 1) % 5;

    unique_lock<mutex> lock(sharedmtx);
    cv.wait(lock, [this, leftfork, rightfork]()
            {
      // try getting left fork
      // then righr fork
      if (!mtx[leftfork].try_lock()) {
        // left is not available
        return false;
      }
      // left is available so take left

      if (!mtx[rightfork].try_lock()) {
        // right is not available
        // put back the left

        return false;
      }
      // left is available so take left
      return true; });

    pickLeftFork();
    pickRightFork();

    lock.unlock();

    eat();

    lock.lock();
    mtx[leftfork].unlock();
    putLeftFork();
    mtx[rightfork].unlock();
    putRightFork();
    lock.unlock();
  }
};

// For reference, the judge creates one thread per philosopher along these
// lines. In an interview, you can write a driver like this yourself to
// demonstrate the full picture:

int main()
{
  DiningPhilosophers table;
  int meals[5] = {0, 0, 0, 0, 0};

  auto philosopher = [&](int seat)
  {
    auto noop = []() {};
    for (int round = 0; round < 1; round++)
    {
      table.wantsToEat(seat, noop, noop, [&]()
                       { meals[seat]++; }, noop, noop);
    }
  };

  vector<thread> threads;
  for (int seat = 0; seat < 5; seat++)
  {
    threads.emplace_back(philosopher, seat);
  }
  for (thread &worker : threads)
  {
    worker.join();
  }

  // Each philosopher eats 100 times, so this always prints 500.
  cout << meals[0] + meals[1] + meals[2] + meals[3] + meals[4] << endl;
  return 0;
}
