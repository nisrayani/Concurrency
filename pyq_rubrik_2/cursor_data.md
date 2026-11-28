# System Coding & Concurrency Interview Guide

> **Disclaimer:** These questions and patterns are collected from candidate reports across LeetCode Discuss, Glassdoor, GeeksforGeeks, Medium, 1point3acres, and other platforms. While individual reports cannot be independently verified, the recurrence of these topics across multiple posts highlights a clear focus on **code quality, low-level design (LLD), and concurrency** rather than pure Data Structures & Algorithms (DSA).

---

## A. DSA / LLD First, Then "Make It Thread-Safe"

A common interview pattern starts with a standard DSA or LLD problem and escalates into multithreading follow-ups.

| Base Question                                                                                                          | Reported Follow-Ups                                                                  |
| :--------------------------------------------------------------------------------------------------------------------- | :----------------------------------------------------------------------------------- |
| **Graph problem (Topological Sort):** Interviewer focuses heavily on initial code quality, then pivots to concurrency. | Run ready tasks concurrently on worker threads.                                      |
| **Tasks with dependencies:** A task unlocks only after its prerequisites complete, executed with multithreading.       | Same escalation ladder as above.                                                     |
| **Job scheduler:** Runs available jobs in an optimized way; a job runs only after all its parent jobs complete.        | Same escalation ladder as above.                                                     |
| **Logical memory unit:** A CPU requests a page by ID; return it if present, otherwise fetch from physical memory.      | Make it thread-safe; handle page-table consistency and eviction races.               |
| **LRU Cache:** Standard implementation, followed by introducing multiple threads.                                      | Protect both `get` and `put` without relying on a single coarse-grained global lock. |
| **Web Crawler:** Standard DSA crawl problem followed by a multithreading scenario.                                     | Concurrent fetching and thread-safe visited-set management.                          |
| **Snapshot Array & Worker-Node System:** Implement `runTask`, `addTask`, and `rebalanceTask` APIs.                     | Concurrent task assignment and load rebalancing.                                     |

### The Dependency-Scheduler Follow-Up Ladder

For topological sort and task-dependency problems, expect this progression:

1. Maintain an **indegree map** protected under a lock.
2. Introduce a **ready queue** consumed by **worker threads**.
3. Use a **condition variable** to handle the _"no ready task right now, but work remains"_ state (preventing premature exit or busy-waiting).
4. Handle **cycle detection**.
5. Handle **crashed workers** (fault tolerance) and ensure workers fetch new execution nodes without **starvation**.

---

## B. Concurrency Primitives & Data Structures

- **Bounded Thread-Safe Queue $\rightarrow$ Thread Pool Executor:** Often asked as a pair. Follow-ups include handling task exceptions, timeouts, and cleanly reclaiming/shutting down worker threads.
- **Reader-Writer Lock:** Implementation and trade-off discussions across different priority variants.
- **Thread-Safe 1-D Parking Lot:** Cars take $1$ unit of space and trucks take $2$ units in a 1-D array.
- **Thread-Safe Linked-List Stack:** Must support $O(1)$ `push` and `pop` operations (similar to _Design Bounded Blocking Queue_).
- **Search-Insert-Delete Problem:** Concurrent searchers, inserters, and deleters operating on a singly linked list (classic _Little Book of Semaphores_ problem).
- **Fixed-Size FIFO Queue:** Implemented under strict memory constraints.

---

## C. Starvation and Fairness

- **Playground Access Problem:** Only one team can use the playground at a time, with at most $10$ players concurrently (combines **categorical exclusion** with a **multiplex**).
- **Single-Reader, Multiple-Writers Data Transfer:** Implementing safe transfer and subsequently resolving writer/reader starvation.
- **OS Resource-Allocation Round:** Discussing various OS allocation policies (pros and cons) and implementing a **FIFO** allocation policy.

---

## D. Debugging Round

Candidates may be given broken multithreaded code (e.g., a 50-minute session) to identify and fix concurrency bugs, alongside concurrency MCQs in online assessments. Practice spotting these common anti-patterns:

- **Lock-order inversions** (causing deadlocks)
- **`wait()` without a `while` loop** (vulnerable to spurious wakeups and stolen wakeups)
- **Signals sent before a waiter exists** (lost wakeups)
- **Blocking / I/O operations while holding a mutex**
- **Unlocking on only some execution paths** (forgetting RAII / `unique_lock` or missing early-return unlocks)

