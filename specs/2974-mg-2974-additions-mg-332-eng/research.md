# Research: MG-2974

## Decision 1: script test, not a C++ test
- Decision: a `cmake -P` script calling the real executable.
- Rationale: the acceptance is about the program's verbs, exit codes and printed JSON; CMake 3.25 parses JSON, so no new
  dependency is needed and the script runs on all three platforms.
- Alternatives: a QtTest calling the CLI in-process (rejected: it would not cover the real executable's output).

## Decision 2: finding the candidate for promote
- Decision: compose's JSON `proposal.branch` and `proposal.hash`; the candidate revision is that branch's head from
  `history --branch <proposal branch> --json`.
- Rationale: these are the documented answers; no extra verb is needed.

## Decision 3: main-head check
- Decision: `info --json` before and after each step; `branches[]` entry named main gives the head.
