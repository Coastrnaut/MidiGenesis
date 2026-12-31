# Research: MG-5372

## R1: How the evidence run ends

- **Decision**: the state field for a technical failure, with a `technical_failure` line in `attempts.jsonl` (source `songs_index`). `mg_evidence run` then writes `not_run`, "technical_failure: ..." and exits 5.
- **Rationale**: this way exists for a missing key of a studio answer. The Python side raises an exception that an analysis's `except Exception` doesn't catch, so the run can't go on by accident.
- **Alternatives considered**: an exit code of its own (every reader of results would need it); an ordinary error (an analysis may catch it, and the run would end as finished).

## R2: How the append is checked

- **Decision**: `platform::appendDurable`. It opens, writes and flushes and gives one code for each kind of failure (`io.open`, `io.write`, `io.flush`, `io.disk_full`).
- **Rationale**: a stream tells about a full disk only when it is closed. The bytes written are the same as before.
- **Alternatives considered**: checking the stream after `close()` (no code for the reason, no flush).

## R3: What the message may hold

- **Decision**: the code and the place in the songs folder. The text of the append names the whole path, so it isn't used.
- **Rationale**: the reason goes into the record of the run, and records hold no home path.

## R4: `real_validation` writes the files first

- **Decision**: song files, then all rows of the song in one append. The planted write faults of MG-1134 work on that append without a new switch.
- **Rationale**: today an index that can't be opened costs the song file too.
- **Alternatives considered**: opening the index first and going on after a failure (two ways through the same code).

## R5: The folder in one step

- **Decision**: make the parent folders, then make the run folder itself with the call that fails when it exists. Exists: next number. Any other failure: stop.
- **Rationale**: looking first and making later leaves a gap in which another run can take the name.

## R6: The planted failure in the evidence test

- **Decision**: the planted analysis makes a folder named `index.csv` before the first song. No append can open it, on any system and for any user.
- **Rationale**: a write-protected file doesn't stop an administrator, and a full disk can't be made in a test. What a full disk does to the append itself is tested by MG-1079.
