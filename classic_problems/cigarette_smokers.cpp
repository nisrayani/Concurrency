#include <bits/stdc++.h>
using namespace std;

class CigaretteSmokers {

private:
  mutex mtx;
  bool p0smoked = false;
  bool p1smoked = false;
  bool p2smoked = false;

  bool isTobaccolAvl = false;
  bool isPaperAvl = false;
  bool isMatchesAvl = false;

  bool isTableFull = false;

  condition_variable cv;

public:
  CigaretteSmokers() {}

  void providePaperAndMatches(function<void()> placeIngredients) {
    unique_lock<mutex> lock(mtx);
    cv.wait(lock, [this]() { return !isTableFull; });

    isTableFull = true;
    isPaperAvl = true;
    isMatchesAvl = true;
    placeIngredients();
    cv.notify_all(); // Wake up any waiting smokers!

    cv.wait(lock, [this]() { return p0smoked == true; });
    p0smoked = false;
  }

  void provideTobaccoAndMatches(function<void()> placeIngredients) {
    unique_lock<mutex> lock(mtx);
    cv.wait(lock, [this]() { return !isTableFull; });

    isTableFull = true;
    isTobaccolAvl = true;
    isMatchesAvl = true;
    placeIngredients();
    cv.notify_all(); // Wake up any waiting smokers!

    cv.wait(lock, [this]() { return p1smoked == true; });
    p1smoked = false;
  }

  void provideTobaccoAndPaper(function<void()> placeIngredients) {
    unique_lock<mutex> lock(mtx);
    cv.wait(lock, [this]() { return !isTableFull; });

    isTableFull = true;
    isTobaccolAvl = true;
    isPaperAvl = true;
    placeIngredients();
    cv.notify_all(); // Wake up any waiting smokers!

    cv.wait(lock, [this]() { return p2smoked == true; });
    p2smoked = false;
  }

  void smokerWithTobacco(function<void()> smoke) {
    unique_lock<mutex> lock(mtx);
    cv.wait(lock, [this]() { return isMatchesAvl && isPaperAvl; });

    isMatchesAvl = false;
    isPaperAvl = false;
    isTableFull = false;

    smoke();

    p0smoked = true;
    cv.notify_all();
  }

  void smokerWithPaper(function<void()> smoke) {
    unique_lock<mutex> lock(mtx);
    cv.wait(lock, [this]() { return isMatchesAvl && isTobaccolAvl; });

    isMatchesAvl = false;
    isTobaccolAvl = false;
    isTableFull = false;

    smoke();

    p1smoked = true;
    cv.notify_all();
  }

  void smokerWithMatches(function<void()> smoke) {
    unique_lock<mutex> lock(mtx);
    cv.wait(lock, [this]() { return isTobaccolAvl && isPaperAvl; });

    isTobaccolAvl = false;
    isPaperAvl = false;
    isTableFull = false;

    smoke();

    p2smoked = true;
    cv.notify_all();
  }
};

int main() {
  CigaretteSmokers table;

  thread agent([&]() {
    table.providePaperAndMatches(
        []() { cout << "paper and matches placed" << endl; });
    table.provideTobaccoAndMatches(
        []() { cout << "tobacco and matches placed" << endl; });
    table.provideTobaccoAndPaper(
        []() { cout << "tobacco and paper placed" << endl; });
  });

  thread tobaccoSmoker([&]() {
    table.smokerWithTobacco([]() { cout << "tobacco smoker smokes" << endl; });
  });

  thread paperSmoker([&]() {
    table.smokerWithPaper([]() { cout << "paper smoker smokes" << endl; });
  });

  thread matchesSmoker([&]() {
    table.smokerWithMatches([]() { cout << "matches smoker smokes" << endl; });
  });

  agent.join();
  tobaccoSmoker.join();
  paperSmoker.join();
  matchesSmoker.join();

  return 0;
}