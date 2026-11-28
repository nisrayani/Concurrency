#include <bits/stdc++.h>
using namespace std;

template <typename K, typename V>

class LRUCache {
private:
  struct Node {
    K key;
    V value;
    Node *prev;
    Node *next;

    Node(K key1, V value1) {
      key = key1;
      value = value1;

      prev = nullptr;
      next = nullptr;
    }
  };

  Node *head;
  Node *tail;

  unordered_map<K, Node *> mp;

  int capacity;

  // helper functions
  void removeNodeFromCurrentPostion(Node *node) {
    // remove from curr postion
    Node *nodeNext = node->next;
    Node *nodePrev = node->prev;

    // join this node prev and node next
    nodeNext->prev = nodePrev;
    nodePrev->next = nodeNext;
  }

  void joinNodeToTail(Node *node) {
    // move this to tail
    Node *tailPrev = tail->prev;

    tailPrev->next = node;
    node->next = tail;

    tail->prev = node;
    node->prev = tailPrev;
  }

  void removeLeastRecentlyUsed() {
    Node *headNext = head->next;
    if (headNext == tail) {
      // empty list
      return;
    }

    removeNodeFromCurrentPostion(headNext);

    mp.erase(mp.find(headNext->key));

    delete headNext;
  }

public:
  LRUCache(int capacity) {
    head = new Node(K(), V());
    tail = new Node(K(), V());

    this->head->next = tail;
    this->tail->prev = head;

    this->capacity = capacity;
  }

  optional<V> get(const K &k) {
    if (mp.find(k) == mp.end()) {
      return nullopt;
    }

    Node *node = mp[k];

    V x = node->value;

    removeNodeFromCurrentPostion(node);
    joinNodeToTail(node);

    return x;
  }

  void put(const K &k, V val) {
    // add at tail,
    // tail : most recent
    // head: least recent

    if (mp.find(k) != mp.end()) {
      // update the existing one
      Node *node = mp[k];
      node->value = val;

      removeNodeFromCurrentPostion(node);

      // mov ethis to most recent place
      joinNodeToTail(node);
    } else if (mp.find(k) == mp.end() && mp.size() < capacity) {
      // create new node
      Node *newNode = new Node(k, val);
      mp[k] = newNode;

      // mov ethis to most recent place
      joinNodeToTail(newNode);
    } else if (mp.find(k) == mp.end() && mp.size() == capacity) {
      // remove the least recently used
      removeLeastRecentlyUsed();

      // create new node
      Node *newNode = new Node(k, val);
      mp[k] = newNode;

      // mov ethis to most recent place
      joinNodeToTail(newNode);
    }
  }
};