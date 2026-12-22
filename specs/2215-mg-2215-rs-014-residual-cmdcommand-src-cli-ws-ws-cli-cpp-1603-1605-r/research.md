# Research: MG-2215

## R1 How to bound a blocking read in time

- Decision: read on a worker thread into shared state (mutex + condition variable); the caller waits up to the limit.
  On timeout the worker is detached; it owns a shared pointer to the state, so it never writes freed memory.
- Rationale: standard C++ only; works for pipes, consoles and files on all three platforms.
- Alternatives considered: polling between chunks (cannot stop a read blocked with no data); `PeekNamedPipe`/`poll`
  (platform-specific, not for consoles; would need seams on each platform).

## R2 Ending the process after an abandoned read

- Decision: the helper sets a process-wide flag; both mains check it after `run` returns, flush standard output and
  error, and end with `std::_Exit(code)`.
- Rationale: a worker blocked inside the C runtime's standard-input read may hold the stream lock that normal exit
  takes when it flushes all streams, so a normal return could hang (FR-007).
- Alternatives considered: closing standard input from the main thread (platform-specific, racy).

## R3 The time limit and the exit code

- Decision: fixed 30 seconds from the start of the read; code `ws.command.timeout`, exit 4 (the existing `ws.command.*`
  family already maps to 4 in studio::exitCodeFor, used by both programs).
- Rationale: a request of at most 1 MiB is written in well under a second by any script; reuse keeps the exit table
  unchanged.
- Alternatives considered: an option to change the limit (rejected in clarification, no need shown).

## R4 Size limit

- Decision: read chunks of at most 64 KiB, never more than 1 MiB + 1 byte in total; reaching 1 MiB + 1 byte ends the
  read at once with `ws.command.size`.
- Rationale: identical code and message as today; stops without end of input.
