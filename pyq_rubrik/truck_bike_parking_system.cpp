#include <bits/stdc++.h>
using namespace std;

class Parking {
private:
  int capacity;

  vector<int> lot;

  mutex mtx;
  int empt;
  int full = 0;

public:
  Parking(int capacity) {
    this->capacity = capacity;
    this->empty = capacity;

    lot.resize(capacity, 0);
  }

  void park(string type) {}

  void unpark() {}
}


int main(){

  return 0;
}