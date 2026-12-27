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

## R5. Schema and file name

- Decision: `mg.cli_usage_shared/3` in `midigenesis-claude-usage-shared-v3.json`; the /2 drop's file is never read or
  written; /1 stays ignored.
- Rationale (lead review): tonight's /2 drop parses only /2 under the old name, takes anything else for none, reads and
  overwrites the file; sharing the name would let it erase the folder stop and the count. A name of its own is the
  simplest safe way; a /2 file that makes the older program pause would need a field of the old schema with a wrong
  reason (extra usage) or a hold refreshed every minute.
- Alternatives: keep the name and rely on a README rule alone (unsafe if the rule is missed).

## R6. The untrusted marker

- Decision: the marker beside the shared file stays only for a lost write of a reading (a reply's, or a read's end):
  while it exists the file's reading is set aside, its counters, start record and stop still count; it has no age
  limit, and the next write that replaces the file (every read's start record) removes it. The file itself is never
  removed on a failed write any more.
- Rationale: removing the file would lose the failure count and the folder stop; a lane that cannot write its start
  record starts nothing, so the marker can never let a read start without a record (it replaces MG-3929's 300 s rule).
