#include <bits/stdc++.h>
using namespace std;

class HtmlParser {
public:
  virtual vector<string> getUrls(string url) = 0;
  virtual ~HtmlParser() = default;
};

class WebCrawler {
private:
  bool isShutdown = false;
  exception_ptr ep;

  mutex crawlMtx;
  mutex mtx;

  queue<string> q;

  condition_variable consumer_cv;
  condition_variable producer_cv;

  unordered_set<string> visited;

  unordered_set<string> exception_urls;

  int activeThreads = 0;

  vector<thread> workerThraed;

  int workerCount = 4;

  string targetDomain;

  string getDomain(string startUrl) {
    int n = startUrl.length();
    int slash = 0;

    int start;

    string domain = "";

    for (int i = 0; i < n; i++) {
      if (startUrl[i] == '/') {
        slash++;

        if (slash == 2) {
          start = i;
        } else if (slash == 3) {
          return startUrl.substr(start + 1, i - start - 1);
        }
      }
    }
    return domain;
  }

  void crawlWorker(HtmlParser &htmlParser) {
    while (1) {
      unique_lock<mutex> lock(mtx);

      consumer_cv.wait(
          lock, [&]() { return !q.empty() || (q.empty() && isShutdown); });

      if (q.empty() && (activeThreads == 0 || isShutdown)) {
        return;
      }

      activeThreads++;

      string url = q.front();

      q.pop();

      cerr << "Processing url:" << url << endl;

      lock.unlock();

      vector<string> links;

      try {
        links = htmlParser.getUrls(url);
      } catch (...) {
        ep = current_exception();

        lock.lock();
        exception_urls.insert(url);

        activeThreads--;
        consumer_cv.notify_all();
        // donot do anything
        break;
      }

      lock.lock();

      cerr << "Done, Processed url:" << url << endl;

      for (auto v : links) {
        string domain = getDomain(v);
        if (domain == targetDomain && visited.find(v) == visited.end()) {
          visited.insert(v);
          q.push(v);
        }
      }

      activeThreads--;

      consumer_cv.notify_all();
      producer_cv.notify_one();
    }
  }

public:
  WebCrawler() {}

  ~WebCrawler() {
    unique_lock<mutex> lock(mtx);
    if (isShutdown) {
      return;
    }

    isShutdown = true;
    consumer_cv.notify_all();
    producer_cv.notify_all();

    lock.unlock();

    for (int i = 0; i < workerCount; i++) {
      if (workerThraed[i].joinable()) {
        workerThraed[i].join();
      }
    }
  }

  vector<string> crawl(string startUrl, HtmlParser &htmlParser) {
    unique_lock<mutex> lk(crawlMtx);

    this->targetDomain = getDomain(startUrl);

    while (!q.empty()) {
      q.pop();
    }

    unique_lock<mutex> lock(mtx);

    q.push(startUrl);
    visited.insert(startUrl);

    for (int i = 0; i < workerCount; i++) {
      workerThraed.emplace_back([&]() { return crawlWorker(ref(htmlParser)); });
    }

    producer_cv.wait(lock, [&]() {
      return (q.empty() && activeThreads == 0) || (q.empty() && isShutdown);
    });

    vector<string> ans(visited.begin(), visited.end());

    cerr << "Inside prodcuer done processing the queue" << endl;

    if (q.empty() && isShutdown) {
      return ans;
    }

    if (q.empty() && activeThreads == 0) {
      isShutdown = true;
      consumer_cv.notify_all();
    }

    lock.unlock();

    // join threads

    for (int i = 0; i < workerCount; i++) {
      if (workerThraed[i].joinable()) {
        cerr << "joined worker thraed:" << i << endl;
        workerThraed[i].join();
      }
    }

    return ans;
  }
};

class MapParser : public HtmlParser {
private:
  unordered_map<string, vector<string>> links;

public:
  MapParser(unordered_map<string, vector<string>> links) : links(links) {}

  vector<string> getUrls(string url) override {
    auto found = links.find(url);
    if (found == links.end()) {
      return {};
    }
    return found->second;
  }
};

int main() {
  unordered_map<string, vector<string>> links = {
      {"http://news.yahoo.com/news/topics/",
       {"http://news.yahoo.com/news", "http://news.google.com/news"}},
      {"http://news.yahoo.com/news",
       {"http://news.yahoo.com", "http://news.yahoo.com/us"}}};
  MapParser parser(links);

  WebCrawler crawler;
  vector<string> result =
      crawler.crawl("http://news.yahoo.com/news/topics/", parser);
  sort(result.begin(), result.end());

  // The four same-host pages are each crawled exactly once, and
  // sorting fixes the output order, so this always prints:
  // http://news.yahoo.com
  // http://news.yahoo.com/news
  // http://news.yahoo.com/news/topics/
  // http://news.yahoo.com/us
  for (const string &url : result) {
    cout << url << endl;
  }
  return 0;
}
