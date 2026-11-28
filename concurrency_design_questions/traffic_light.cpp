#include <bits/stdc++.h>
using namespace std;

class TrafficLight {
private:
  int turn;
  mutex mtx;

public:
  TrafficLight() { turn = 1; }

  void carArrived(int carId, int roadId, int direction,
                  function<void()> turnGreen, function<void()> crossCar) {
    unique_lock<mutex> lock(mtx);

    if (turn != roadId) {
      turn = roadId;
      turnGreen();
    }
    crossCar();
  }
};

// For reference, the judge creates and runs threads against your class
// along these lines, with more threads that all start at the same time
// to force contention. In an interview, you can write a driver like this
// yourself to demonstrate the full picture:

int main() {
  TrafficLight light;
  int crossings = 0;

  vector<thread> cars;
  for (int carId = 1; carId <= 4; carId++) {
    int roadId = carId % 2 + 1;
    cars.emplace_back([&light, &crossings, carId, roadId] {
      light.carArrived(carId, roadId, 1, [] {}, [&] { crossings++; });
    });
  }

  for (thread &car : cars) {
    car.join();
  }

  // Every car crosses exactly once, so this always prints 4.
  cout << crossings << endl;
  return 0;
}
