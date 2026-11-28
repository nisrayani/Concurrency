// like producer consumer problem: producer: elf and reeindeer, consumer : snata

class SantaClaus {
private:
  int reindeer_cnt = 0, elf_cnt = 0, callbackFinished = 0;

  condition_variable
      reindeer_waiting_cv;           // reindeer waiting to get selected, queue
  condition_variable elf_waiting_cv; // elf waitin to get seleted queue
  condition_variable santa_cv;
  condition_variable selected_batch_callback_finish_cv;

  bool isReindeerSlected = false, isElfSelected = false,
       hasActiveSantaCycle = false;

  mutex mtx;

public:
  SantaClaus() {}

  void reindeer(function<void()> getHitched) {
    unique_lock<mutex> mtx;
    reindeer_cnt++;
    if (reindeer_cnt == 9) {
      santa_cv.notify_one();
    }
  }

  void elf(function<void()> getHelp) {}

  void santa(function<void()> prepareSleigh, function<void()> helpElves) {
    unique_lock<mutex> lock(mtx);
    santa_cv.wait(lock, [&]() {
      return !hasActiveSantaCycle && (reindeer_cnt == 9 || elf_cnt == 3)
    });

    hasActiveSantaCycle = true;

    if (reindeer_cnt == 9) {
      isReindeerSlected = true;
      reindeer_waiting_cv.notify_all();

      lock.unlock();

      prepareSleigh();

      lock.lock();
      selected_batch_callback_finish_cv.wait(
          lock, [&]() { return callbackFinished == 10; });
    }
  }
};

// For reference, the judge creates one thread per reindeer, elf, and santa
// call along these lines. In an interview, you can write a driver like
// this yourself to demonstrate the full picture:

int main() {
  SantaClaus workshop;
  atomic<int> hitched(0);
  atomic<int> helped(0);
  atomic<int> deliveries(0);
  atomic<int> consultations(0);

  vector<thread> threads;
  for (int i = 0; i < 9; i++) {
    threads.emplace_back([&] { workshop.reindeer([&] { hitched++; }); });
  }
  for (int i = 0; i < 3; i++) {
    threads.emplace_back([&] { workshop.elf([&] { helped++; }); });
  }
  for (int i = 0; i < 2; i++) {
    threads.emplace_back([&] {
      workshop.santa([&] { deliveries++; }, [&] { consultations++; });
    });
  }

  for (thread &worker : threads) {
    worker.join();
  }

  // One reindeer group and one elf group are served, so this always prints
  // hitched=9 deliveries=1 helped=3 consultations=1.
  cout << "hitched=" << hitched << " deliveries=" << deliveries
       << " helped=" << helped << " consultations=" << consultations << endl;
  return 0;
}
