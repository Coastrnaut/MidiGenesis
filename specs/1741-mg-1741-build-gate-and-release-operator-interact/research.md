# Research: MG-1741

## R1 Which worker
- Decision: the extension generator worker (MG-120 over the MG-096 worker protocol).
- Rationale: it is the only separate worker process the studio starts for a command; score edits never go through it.
- Alternatives: factory/campaign runs (separate CLI processes with their own records, not a studio worker); AI provider
  calls (network, not a worker process). Both are covered by other ids.

## R2 How a stopped worker is seen
- Decision: `WorkerHost::running()` (the QProcess state) is read when the Tools menu opens, the window refreshes, or the
  command runs. The host keeps the stopped entry instead of forgetting it, so the reason can be named.
- Alternatives: a QProcess finished signal (pushes UI updates while the person works; not needed); a timer (rejected).

## R3 How the test stops the worker
- Decision: a host method `endWorker(id)` ends the real worker process and keeps the extension enabled, which is the state
  after a crash. Killing a process by number would need platform calls in the test.
