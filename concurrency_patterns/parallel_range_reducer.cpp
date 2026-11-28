#include <bits/stdc++.h>
using namespace std;

class ParallelRangeReducer {
public:
  ParallelRangeReducer(int maxThreads, int sequentialThreshold) {}

  long long reduce(const vector<int> &values,
                   function<long long(int)> transform) {

    return 0;
  }
};

/*
For reference, the judge calls your class along these lines. In an
interview, you can write a driver like this yourself to demonstrate the
full picture:

int main() {
    ParallelRangeReducer reducer(4, 2);
    vector<int> values = {1, 2, 3, 4};

    long long total = reducer.reduce(values, [](int value) {
        return static_cast<long long>(value) * value;
    });

    // The squares 1, 4, 9, and 16 sum to 30, so this always prints 30.
    cout << total << endl;
    return 0;
}
*/