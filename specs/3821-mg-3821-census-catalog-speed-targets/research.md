# Research: MG-3821

## R1 Where the time goes

Measured 2026-12-21 on a machine with builds and tests of other agents running (single runs, seconds): an empty command
shell 0.14 to 1.07; the census child without work 0.46 to 0.55; `midigenesis_ws studio --help --json` 0.36 to 0.78;
`midigenesis_studio_core` the same 0.13 to 0.38. A census song starts 18 children, the catalog check about 770. Each start
goes through a shell, so a large share of both tests is starting a program that does nothing for the test.

- **Decision**: start children through `runBounded`, which creates the process directly.
- **Rationale**: it exists, is tested (MG-1027), needs no quoting, gives the exit code of a killed child, and keeps its
  output apart. No product change.
- **Alternatives**: change `runCommand` itself to start without a shell (rejected here: it is the process seam of many
  callers, with its own byte-identity promise).
- **Time limit**: `runBounded` needs one. 600 s per child, the largest limit either test had; a child that reaches it fails its
  case, as a hang failed the test before.

## R2 Side by side

- **Decision**: 3 songs at once in a shard; the catalog stays at 4 workers. CTest is told (`PROCESSORS` 3 and 4).
- **Rationale**: songs share nothing but the report and the counters, which are kept per song and joined in song order.
  The owner's limit is 4 helper programs at once. Six songs fill three workers twice.
- **Alternatives**: more shards (rejected in Clarifications); 4 songs at once (6 songs do not divide, no gain over 3).

## R3 Tally

- **Decision**: a list of (kind, required, run); equal or the test fails. The census requires the numbers of FR-005 per
  song. The catalog check recounts its requirement from the catalog in a loop of its own, apart from the planning loop.
- **Self check**: in every run the finished list is copied, one case is taken away from its first non-empty kind, and the
  rule must report it.

## R4 What is not done

- Reading the workspace before each case could be saved, since every case starts from the same copy. It stays: it is what
  the lost-version check compares with, and dropping it would change what a case proves.
