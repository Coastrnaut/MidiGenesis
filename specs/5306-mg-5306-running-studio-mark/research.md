# Research: MG-5306

## R1: Which thread holds the lock

- Decision: one holding thread per process, started with the first mark and never ended. A send asks it to take the lock of its
  token and waits for the answer; the thread keeps every lock it took until the process ends. Its state is made once and never
  destroyed, so nothing waits on a destroyed object when the program ends.
- Rationale: on Windows a named mutex belongs to the thread that took it; when that thread ends the mutex is abandoned, and the
  next `WaitForSingleObject` returns `WAIT_ABANDONED`, which `NamedProcessLock::acquire` counts as got
  (src/platform/platform_windows.cpp). The send runs through `QtConcurrent::run` (src/gui/ai_verb_panel.cpp:798,
  src/gui/ai_song_flow.cpp:394) on the global pool, whose threads end after 30 s without work (Qt's default expiry). So the
  fault shows only on Windows, where a lock belongs to a thread; on Linux and macOS the lock belongs to the open file, and the
  tests pass there before and after (moved here from the spec's Assumptions, outside reading converge-5306-g15.md).
- F1 (outside reading): only a holding thread that started is kept; one that couldn't start is tried again at the next mark.
- Alternatives considered: change `NamedProcessLock` on Windows to a primitive that no thread owns (a file opened without
  sharing): wider, touches every user of the lock; rejected for this feature. Hold the lock on the GUI thread: the route is in
  the Qt-free core and doesn't know a GUI thread; rejected. Keep the lock object alive only: not enough, the owner is the thread.

## R2: Stray names in running/

- Decision: pass over every name that isn't `<1-18 digits>-<non-empty token>.run`; never remove it.
- Rationale: a studio only writes run files there (through `platform::saveAtomic`, whose temporary name is passed over too), and
  a studio that is writing its own file started after every reservation that can be given back at that moment, so passing over
  can't give back too much. Removing a file nobody can place would be a loss without need.
- Alternatives: name the stray file to the person: nothing they can do; rejected (spec Clarifications).

## R3: Read the folder only when needed

- Decision: `giveBackNeverSent` first collects the reservations that pass every rule but the start-time rule; with none it
  returns before `running/` is read. Then it reads the earliest running start and keeps those older than it.
- Rationale: the start-time rule is the only one that needs the folder; the order changes no result.

## R4: Tidy when a studio marks itself

- Decision: after its own run file is written, `markStudioRunning` lists `running/`, tries the lock of every other run file and
  removes the file when the lock is free; a stray name and a run file whose lock is held stay. A removal that fails is left.
- Rationale: a send writes anyway, so MG-4716 SC-001 (an opening writes nothing) holds. The probe holds a found lock only for a
  moment; another studio reading at that moment counts that studio as running, which keeps more booked, never less.

## R5: Tests

- Fault 1: a child studio `studio_marked_on_thread` marks itself on a `std::thread` that ends at once, then waits to be told to
  stop. Red on the code before the fix on Windows only (the lock is abandoned); on Linux and macOS it passes before and after.
- Fault 2: `notes.txt` and `x.run` in `running/` beside an ended studio's run file: red before (nothing given back).
- Fault 4: an ended studio's run file and one whose lock another thread holds, then `markStudioRunning` in the check's own
  process: red before (the ended file stays).
- Fault 3: no test can see it; checked by reading.
