
#include <bits/stdc++.h>
using namespace std;

class H2O {
public:
  counting_semaphore<> hyd{2};
  binary_semaphore oxy{0};
  int hyd_cnt = 0;

  // HHO, HHO
  H2O() {}

  void hydrogen(function<void()> releaseHydrogen) {
    hyd.acquire();

    releaseHydrogen();

    hyd_cnt++;

    if (hyd_cnt == 2) {
      oxy.release();
    }
  }

  void oxygen(function<void()> releaseOxygen) {
    oxy.acquire();

    releaseOxygen();

    // reset
    hyd_cnt = 0;

    hyd.release(2);
  }
};

// For reference,
//     the judge creates one thread per atom in the water string along these
//         lines.In an interview,
//     you can write a driver like this yourself to demonstrate the full picture
//     :

int main() {
  H2O h2o;
  string output;
  mutex outputMutex;

  auto releaseHydrogen = [&]() {
    lock_guard<mutex> guard(outputMutex);
    output += 'H';
  };
  auto releaseOxygen = [&]() {
    lock_guard<mutex> guard(outputMutex);
    output += 'O';
  };

  string water = "OOHHHH";
  vector<thread> atoms;
  for (char atom : water) {
    if (atom == 'H') {
      atoms.emplace_back([&]() { h2o.hydrogen(releaseHydrogen); });
    } else {
      atoms.emplace_back([&]() { h2o.oxygen(releaseOxygen); });
    }
  }
  for (thread &atom : atoms) {
    atom.join();
  }

  int molecules = 0;
  for (size_t i = 0; i + 2 < output.size(); i += 3) {
    int hydrogens = 0;
    for (size_t j = i; j < i + 3; j++) {
      if (output[j] == 'H') {
        hydrogens++;
      }
    }
    if (hydrogens == 2) {
      molecules++;
    }
  }

  // Every group of three atoms bonds as two H and one O, so this always
  cout << molecules << endl;
  return 0;
}
