class ThreadPool {
public:
  queue<function<void()>> q;
  condition_variable consumer_cv;
  mutex sharedmtx;
  bool isPoolClosed;

  vector<thread> workerthread;

  ThreadPool(int workerCount) {
    isPoolClosed = false;
    // initialse workerCountThreads with function tryConsuming
    for (int i = 0; i < workerCount; i++) {
      // everythread endlessly tries to consumes unless pool is closed
      workerthread.emplace_back([this, i]() { tryConsuming(i); });
    }
  }

  // ~ThreadPool() {
  //   if (!isPoolClosed) {
  //     shutdown();
  //   }
  // }

  void tryConsuming(int thread) {
    while (1) {
      unique_lock<mutex> lock(sharedmtx);
      // if pool is closed return
      // else wait until you have some task submitted on to queue
      consumer_cv.wait(lock, [this]() {
        if (q.size() > 0) {
          return true;
        }

        if (q.size() == 0 && isPoolClosed) {
          return true;
        }

        // if q.size()==0 just wait so returns false

        return false;
      });

      // case 1 queue is empty and pool is clsoed, no producer will ever
      // publish task clsoe the consuming thread also, nothing to consume
      if (isPoolClosed && q.size() == 0) {
        // cout << "Thread " << thread
        //      << " is returning  current q size:" << q.size() << endl;
        return;
      }

      // cout << "Thread " << thread
      //      << " is trying to consume  current q size:" << q.size() << endl;

      // some task in the queue
      // execute q.front() function
      function<void()> task = q.front();
      q.pop();

      // relaese the share mtx here, sicne tasks can be executed in parallel
      // even if you keep the shared mtx it might endup in deadlock
      /// i.e what if the task() itself has something like pool.submit
      // then this thread becomes self-deadlock
      lock.unlock();

      // excute task independently
      task();

      // whom should this wake up
      // no one, because there may one one task that can be psuhed by
      // submit, this thread already did that work so even if we wake up other
      // consumer threads this is of no use

      // there is no point in waking up producer sicne producers can endless
      // produce there is no limit or anything only thing producer should take
      // care ifis poolShutdown but in this case shutdown() should take care of
      // waking up the producer threads also consumers
    }
  }

  bool submit(function<void()> task) {
    // noe there is no restriction on producing,we can endlessly produce
    // only thing is there should only be one thread doing work either producing
    // or consuming - taken care by shared mutex
    // only case if poolclsoed clsoe submitting
    unique_lock<mutex> lock(sharedmtx);

    if (isPoolClosed) {
      return false;
    }

    // else publish the task
    // cout << "published task to queue" << endl;
    q.push(task);

    // whom should we notify?
    // we should notify one consumer thread
    consumer_cv.notify_one();
    return true;
  }

  void shutdown() {
    unique_lock<mutex> lock(sharedmtx);
    if (isPoolClosed)
      return;

    isPoolClosed = true;
    consumer_cv.notify_all();
    lock.unlock();

    for (thread &t : workerthread) {
      // t.join(); -> this si wrong since what if shutdown is called twice then
      // you would be trying to jon threads which are already joined so befre
      // joining just check if they are joinable i.e thraeds still active
      if (t.joinable()) {
        t.join();
      }
    }
  }
};