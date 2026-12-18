# Research: MG-1295

- Decision: a core function rather than extending the Qt interaction_latency_bench. Rationale: the acceptance is about
  store and Undo cost, which are core paths; a Qt-free check runs in every preset including core-only. The MG-545
  bench keeps timing input and paint.
- Decision: note multiset = sorted (track index, start, duration, pitch, velocity) tuples, ids ignored. Rationale: Undo
  appends a version equal in content; ids could legitimately be renumbered by other paths, the musical content could not.
- Decision: budgets 250 ms / 15 s / 15 s. Rationale: MG-545 notes1m commits store a full version "in seconds"; 15 s is
  a smoke bound that catches a gross regression (e.g. a quadratic store) without flaking on a loaded host. The planted
  checks use small budgets on a small song so the verdict logic is tested without waiting.
