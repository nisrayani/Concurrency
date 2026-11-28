#include <bits/stdc++.h>
using namespace std;

class PlaygroundRoundRobin {
private:
  int capacity;
  int players_inside = 0;
  int team_inside = -1;
  int current_batch_count = 0;

  mutex mtx;
  condition_variable cv;

  queue<int> waiting_teams;
  unordered_set<int> team_in_queue; // to avoid duplicate entries

  unordered_map<int, int> waiting_players;

  void performPlay() { this_thread::sleep_for(chrono::milliseconds(50)); }

public:
  PlaygroundRoundRobin(int capacity) : capacity(capacity) {}

  void play(int team) {
    unique_lock<mutex> lock(mtx);

    waiting_players[team]++;

    if (team_in_queue.find(team) == team_in_queue.end()) {
      waiting_teams.push(team);
      team_in_queue.insert(team);
    }

    // wait until its our turn

    cv.wait(lock, [&]() {
      return ((team_inside == -1 && waiting_teams.front() == team) ||
              (team_inside == team && players_inside < capacity &&
               current_batch_count < capacity));
    });
    waiting_players[team]--;
    players_inside++;
    current_batch_count++;
    if (team_inside == -1) {
      team_inside = team;
    }
    cv.notify_all();

    cerr << "Processing team:" << team << endl;
    lock.unlock();

    performPlay();

    lock.lock();
    cerr << "Processed team:" << team
         << " left players:" << waiting_players[team] << endl;
    players_inside--;
    if (players_inside == 0) {
      // remove team fo queue
      waiting_teams.pop();
      team_in_queue.erase(team_in_queue.find(team));

      // reset
      team_inside = -1;
      current_batch_count = 0;

      // if the team still has waiting players add to end of queue
      if (waiting_players[team] > 0) {
        waiting_teams.push(team);
        team_in_queue.insert(team);
      }
    }

    cv.notify_all();
  }
};

int main() {
  // Initialize playground with a capacity of 3 players max at a time
  PlaygroundRoundRobin playground(3);

  vector<thread> threads;

  // Simulate 5 players from Team 1 and 5 players from Team 2 trying to play
  // simultaneously
  for (int i = 0; i < 5; ++i) {
    threads.emplace_back([&playground, i]() {
      // cout << "Team 1 player " << i << " arriving\n";
      playground.play(1);
    });

    threads.emplace_back([&playground, i]() {
      // cout << "Team 2 player " << i << " arriving\n";
      playground.play(2);
    });
  }

  // Wait for all player threads to finish
  for (auto &t : threads) {
    t.join();
  }

  cout << "All players have successfully finished playing!" << endl;
  return 0;
}
