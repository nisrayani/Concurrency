// Thread-safe LRU cache with striped locks (N shards, one mutex per shard).
//
// WHAT "CORRECT" MEANS (say this out loud in the interview)
//  * Per-key linearizability. Every get/put takes effect at ONE instant: the
//  moment it
//    does its map lookup/update while holding its shard's mutex. That is the
//    linearization point. Operations on the same key are totally ordered by
//    that mutex; operations on different keys touch different entries, so they
//    commute.
//  * Eviction happens inside put()'s critical section, so no thread can ever
//  observe a
//    shard above its capacity.
//  * LRU order is PER SHARD, not global: the victim is the least recently used
//  entry of
//    the shard the new key hashes to. That is the price of striping (an
//    exactly-global LRU needs a single lock). Skewed keys can therefore leave
//    other shards underused.
//  * size() locks every shard in index order (fixed lock order => no deadlock),
//  so it is
//    a consistent snapshot rather than a sum of racy reads.
//  * get() returns a COPY made under the lock. A reference/pointer into the
//  list would
//    dangle as soon as another thread evicts the entry.
//  * The evicted entry is destroyed AFTER the shard lock is released, so a slow
//  value
//    destructor (or an eviction callback, if you add one) does not block the
//    shard.
#include <bits/stdc++.h>
using namespace std;

template <class K, class V, class Hash = std::hash<K>> class StripedLRU {
  using Entry = pair<K, V>;
  using List = list<Entry>;
  struct Shard {
    mutable mutex mu;
    size_t cap = 0;
    List lru; // front = most recently used
    unordered_map<K, typename List::iterator, Hash> idx;
  };
  vector<unique_ptr<Shard>> shards_;
  Hash hash_;

  Shard &shardFor(const K &k) const {
    size_t h = hash_(k);
    h ^=
        h >>
        33; // std::hash<int> is the identity; spread it before taking a modulus
    h *= 0xff51afd7ed558ccdULL;
    h ^= h >> 33;
    return *shards_[h % shards_.size()];
  }

public:
  explicit StripedLRU(size_t capacity, size_t numShards = 16) {
    if (numShards == 0 || capacity < numShards)
      throw invalid_argument("need capacity >= numShards >= 1");
    size_t base = capacity / numShards, extra = capacity % numShards;
    for (size_t i = 0; i < numShards; ++i) {
      auto s = make_unique<Shard>();
      s->cap = base + (i < extra ? 1 : 0);
      shards_.push_back(std::move(s));
    }
  }

  optional<V> get(const K &key) {
    Shard &s = shardFor(key);
    lock_guard<mutex> lk(s.mu);
    auto it = s.idx.find(key);
    if (it == s.idx.end())
      return nullopt;
    s.lru.splice(s.lru.begin(), s.lru,
                 it->second);  // O(1) move to MRU, iterators stay valid
    return it->second->second; // copy out while still locked
  }

  void put(const K &key, V value) {
    Shard &s = shardFor(key);
    optional<Entry>
        evicted; // declared before the lock => destroyed after unlock
    lock_guard<mutex> lk(s.mu);
    auto it = s.idx.find(key);
    if (it != s.idx.end()) {
      it->second->second = std::move(value);
      s.lru.splice(s.lru.begin(), s.lru, it->second);
      return;
    }
    if (s.lru.size() == s.cap) {
      evicted.emplace(std::move(s.lru.back()));
      s.idx.erase(evicted->first);
      s.lru.pop_back();
    }
    s.lru.emplace_front(key, std::move(value));
    s.idx.emplace(key, s.lru.begin());
  }

  size_t size() const {
    vector<unique_lock<mutex>> locks; // always ascending shard order
    for (auto &s : shards_)
      locks.emplace_back(s->mu);
    size_t n = 0;
    for (auto &s : shards_)
      n += s->lru.size();
    return n;
  }

  size_t capacity() const {
    size_t c = 0;
    for (auto &s : shards_)
      c += s->cap;
    return c;
  }
};

// ------------------------------------------------------------------ tests
static void check(bool ok, const char *msg) {
  if (!ok) {
    fprintf(stderr, "FAIL: %s\n", msg);
    exit(1);
  }
}

static void testSemantics() {
  StripedLRU<int, int> c(2, 1); // one shard == exact LRU
  c.put(1, 10);
  c.put(2, 20);
  check(c.get(1).value_or(-1) == 10, "hit");
  c.put(3, 30); // evicts 2, the LRU
  check(!c.get(2).has_value(), "2 should be evicted");
  check(c.get(1).has_value() && c.get(3).has_value(), "1 and 3 present");
  c.put(1, 11);
  check(*c.get(1) == 11, "update in place");
  check(c.size() == 2, "size stays at capacity");
  printf("semantics ok\n");
}

struct Val {
  int key, tid, seq;
};

static double stress(size_t shards, int opsPerThread) {
  const size_t CAP = 256;
  StripedLRU<int, Val> c(CAP, shards);
  atomic<bool> stop{false};
  atomic<long> badValues{0}, sizeViolations{0};

  thread monitor(
      [&] { // size() is a consistent snapshot, so it must never exceed CAP
        while (!stop) {
          if (c.size() > CAP)
            ++sizeViolations;
          this_thread::sleep_for(1ms);
        }
      });

  auto t0 = chrono::steady_clock::now();
  vector<thread> ts;
  for (int t = 0; t < 8; ++t)
    ts.emplace_back([&, t] {
      mt19937 rng(t);
      for (int i = 0; i < opsPerThread; ++i) {
        int key = rng() % 1000;
        if (rng() % 3 == 0)
          c.put(key, Val{key, t, i});
        else if (auto v = c.get(key))
          if (v->key != key)
            ++badValues; // a value must always belong to its key
      }
    });
  for (auto &t : ts)
    t.join();
  double ms =
      chrono::duration<double, milli>(chrono::steady_clock::now() - t0).count();
  stop = true;
  monitor.join();

  check(badValues == 0, "value did not match its key");
  check(sizeViolations == 0, "observed size above capacity");
  check(c.size() <= CAP, "final size above capacity");
  return ms;
}

int main(int argc, char **argv) {
  int ops = argc > 1 ? atoi(argv[1]) : 100000;
  testSemantics();
  double one = stress(1, ops), many = stress(16, ops);
  printf(
      "stress ok (8 threads x %d ops)  1 shard: %.0f ms   16 shards: %.0f ms\n",
      ops, one, many);
}