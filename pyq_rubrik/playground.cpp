// There is a playground that can be accessed by only one team at a time, with a
// maximum of 10 players allowed concurrently. Multiple players from different
// teams may attempt to access the playground simultaneously. How would you
// design the system to assign players to the playground while enforcing these
// constraints? (They will ask about different approaches you can take to avoid
// starvation of any player)

#include <bits/stdc++.h>
using namespace std;

class Playground {
private:
  int limit;

  int last_team_that_accessed_playground;

  int players_inside = 0;
  int team_inside = -1;

  mutex mtx;
  condition_variable cv;

  queue<int> waiting_queue;
  unordered_set<int> team_in_queue;

  void performPlay() { cout << "Playing" << endl; }

public:
  Playground(int limit) { this->limit = limit; }

  void play(int team) {
    unique_lock<mutex> lock(mtx);

    if (team_in_queue.find(team) == team_in_queue.end()) {
      team_in_queue.insert(team);
      waiting_queue.push(team);
    }

    cv.wait(lock, [&]() {
      return ((players_inside == 0 && !waiting_queue.empty() &&
               waiting_queue.front() == team) ||
              (players_inside < limit && team_inside == team));
    });

    players_inside++;
    if (players_inside == 1) {
      team_inside = team;
    }

    lock.unlock();

    performPlay();

    lock.lock();
    players_inside--;
    if (players_inside == 0) {
      team_inside = -1;
    }
    cv.notify_all();
  }
};

int main() { return 0; }
