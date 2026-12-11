# w3-s14 missing and partly-done ideas

Slice 14 (research-review-audit rev-status, red team, REV-01, REV-02, REV-04, REV-05 files), read at f91f77541.
New ids R-IDEA-11400..11407. Rows with older ids in ideas.tsv are true duplicates; they keep both citations.

## Generating a song from a brief

- **R-IDEA-11400 (missing)**: a blank tempo or metre is sent to the planner as "120 BPM" and "4/4". The planner
  cannot tell a choice from a default, and tempo adherence is scored against a value the musician never gave.
- **R-IDEA-11401 (partly done)**: the bass engine refuses a register under one octave only when it runs. A plan
  can lose its last repair turn on it. A lint check that gives the limit and a suggested fix would catch it first.
- **R-IDEA-11402 (partly done)**: the studio allows one repair turn and the benchmark allows two. Without acceptance
  per turn, benchmark figures can overstate what a musician gets in the app.
- **R-IDEA-11407 (partly done)**: cost is recorded per cell, not per accepted song, and local compute and latency
  spread are not reported. So Claude and a local model cannot be compared on the cost of a usable song.
- Duplicates kept: R-IDEA-7530 (full serving configuration per call, partly done), R-IDEA-0062 (budget figures kept
  apart, partly done).

## Privacy and the offline promise

- **R-IDEA-11405 (partly done)**: the privacy summary is built from the declared policy. No test compares what a
  role's request actually carries with that declaration.
- Duplicate kept: R-IDEA-7340 (real traffic capture of an offline run, partly done; the manuscript now says no
  traffic was captured).

## Export, archives and history

- **R-IDEA-11406 (missing)**: nothing tells a musician what a "self-contained" archive leaves out. MIDI and MusicXML
  carry no edit history, provider replies cannot be re-run, and the software environment is not included.
- Duplicates kept: R-IDEA-4146 (second-machine archive transfer, partly done), R-IDEA-7351 (replay on a second
  machine and an outside build, missing).

## Editing, branches and locks

- Duplicates kept: R-IDEA-7095 (false refusals of protective edits, ledgered as MG-775 E06), R-IDEA-7433 (conflict outcomes when draft branches are promoted, missing), R-IDEA-7844 (locks
  bind roles, not callers, partly done).

## Analysis tooling and provenance

- **R-IDEA-11404 (ledgered, gap)**: paired Newcombe method 10 is MG-1129 (pending). The Wilcoxon-inverted
  Hodges-Lehmann interval and the fallback rule for fewer than 20 differences have no id.
- **R-IDEA-11403 (partly done)**: the manifests record the harness script hash, but cited harness lines are not
  checked against it, so later script edits move them silently.
- Duplicates kept: R-IDEA-8058 (the link counter should enforce review independence, missing), R-IDEA-8056 (MG-doc
  backup and missing link hashes, partly done), R-IDEA-10722 (literature-scope decision at X06, partly done).

## Deferred and completed reads

- rev04-x8-disclosure.md and rev04-manuscript-proposals.md are deferred as outcome-bearing (X8 result values in the
  first 30 lines). The earlier part w3-review-audit already cites them (R-IDEA-8061, R-IDEA-8062).
- rev02-link-verdicts.csv and rev01-link-ledger.csv are now read in full: every row and column, in consecutive
  ranges. The ledger holds no product proposals. Two verdict notes duplicate existing ideas: R-IDEA-7751 (repair
  prompt says "change nothing else", implemented) and R-IDEA-7095 (false refusals of the edit pipeline, ledgered).
