# Research: MG-4108

## R1. Where the rules live

- Decision: one pure function `decideUsageStep` in `mg::ai` (Qt-free), called by the route's look.
- Rationale: every rule (eight in a row, 30 minutes, one read, start record open or dead, folder stop) is then a row of
  the core check's decision table, with no files, threads or real time.
- Alternatives: rules inside the Qt route's look lambda (MG-3929's place): harder to test without threads and clocks.

## R2. Failures in a row

- Decision: failures in a row = `failed_reads - failed_reads_at_success` (MG-3929's running number and its value at the
  last good read). The 30-minute due time is written with the failure that makes the row eight or more.
- Rationale: reuses the counter that already charges lanes; only a good usage read moves `failed_reads_at_success`, and
  a reply's reading never does (FR-002).
- Alternatives: a separate streak field: two counters that can disagree.

## R3. The start record and a dead lane

- Decision: before a read the turn holder writes `open_start {n, at, lane, pid}` under the write lock (re-reading the
  file first). The lane's result clears it. A record older than the read limit plus 30 s is counted as one failure by
  the next lane that looks (it holds the write lock, adds one to `failed_reads`, sets `failed_at` to the record's time
  plus the read limit and clears the record), so it is counted once.
- Rationale: the record replaces MG-3929's untrusted marker: if the end write is lost, the open record still stops
  other reads and later counts as a failure; a reading older than an open or counted record is never used.
- Alternatives: the marker file (MG-3929): two files to keep in step, and a crash left the marker behind.

## R4. The folder stop

- Decision: `model_reply_stop {at, lane}` in the file, set with the failure of a suspected model reply; no expiry;
  removed only by `midigenesis_ws factory usage --clear-suspected` (host-side, with the route's locks).
- Rationale: rule 4 of the research ruling; the host owns the route, the share folder and the login key, so the
  command uses the same file, lock and key as the runs.
- Alternatives: telling the person to delete the file: it would also clear the failure count and the due time.

## R5. Schema

- Decision: `mg.cli_usage_shared/3`; a /2 file is read for its reading and counters (it has no start record, due time
  or stop) and is rewritten as /3 at the next write; /1 stays ignored.
- Rationale: no lane needs a fresh read only because of a schema step; the /2 file of this drop has no field that could
  end a run wrongly.
