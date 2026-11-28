class UnisexBathroom {
private:
  int female_inside = 0, female_waiting = 0;
  int male_inside = 0, male_waiting = 0;

  condition_variable female_cv, male_cv;
  mutex mtx;

  int capacity;

  int last_used_group = -1; // -1: none, 0; femal, 1:male

public:
  UnisexBathroom(int capacity) { this->capacity = capacity; }

  void useMale(function<void()> useBathroom) {
    unique_lock<mutex> lock(mtx);
    male_waiting++;

    male_cv.wait(lock, [&]() {
      if (female_inside > 0) {
        return false;
      }

      if (female_inside == 0 && male_inside > 0 && male_inside == capacity) {
        return false;
      }

      if (female_inside == 0 &&male_inside == 0 &&last_used_group = 2) {
        return false;
      }

      return true;
    });

    male_inside++;

    lock.unlock();

    useBathroom();

    lock.lock();
    male_inside--;

    male_cv.notify_one();
    female_cv.notify_all();
  }

  void useFemale(function<void()> useBathroom) {

    cv.wait_for(lock, chrono::milliseconds(timeout), );

    sm.try_lock_for(lock, chrono::milliseconds(timeout));

    auto now = chrono::system_clock::now();

    auto duration = now.time_since_epoch();

    auto milliseconds =
        chrono::duration_cast<chrono::milliseconds>(duration).count();

    // useBathroom() performs one visit. Do not change or remove this line.
    useBathroom();
  }
};

auto now = chrono::system_clock::now();
auto duration = now.time_since_epch();
auto milliseconds =
    chrono::duration_cast<chrono::milliseconds>(duration).count();
// For reference,
//     the judge creates and runs threads against your class along these lines,
//     with more threads that all start at the same time to force contention.In
//         an interview,
//     you can write a driver like this yourself to demonstrate the full picture
//     :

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
