class HtmlParser {
public:
  virtual vector<string> getUrls(string url) = 0;
  virtual ~HtmlParser() = default;
};

class WebCrawler {
public:
  vector<string> crawl(string startUrl, HtmlParser &htmlParser) {
    const int workerCount = 4;
    const string startHostname = hostname(startUrl);
    queue<string> work;
    unordered_set<string> visited;
    mutex stateMutex;
    condition_variable workReady;
    int pending = 1;
    bool finished = false;

    work.push(startUrl);
    visited.insert(startUrl);

    auto worker = [&]() {
      while (true) {
        string url;
        {
          unique_lock<mutex> lock(stateMutex);
          workReady.wait(lock, [&] { return finished || !work.empty(); });
          if (finished)
            return;
          url = work.front();
          work.pop();
        }

        vector<string> links = htmlParser.getUrls(url);

        {
          lock_guard<mutex> lock(stateMutex);
          for (const string &next : links) {
            if (hostname(next) == startHostname &&
                visited.insert(next).second) {
              ++pending;
              work.push(next);
            }
          }
          --pending;
          if (pending == 0)
            finished = true;
        }
        workReady.notify_all();
      }
    };

    vector<thread> workers;
    for (int index = 0; index < workerCount; ++index)
      workers.emplace_back(worker);
    for (thread &thread : workers)
      thread.join();
    return vector<string>(visited.begin(), visited.end());
  }

private:
  string hostname(const string &url) {
    size_t scheme = url.find("://");
    size_t start = scheme == string::npos ? 0 : scheme + 3;
    size_t slash = url.find('/', start);
    return url.substr(start, slash - start);
  }
};