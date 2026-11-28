// // There is a playground that can be accessed by only one team at a time, with a
// // maximum of 10 players allowed concurrently. Multiple players from different
// // teams may attempt to access the playground simultaneously. How would you
// // design the system to assign players to the playground while enforcing these
// // constraints? (They will ask about different approaches you can take to avoid
// // starvation of any player)

// // to vaoid startvation use round robin

// #include <bits/stdc++.h>
// using namespace std;

// class Playground {
// private:
//   int capacity;

//   int last_team_that_accessed_playground;

//   int players_inside = 0;
//   int team_inside = -1;

//   mutex mtx;
//   condition_variable cv;

//   queue<int> waiting_queue;
//   unordered_set<int> team_in_queue;
//   unordered_map<int, int> teamToWaitingPlayersCnt;

//   void performPlay() { cout << "Playing" << endl; }

// public:
//   Playground(int capacity) { this->capacity = capacity; }

//   void play(int team) {
//     unique_lock<mutex> lock(mtx);

//     teamToWaitingPlayersCnt[team]++;

//     // add the team to the waiting queue
//     if (team_in_queue.find(team) == team_in_queue.end()) {
//       // add that in waiting queue
//       waiting_queue.push(team);
//       team_in_queue.insert(team);
//     }

//     // wait until its your turn
//     cv.wait(lock, [&]() {
//       return ((team_inside == -1 && waiting_queue.front() == team) ||
//               (team_inside == team && players_inside < capacity));
//     });

//     cerr << "Processing team: " << team << endl;

//     teamToWaitingPlayersCnt[team]--;
//     players_inside++;

//     if (team_inside == -1) {
//       team_inside = team;
//     }
//     cv.notify_all();
//     lock.unlock();

//     performPlay();

//     lock.lock();
//     cerr << "Processed team:" << team
//          << " left players here:" << teamToWaitingPlayersCnt[team] << endl;
//     players_inside--;
//     if (players_inside == 0) {
//       team_inside = -1;
//       // pop from waiting queue
//       waiting_queue.pop();
//       team_in_queue.erase(team_in_queue.find(team));

//       // if we still have some more team members left, to the back
//       if (teamToWaitingPlayersCnt[team] > 0) {
//         waiting_queue.push(team);
//         team_in_queue.insert(team);
//       }
//     }

//     cv.notify_all();
//   }
// };

// int main() {
//   // Initialize playground with a capacity of 3 players max at a time
//   Playground playground(3);

//   vector<thread> threads;

//   // Simulate 5 players from Team 1 and 5 players from Team 2 trying to play
//   // simultaneously
//   for (int i = 0; i < 5; ++i) {
//     threads.emplace_back([&playground, i]() {
//       // cout << "Team 1 player " << i << " arriving\n";
//       playground.play(1);
//     });

//     threads.emplace_back([&playground, i]() {
//       // cout << "Team 2 player " << i << " arriving\n";
//       playground.play(2);
//     });
//   }

//   // Wait for all player threads to finish
//   for (auto &t : threads) {
//     t.join();
//   }

//   cout << "All players have successfully finished playing!" << endl;
//   return 0;
// }
