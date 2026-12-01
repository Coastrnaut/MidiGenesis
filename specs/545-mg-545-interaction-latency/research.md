# Research: MG-545 Interaction latency

Sources S756 (Nielsen, response time limits), S757 (Qt QCoreApplication::sendEvent); S754/S755 reused.

- Decision: 100 ms target interpreted as "feels instantaneous". Rationale: S756: 0.1 s is the limit for feeling of
  direct manipulation; S754 asks for input-driven transitions within 100 ms (input handled within 50 ms).
  Alternative: 50 ms (stricter; not the owner's target) - reported values allow either reading.
- Decision: deliver input with `QCoreApplication::sendEvent` and end with `repaint()`. Rationale: S757: sendEvent
  dispatches synchronously through notify() (the same handler path as queued input) and returns when the handler has
  run, so the interval is the application's own work. Alternatives: OS-level input injection (SendInput) - adds OS
  queueing we cannot attribute, needs foreground focus, not possible reliably in a remote session; postEvent + event
  loop - adds unrelated queued work.
- Decision: measure the durable flush separately from visible commit (MG-342 debounced durability).
- Limit: excludes OS input latency and display presentation; a real user's end-to-end latency is larger.
