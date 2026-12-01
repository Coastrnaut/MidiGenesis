# Research: MG-547 Async jobs

- Decision: own fixed-size std::thread pool in mg_core rather than QThreadPool. Rationale: the core must stay Qt-free
  and testable in the core-only build; QThreadPool's queue has no bound or refusal (Qt documentation of
  QThreadPool::start queues without limit; tryStart only refuses when no thread is free). Alternatives: QThreadPool with
  maxThreadCount (no bounded queue, no priority-aware cancellation of queued runnables except tryTake), std::async
  (unbounded threads).
- Decision: strict priority classes with FIFO inside a class. Rationale: simple, testable ordering; background work is
  rare and short. Alternative: aging to avoid starvation (not needed at today's volumes; recorded as a limitation).
- Decision: cooperative cancellation via a shared flag (C++20 std::stop_token semantics, kept as our own token for
  MSVC/older toolset parity). Threads are never killed (TerminateThread is unsafe per Microsoft documentation).
- Decision: guard the single transport by refusal and the generator by recording. Rationale: the transport is the one
  network path (MG-168) so refusing is exact; generation may legitimately run small previews in existing code and a hard
  refusal could break journeys; recording gives evidence.
- Sources recorded as S815..S817 in docs/research/sources.json (Qt QThreadPool, Qt thread-basics for GUI-thread rules,
  cppreference std::stop_token / jthread, Microsoft TerminateThread remarks).
