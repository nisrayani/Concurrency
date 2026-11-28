#include <bits/stdc++.h>
using namespace std;

class LRUCache {
private:
  struct Node {
    int key;
    int value;
    Node *prev;
    Node *next;

    Node(int key1, int value1) {
      key = key1;
      value = value1;
      next = nullptr;
      prev = nullptr;
    }
  };

  vector<unordered_map<int, Node *>> hashTable;
  vector<pair<Node *, Node *>> hashedLinkedlist;

  vector<mutex> mtx;

  int shards = 4;

  int capacity;

  // we will have map for each shard

  int getShard(int key) { return ((key % shards) + shards) % shards; }

  void removeNodeFromCurrentPostion(Node *node, int shard) {
    Node *head = hashedLinkedlist[shard].first;
    Node *tail = hashedLinkedlist[shard].second;

    Node *nodePrev = node->prev;
    Node *nodeNext = node->next;

    nodePrev->next = nodeNext;
    nodeNext->prev = nodePrev;
  }

  void addToTail(Node *node, int shard) {
    Node *head = hashedLinkedlist[shard].first;
    Node *tail = hashedLinkedlist[shard].second;

    Node *tailPrev = tail->prev;

    tailPrev->next = node;
    node->prev = tailPrev;

    node->next = tail;
    tail->prev = node;
  }

  void removeLru(int shard) {
    Node *head = hashedLinkedlist[shard].first;
    Node *tail = hashedLinkedlist[shard].second;

    if (head->next == tail) {
      return;
    }

    Node *node = head->next;

    Node *nodeNext = node->next;

    head->next = nodeNext;
    nodeNext->prev = head;

    // remove from map as well
    int k = node->key;
    hashTable[idx].erase(hashTable[idx].find(k));

    delete node;
  }

public:
  LRUCache(int shards) {
    this->shards = shards;
    this->capacity = capacity;

    hashTable.resize(shards);
    hashedLinkedlist.resize(shards);
    mtx.resize(shards);

    for (int i = 0; i < n; i++) {
      Node *head = new Node(-1, -1);
      Node *tail = new Node(-1, -1);

      hashedLinkedlist[i].first = head;
      hashedLinkedlist[i].second = tail;
    }
  }

  optional<int> get(int k) {
    int idx = getShard(k);

    unique_lock<mutex> lock(mtx[idx]);

    if (hashTable[idx].find(k) == hashTable.end()) {
      return nullopt;
    } else {
      Node *node = hashTable[idx][k];

      int x = node->value;

      removeNodeFromCurrentPostion(node, idx);
      addToTail(node, idx);

      return x;
    }
  }

  void put(int k, int val) {
    int idx = getShard(k);

    unique_lock<mutex> lock(mtx[idx]);

    if (hashTable[idx].find(k) != hashTable.end()) {
      // update
      Node *node = hashTable[idx][k];

      node->value = val;

      removeNodeFromCurrentPostion(node, idx);
      addToTail(node, idx);
    } else if (hashTable[idx].find(k) == hashTable.end() &&
               hashTable[idx].size() < capacity) {
      Node *node = new Node(k, val);
      addToTail(node, idx);
    } else {
      // remove lru
      removeLru();

      addToTail(node, idx);
    }
  }
}