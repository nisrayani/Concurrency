/*
Design a bank account whose balance can be accessed safely by many threads.

Implement the BankAccount class:

BankAccount(initialBalance) creates an account with the given balance.
deposit(amount) adds amount to the balance.
withdraw(amount) subtracts amount and returns true if sufficient funds are
available. Otherwise, it leaves the balance unchanged and returns false.
getBalance() returns the current balance.
Every operation must be thread-safe and linearizable. In particular, checking
the balance and subtracting a withdrawal must be one atomic operation.
Concurrent withdrawals must never make the balance negative.

Different BankAccount instances must synchronize independently. The judge
creates all customer threads; your class should protect its state rather than
create threads itself.

Standard concurrency and thread APIs are preloaded, so you do not need import,
include, package, or using statements.
*/

#include <bits/stdc++.h>

using namespace std;

class BankAccountManager {
public:
  int balance;
  mutex mtx;
  BankAccountManager(int amount) { balance = amount; }

  void deposit(int amount) {
    mtx.lock();
    balance += amount;
    mtx.unlock();
  }

  void withdraw(int amount) {
    mtx.lock();
    balance -= amount;
    mtx.unlock();
  }

  int getBalance() {
    lock_guard<mutex> lock(mtx);
    return balance;
  }
};

void depositWorker(int amount, BankAccountManager &bankAccountManager,
                   mutex &mtx, string threadName) {

  mtx.lock();
  bankAccountManager.deposit(amount);
  cout << threadName << " Current Balance is "
       << bankAccountManager.getBalance() << endl;
  mtx.unlock();
}

void withdrawWorker(int amount, BankAccountManager &bankAccountManager,
                    mutex &mtx, string threadName) {

  mtx.lock();
  bankAccountManager.withdraw(amount);
  cout << threadName << " Current Balance is "
       << bankAccountManager.getBalance() << endl;
  mtx.unlock();
}

int main() {
  mutex mtx;
  BankAccountManager bankAccountManager(100);

  thread t1(depositWorker, 100, ref(bankAccountManager), ref(mtx),
            "[DEPOSIT THREAD 1]");
  thread t2(depositWorker, 100, ref(bankAccountManager), ref(mtx),
            "[DEPOSIT THREAD 2]");
  thread t3(withdrawWorker, 100, ref(bankAccountManager), ref(mtx),
            "[WITHDRAW THREAD 1]");
  thread t4(withdrawWorker, 100, ref(bankAccountManager), ref(mtx),
            "[WITHDRAW THREAD 2]");

  t1.join();
  t2.join();
  t3.join();
  t4.join();

  cout << "Final Balance is " << bankAccountManager.getBalance() << endl;

  return 0;
}