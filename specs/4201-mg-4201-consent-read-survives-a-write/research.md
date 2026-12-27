# Research: MG-4201

## R1: Why a read fails during a write
- **Decision**: the cause is a read that falls into the moment, on Windows, when another program's rename replaces the
  store.
- **Rationale**: the many-writers run on 2026-12-22 at 22:45 EST (96 runs, C:/GIT/MidiGenesis-tmp/mg4201-proof/) had 3
  failures. All 3 were "song 2 call 1: ws.consent.store_io the consent store cannot be opened", which is the open in
  load(). No other store_io text appeared (cannot be read, created, written or replaced).
- **Alternatives considered**: a writer's own replace failing. That case has its own text and already retries (the
  rename loop in update()).

## R2: Retry the read, or move the early read under the lock?
- **Decision**: retry in load(). That covers every reader: the early check, the read inside update(), findProvider and
  providerGrants.
- **Rationale**: the early read stays outside the lock so that a damaged store is refused before a song is touched.
  Taking the lock for that read would queue every check behind the writers.
- **Alternatives considered**: lock every read. Rejected: it is slower, and it changes the path of the busy refusal.

## R3: How long a read waits
- **Decision**: the store's lockWait (5000 ms by default), trying again every lockStep (25 ms).
- **Rationale**: a writer already waits that long for its own replace. A replace that took longer would fail the writer
  first.

## R4: How a test holds the file unopenable
- **Decision**: on Windows, a thread opens the store with CreateFileW and share mode 0, and closes it after a set time.
  On other platforms the timed cases are skipped with a printed line.
- **Rationale**: this gives the same refusal that a rename in progress gives (a sharing violation), and the test
  controls how long it lasts.
- **Planted fault**: the test cannot switch load() back to a single attempt. The fault is planted instead by building
  load() with one attempt (quickstart step 4); the test that holds the file briefly must then fail.
