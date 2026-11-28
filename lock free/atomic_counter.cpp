/*

Design a thread-safe integer counter whose read-modify-write operations are
atomic.

Implement the AtomicCounter class:

AtomicCounter(initialValue) initializes the counter to initialValue.
incrementAndGet() atomically adds 1 and returns the new value.
addAndGet(delta) atomically adds delta and returns the new value.
get() atomically reads and returns the current value.
Every method must be linearizable. Each call must appear to take effect at one
instant between its invocation and return. Consequently, concurrent updates
cannot be lost, and two increments starting from the same state cannot both
return the same new value.

The same counter may be accessed by many threads. The judge creates and
coordinates those threads; your implementation should contain only the state and
synchronization inside AtomicCounter.

Standard concurrency and thread APIs are preloaded, so you do not need import,
include, or using statements.
*/

class AtomicMax {
public:
  atomic<int> curMax{0};
  AtomicMax(int initialValue) { curMax.store(initialValue); }

  int updateAndGet(int candidate) {
    // what is the curMax note that
    int curr = curMax;
    do {
      int nextmax = max(curr, candidate);
    } while (!curMax.compare_exchange_weak(curr, nextmax));

    return curr;
  }

  int get() { return curMax.load(); }
};

/*
For reference, the judge creates and runs threads against your class
along these lines, with more threads that all start at the same time
to force contention. In an interview, you can write a driver like this
yourself to demonstrate the full picture:

public class Main {
    public static void main(String[] args) throws InterruptedException {
        AtomicCounter counter = new AtomicCounter(0);

        Runnable worker = () -> {
            for (int i = 0; i < 1000; i++) {
                counter.incrementAndGet();
                counter.addAndGet(4);
            }
        };

        Thread first = new Thread(worker);
        Thread second = new Thread(worker);

        first.start();
        second.start();

        first.join();
        second.join();

        // Each iteration adds 1 and then 4, so this always prints 10000.
        System.out.println(counter.get());
    }
}
*/