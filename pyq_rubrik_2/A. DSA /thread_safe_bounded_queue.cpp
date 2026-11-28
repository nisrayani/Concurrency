// Implement a thread-safe bounded queue (ThreadSafeQueue<T>) for a
// multi-producer, single-consumer scenario using only std::atomic variables
// (lock-free ring buffer style) instead of a std::mutex and condition_variable.
// Write a test with 4 producer threads pushing integers concurrently and 1
// consumer thread popping them

class ThreadSafeQueue {
  atomic<queue<int>> q;

public:
  ThreadSafeQueue() {}

  void push() { int x = q.front().load(); }
}