---

## E. Other System & LLD Topics

- **Linux-Style File System:** Open-ended low-level design and implementation.
- **Rate Limiter:** Token bucket and sliding window algorithms, with a follow-up for **per-key** rate limiting.
- **Backup Lifecycle Manager:** Tracking execution dependencies under concurrent access.

---

## Prioritized Preparation Roadmap

1. **Bounded Blocking Queue $\rightarrow$ Thread Pool:** The most frequently paired problems; the thread pool builds directly on top of the blocking queue.
2. **Dependency Scheduler:** Master the progression from topological sort $\rightarrow$ thread pool $\rightarrow$ handling worker crashes.
3. **Thread-Safe LRU Cache with Striped Locks:** Be prepared to clearly define correctness and **linearization points**.
4. **Reader-Writer Lock (3 Variants):** Implement _reader-priority_, _writer-priority_, and _fair_ (using a ticket/queue mechanism).
5. **Fairness & Exclusion Problems:** Practice the Playground, 1-D Parking Lot, and Single-Reader/Multi-Writer transfer problems.
6. **Debugging Drills:** Practice fixing intentionally broken Producer-Consumer and Dining Philosophers implementations.

---

## Key Takeaways for Entry-Level & System Rounds

- **Fundamentals Over Pure DSA:** Treating the system coding round like a standard LeetCode DSA round is a common pitfall. Clean abstractions, proper locking granularity, and edge-case handling are heavily weighted.
- **Clarify Before Coding:** Problem statements can be dense or ambiguous at first glance. Asking targeted clarifying questions about constraints, failure modes, and fairness requirements before writing code makes a significant positive impact.

---

## Referenced Sources

- Rubrik G5 | Interview Experience : https://leetcode.com/discuss/interview-experience/6794886
- SWE (L4) Interview Experience at Rubrik (2025) : https://leetcode.com/discuss/interview-experience/6730864/
- Rubrik | G5 | Selected : https://leetcode.com/discuss/interview-experience/5110856/Rubrik-or-G5-or-Selected/
- Rubrik Interview Experience For SWE (GeeksforGeeks): https://www.geeksforgeeks.org/interview-experiences/rubrik-interview-experience-for-swe/
- Rubrik Interview Experience G5, DS + Multithreading: https://medium.com/@kashishbabbar2/rubrik-interview-experience-g5-b22a9d124854
- Rubrik interview experience (bounded queue, thread pool, RW lock): https://leetcode.com/discuss/post/7947916/
- Rubrik | third round | SSE: https://leetcode.com/discuss/interview-question/1793756/rubrik-third-round-sse
- Rubrik Software Engineer (Entry Level) | Palo Alto | 2021: https://leetcode.com/discuss/interview-question/1457983/rubrik-software-engineer-entry-level-palo-alto-september-2021-reject
- Rubrik New Grad 2025: https://leetcode.com/discuss/post/7228330/
- Rubrik Software Developer Interview Questions (Glassdoor): https://www.glassdoor.com/Interview/Rubrik-Software-Developer-Interview-Questions-EI_IE955861.0,6_KO7,25.htm
- Rubrik Interview Questions & Experiences 2026 (CodingKaro): https://www.codingkaro.in/jobs-internships/leetcode-interview-experience/Rubrik
- Rubrik Software Engineer Interview Guide (Dataford): https://dataford.io/interview-guides/rubrik/software-engineer
- Rubrik Coding Interview Questions 2026: https://www.lets-code.co.in/previousyearcodingquestion/rubrik-previous-year-coding-questions/
- Rubrik SDE-2 System Coding (1point3acres): https://www.1point3acres.com/interview/post/7596886
- Rubrik Senior SDE Onsite (1point3acres): https://www.1point3acres.com/interview/thread/1097042
- My Rubrik Interview Experience (CPD): https://medium.com/@diyafursule/my-rubrik-interview-experience-software-engineer-cpd-role-252ba354f5f9
- Rubrik | System Coding round | Rejected: https://leetcode.com/discuss/interview-question/1584885/rubrik-system-coding-round-rejected
