/*Design a thread-safe reusable barrier that releases threads in complete groups.

Implement the ReusableBarrier class:

ReusableBarrier(parties) creates a barrier for exactly parties participants.
await() records one arrival and waits until parties threads have arrived in the current generation. The last arrival releases the entire group and automatically resets the barrier for the next generation.
The same barrier may be reused for any number of generations. No thread may leave a generation before all its participants arrive, and an arrival in one generation must never release a thread waiting in another.

Calls to await may be concurrent. Writes performed by a participant before await must be visible to the other participants after they return from the same barrier generation.

The judge creates every participant thread. Your implementation should contain only the synchronization inside ReusableBarrier. Standard concurrency and thread APIs are preloaded, so you do not need import, include, or using statements.
*/



#include <bits/stdc++.h>

using namespace std;

class Barrier {
public:
  int participants;
  int needed;
  int round;

  mutex mtx;
  condition_variable cv;

  Barrier(int p) {
    participants = p;
    needed = p;
    round = 0;
  }

  // should wait till all the aprticipants arrive, shoudl return only after that
  void await() {
    // TODO
    unique_lock<mutex> lock(mtx);

    needed--;
    int arrived_round = round;

    if (needed == 0) {
      // reset neeed
      // increment round
      // notify other sleeping threads
      // return
      needed = participants;
      round++;
      cv.notify_all();
    } else {
      // few more threads are yet to arrive
      cv.wait(lock, [this, arrived_round]() { return arrived_round < round; });
    }
  }
};

// what ecah thread should do
// go to barrier wait until all threads arrive till rounds = rounds
void worker(int rounds, Barrier &barrier, string threadname, mutex &mtx) {
  for (int i = 0; i < rounds; i++) {
    barrier.await();

    mtx.lock();
    cout << threadname << " Round " << i << " is done" << endl;
    mtx.unlock();
  }
}

int main() {
  Barrier barrier(3);
  int rounds = 5;
  mutex mtx;

  // i want 3 threads these threads should go for 5 rounds each
  thread t1(worker, rounds, ref(barrier), "[THREAD 1]", ref(mtx));
  thread t2(worker, rounds, ref(barrier), "[THREAD 2]", ref(mtx));
  thread t3(worker, rounds, ref(barrier), "[THREAD 3]", ref(mtx));

  t1.join();
  t2.join();
  t3.join();

  return 0;
}