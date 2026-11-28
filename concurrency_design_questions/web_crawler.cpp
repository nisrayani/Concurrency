#include <bits/stdc++.h>
using namespace std;

class HtmlParser {
public:
  virtual vector<string> getUrls(string url) = 0;
  virtual ~HtmlParser() = default;
};

class WebCrawler {

private:
  string extractDomain(string &startUrl) {
    int slashCount = 0;
    int colonCOunt = 0;
    int start = 0;

    for (int i = 0; i < startUrl.size(); i++) {
      if (startUrl[i] == '/' && slashCount == 2 && colonCOunt == 1) {
        return startUrl.substr(start + 1, i - start - 1);
      }
      if (startUrl[i] == '/') {
        slashCount++;

        if (slashCount == 2) {
          start = i;
        }
      }
      if (startUrl[i] == ':') {
        colonCOunt++;
      }
    }
    return "";
  }

  void crawlUrlWorker(HtmlParser &htmlParser, string &targetDomain,
                      unordered_set<string> &visited, queue<string> &q,
                      mutex &mtx, condition_variable &cv, int &activeThreads) {
    // keep on crawling

    while (1) {
      unique_lock<mutex> lock(mtx);

      // thread should only exit of all of the active threads are done working
      // and q is empty
      cv.wait(lock, [&]() {
        return (q.size() > 0 || activeThreads == 0 && q.size() == 0);
      });

      if (q.size() == 0 && activeThreads == 0) {
        // i.e no thread can push any new data to queue
        return;
      }

      activeThreads++;
      cv.notify_all();

      // lock the queue to get the startUrlof the page
      string currpageUrl = q.front();
      q.pop();

      // you can unlock the qlock on queue untilwe get the urls int this page
      lock.unlock();

      vector<string> dependentLinks = htmlParser.getUrls(currpageUrl);

      // lock the queue as we need to modify/ add the links to queue
      lock.lock();
      for (auto v : dependentLinks) {
        string currPageDomain = extractDomain(ref(v));
        bool isDependentLinkHasTargetDomain = (currPageDomain == targetDomain);

        // by this requiremnet Follow only URLs with the same hostname as
        // startUrl. we are not crawling v
        if (!isDependentLinkHasTargetDomain) {
          continue;
        }

        // if this link has already been visited (i.e either alreday got
        // ptocessed or in teh queue)
        if (visited.find(v) != visited.end()) {
          // donot push that queue again
          continue;
        }

        visited.insert(v);
        q.push(v);
      }

      activeThreads--;
      cv.notify_all();
    }
  }

public:
  vector<string> crawl(string startUrl, HtmlParser &htmlParser) {

    unordered_set<string> visited;
    queue<string> q;

    string targetDomain = extractDomain(startUrl);
    q.push(startUrl);
    visited.insert(startUrl);

    mutex mtx;
    condition_variable cv;

    int activeThreads = 0;

    cerr << "startUrl:" << startUrl << " targetDomain:" << targetDomain << endl;

    // we have to create few thraeds which can crwal through the url
    vector<thread> threads;
    for (int i = 0; i < 4; i++) {
      threads.emplace_back([&]() {
        // crawlUrlWorker, ref(htmlParser), ref(targetDomain), ref(visited),
        //     ref(q), ref(mtx),
        //     ref(cv)
        crawlUrlWorker(htmlParser, targetDomain, visited, q, mtx, cv,
                       activeThreads);
      });
    }

    for (int i = 0; i < 4; i++) {
      if (threads[i].joinable()) {
        threads[i].join();
      }
    }

    vector<string> ans(visited.begin(), visited.end());

    return ans;
  }
};

// For reference, the judge calls your class along these lines. In an
// interview, you can write a driver like this yourself to demonstrate the
// full picture:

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
