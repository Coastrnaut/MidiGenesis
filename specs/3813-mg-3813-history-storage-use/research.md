# Research: MG-3813

- Decision: rank MG-389's `StorageReport` instead of measuring again. Rationale: one source of figures; the sum is exact
  because every stored item has exactly one kind. Alternative: a separate query (two totals that could differ).
- Decision: the window uses the backup status the studio already keeps (number, size, unreadable copies). Rationale: it
  is refreshed by every backup and by opening the song. Alternative: a second folder walk in the window.
- Decision: size of the song file = database file plus its -wal and -shm files, read from the folder at the time of display.
- Decision: a statement that is always visible, above the candidate list. Rationale: the person reads it before choosing;
  today only the last question says that removal cannot be undone. Alternative: only a longer question (too late).
