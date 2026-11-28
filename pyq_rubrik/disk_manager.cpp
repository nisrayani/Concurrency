// Assume there is a brand new disk and you have to assign a physical block for
// every logical block of data. If a physical block already has a logical block
// mapped, then add the new data to the same block else create the mapping and
// map the data. Retain the order of the data being mapped to a particular
// logical block. When the data for a particular logical is retrieved, it should
// give the latest data mapped to it.

// The data can be of any kind, that is, map, string, number, list, etc.

// Complete the following three methods:
// assign(logical block, data)- assign the data to a given physical block
// corresponding to the given logical block if it exists or create the mapping.
// retrieve(logical block)- print the latest data added to the given logical
// block print(logical block)- print all the data to the given logical block
// retaining the order in which data was added.

#include <bits/stdc++.h>
using namespace std;

template <typename T>

class DiskManager {
private:
  unordered_map<int, vector<T>> order;

  mutex mtx;
  condition_variable cv;

public:
  DiskManager() {}

  void assign(int logicalBlock, T data) {
    unique_lock<mutex> lock(mtx);
    order[logicalBlock].push_back(data);
  }

  T retrieve(int logicalBlock) {
    unique_lock<mutex> lock(mtx);
    return order[logicalBlock].back();
  }

  void print(int logicalBlock) {
    unique_lock<mutex> lock(mtx);
    for (auto v : order[logicalBlock]) {
      cout << v << " " << endl;
    }
  }
};

int main() {
  // Instantiate DiskManager for string data types
  DiskManager<string> disk;

  // Test Case 1: Sequential assignment and retrieval
  disk.assign(101, "Data_v1");
  disk.assign(101, "Data_v2");
  disk.assign(101, "Data_v3");

  cout << "Latest for 101 (Expected: Data_v3): " << disk.retrieve(101) << endl;

  cout << "All history for 101 (Expected: Data_v1 Data_v2 Data_v3):\n";
  disk.print(101);

  // Test Case 2: Multi-threaded concurrent assignment (Thread Safety Check)
  // Run this with -fsanitize=thread to ensure no race conditions
  thread t1([&]() {
    for (int i = 0; i < 50; i++) {
      disk.assign(202, "Thread1_Val_" + to_string(i));
    }
  });

  thread t2([&]() {
    for (int i = 0; i < 50; i++) {
      disk.assign(202, "Thread2_Val_" + to_string(i));
    }
  });

  t1.join();
  t2.join();

  cout << "Total items recorded for 202 under concurrency (Expected: 100):\n";
  // Quick check by printing or retrieving
  cout << "Latest for 202: " << disk.retrieve(202) << endl;

  return 0;
}