#include <bits/stdc++.h>
using namespace std;

class CigaretteSmokers {
public:
  binary_semaphore table{1};
  binary_semaphore tobacco_person{0};
  binary_semaphore paper_person{0};
  binary_semaphore matches_person{0};

  CigaretteSmokers() {}

  void providePaperAndMatches(function<void()> placeIngredients) {
    table.acquire();
    placeIngredients();
    tobacco_person.release();

    table.acquire();
    table.release();
  }

  void provideTobaccoAndMatches(function<void()> placeIngredients) {
    table.acquire();
    placeIngredients();
    paper_person.release();

    table.acquire();
    table.release();
  }

  void provideTobaccoAndPaper(function<void()> placeIngredients) {
    table.acquire();
    placeIngredients();
    matches_person.release();

    table.acquire();
    table.release();
  }

  void smokerWithTobacco(function<void()> smoke) {
    tobacco_person.acquire();
    smoke();
    table.release();
  }

  void smokerWithPaper(function<void()> smoke) {
    paper_person.acquire();
    smoke();
    table.release();
  }

  void smokerWithMatches(function<void()> smoke) {
    matches_person.acquire();
    smoke();
    table.release();
  }
};

// For reference, the judge creates one thread per agent and smoker role
// along these lines. In an interview, you can write a driver like this
// yourself to demonstrate the full picture:
#include <bits/stdc++.h>
#include <semaphore>
#include <thread>
using namespace std;

int main() {
  CigaretteSmokers cs;

  atomic<int> smokeCount = 0;
  atomic<int> placeCount = 0;

  auto placeIngredients = [&]() {
    placeCount++;
    cout << "Ingredients placed\n";
  };

  auto smoke = [&]() {
    smokeCount++;
    cout << "Smoker is smoking\n";
  };

  // Three smoker threads
  thread tobaccoSmoker([&]() { cs.smokerWithTobacco(smoke); });

  thread paperSmoker([&]() { cs.smokerWithPaper(smoke); });

  thread matchesSmoker([&]() { cs.smokerWithMatches(smoke); });

  // Agent thread
  thread agent([&]() {
    cs.providePaperAndMatches(placeIngredients);
    cs.provideTobaccoAndMatches(placeIngredients);
    cs.provideTobaccoAndPaper(placeIngredients);
  });

  agent.join();

  // Join smokers
  tobaccoSmoker.join();
  paperSmoker.join();
  matchesSmoker.join();

  cout << "Ingredients placed: " << placeCount << '\n';
  cout << "Times smoked: " << smokeCount << '\n';

  return 0;
}
