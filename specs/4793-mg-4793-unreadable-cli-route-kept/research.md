# Research: Claude Code stays off while its settings file cannot be read

## R1. Who reads and writes the file

- Decision: the rules go into `CliStudioRoute`.
- Rationale: it is the only class that writes `cli-route.json`: `choose`, `setSettings`, `setProgram`, `recordConsent`,
  `withdrawAllConsent` and the counter before a start all end in `save()` (searched: src, include). The studio makes one route for a
  window (`src/gui/ai_connection_wiring.cpp`). The batch commands make routes with an empty settings path and do not write one
  (`src/cli_ws/factory_host.cpp:95,129,207`).
- Alternatives: a check in every caller. Rejected: a new caller would forget it.

## R2. Refuse, or set aside and start new

- Decision: refuse until the person repairs or renames the file.
- Rationale: a new file means no cap and a count of 0. That is a money decision, so the person makes it.
- Alternatives: rename by the program, as MG-4790 does for recovery files. Rejected: it would remove the cap without a decision.

## R3. When the file is read again

- Decision: before each action of the person, and for a send once more right before the start; the writing itself looks
  a last time (no test can hit that gap of milliseconds alone).
- Rationale: a repaired file must count without a restart; and a second, newer program can write the file at any time.
- Limit: between the last look and the write there is a gap of a few milliseconds. MG-4321 brings a lock for two programs.

## R4. Single damaged values

- Decision: a present value of a wrong kind makes the whole file unreadable; so does a missing cap, count, proof run, pause
  limit or on/off value (ruling 294).
- Rationale: SWEEP-S, finding S-3: each of these values removes a limit or brings back a consent.
- Alternatives: take the strict value for each field. Rejected: the next write would still replace what the person had stored.
- A missing "withdrawn" counts as withdrawn; the next send asks again. Every version so far writes the value.

## R5. No other AI in its place

- Decision: the question "is Claude Code chosen?" for the AI panel also says yes while the file is unreadable, unless a version 1 file
  says `"chosen": false`. A newer version may mean something else by the word. The offer of a local model asks the person then.
- Rationale: CLAUDE.md, offline default: no silent switch from one remote provider to another.
