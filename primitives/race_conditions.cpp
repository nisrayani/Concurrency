/*
Design a reusable inventory that supports concurrent purchases and restocking
without overselling or losing updates.

Implement the ThreadSafeInventory class:

ThreadSafeInventory(initialStock) initializes the available stock.
tryPurchase(quantity, onPurchased) purchases exactly quantity units if enough
stock is available. restock(quantity) adds exactly quantity units. available()
returns the current stock from a thread-safe snapshot. tryPurchase must
atomically check whether stock >= quantity and, if so, subtract quantity. Return
true for a successful purchase and false when there is insufficient stock.

Invoke onPurchased exactly once for a successful purchase and never for a
rejected purchase. The stock must already be decremented when the callback
begins. Run the callback without holding the inventory lock so other purchases,
restocks, and reads can progress while it executes. The method returns only
after its own callback finishes.

All successful purchases, restocks, and reads on one instance must be
linearizable. The stock must never become negative, and no restocked units may
be lost. Different inventory instances must be independent.

The judge supplies all callbacks. They return normally and do not call the same
inventory. Standard concurrency, callback, collection, lock, and thread APIs are
preloaded, so you do not need import, include, package, or using statements.
*/

#include <bits/stdc++.h>

using namespace std;

class ThreadSafeInventory {
public:
  int stock;
  mutex mtx;
  condition_variable cv;

  ThreadSafeInventory(int initialStock) { stock = initialStock; }

  bool tryPurchase(int quantity, function<void(int)> purchase) {
    unique_lock<mutex> lock(mtx);
    if (stock < quantity) {
      purchase(-1);
      return false;
    }

    stock -= quantity;
    purchase(stock);
    return true;
  }

  void restock(int quantity, function<void(int)> restock) {
    unique_lock<mutex> lock(mtx);
    stock += quantity;
    restock(stock);
  }

  int available() {
    lock_guard<mutex> lock(mtx);
    return stock;
  }
};

void purchase(string threadName, int current_stock) {
  if (current_stock == -1) {
    cout << threadName << " could not purchase, no available stock " << endl;
  } else {
    cout << threadName << " purchased, current available stock "
         << current_stock << endl;
  }
}

void restock(string threadName, int current_stock) {
  cout << threadName << " restocked, current available stock " << current_stock
       << endl;
}

void purchasingWorker(int quantity, ThreadSafeInventory &threadSafeInventory,
                      string threadName) {
  threadSafeInventory.tryPurchase(quantity, [threadName](int current_stock) {
    return purchase(threadName, current_stock);
  });
}

void restockingWorker(int quantity, ThreadSafeInventory &threadSafeInventory,
                      string threadName) {
  threadSafeInventory.restock(quantity, [threadName](int current_stock) {
    return restock(threadName, current_stock);
  });
}

int main() {

  ThreadSafeInventory threadSafeInventory(10);

  thread t1(purchasingWorker, 1, ref(threadSafeInventory),
            "[PURCHASING THREAD 1]");
  thread t2(purchasingWorker, 10, ref(threadSafeInventory),
            "[PURCHASING THREAD 2]");
  thread t3(restockingWorker, 9, ref(threadSafeInventory),
            "[RESTOCKING THREAD 2]");
  thread t4(restockingWorker, 1, ref(threadSafeInventory),
            "[RESTOCKING THREAD 2]");

  t1.join();
  t2.join();
  t3.join();
  t4.join();

  return 0;
}