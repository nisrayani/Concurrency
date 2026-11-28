class UnisexBathroom
{
public:
  counting_semaphore<> permits;
  binary_semaphore female{1};
  binary_semaphore male{1};

  UnisexBathroom(int capacity) : permits(capacity) {}

  void useMale(function<void()> useBathroom)
  {

    // useBathroom() performs one visit. Do not change or remove this line.
    useBathroom();
  }

  void useFemale(function<void()> useBathroom)
  {

    // useBathroom() performs one visit. Do not change or remove this line.
    useBathroom();
  }
};

/*
For reference, the judge creates and runs threads against your class
along these lines, with more threads that all start at the same time
to force contention. In an interview, you can write a driver like this
yourself to demonstrate the full picture:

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
*/