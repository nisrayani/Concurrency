class ConcurrentHashMap {
private:
  vector<unordered_map<int, int>> mp;

public:
  ConcurrentHashMap(int stripeCount) { mp.resize(stripeCount); }

  void put(int key, int value) {}

  int get(int key) { return -1; }

  void remove(int key) {}

  int increment(int key, int delta) { return -1; }

  int size() { return 0; }
};

/*
For reference, the judge creates and runs threads against your class
along these lines, with more threads that all start at the same time
to force contention. In an interview, you can write a driver like this
yourself to demonstrate the full picture:

int main() {
    ConcurrentHashMap table(8);

    auto worker = [&table]() {
        for (int i = 0; i < 1000; i++) {
            table.increment(7, 1);
        }
    };

    thread first(worker);
    thread second(worker);

    first.join();
    second.join();

    // Each increment is one atomic read-modify-write, so this always prints
2000. cout << table.get(7) << endl; return 0;
}
*/