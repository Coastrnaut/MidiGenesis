# Research: MG-2220

## Decision 1: what the MG-375 evidence supports

- Decision: state that the scripted comparison validated the harness and showed the token cost of one tool turn per
  request, and that the real runs recorded tool calls (Claude Opus at medium effort: 520 calls, all 140 windows merged
  in both variants; local Qwen: 391 calls); no musical quality benefit was measured.
- Rationale: docs/lab/engineering/rounds/round3/performance/measured-results.md ("says nothing about whether tools help
  a real model") and docs/lab/engineering/rounds/round4/handoff.md line 138 (counts and costs only). The corpus was lost
  later (X38), so no new analysis is possible.
- Alternatives: delete the sentence (rejected: the reader loses why the sets exist); keep "motivates" wording (kept only
  in the generated document, which already disclaims benefit).

## Decision 2: check by file reading in a CMake script

- Decision: `tests/governance/claims/no_benefit_claim.cmake` globs `ROOT/src` and `ROOT/include`, lowercases each line
  and fails on "measured a benefit", printing `file:line`.
- Rationale: CMake is the project's tooling language; no build needed; runs on all three platforms.
- Alternatives: a `mg_repo_check` subcommand (rejected: needs a C++ build for one phrase); a Python grep (rejected:
  Python is not allowed for tooling).

## Decision 3: planted fault

- Decision: with `-DPLANT=<dir>` the script writes a copy of the old sentence into `<dir>/src/planted.cpp`, runs the
  scan on `<dir>`, and passes only when the scan rejects it.
- Rationale: proves the check would catch the regression without touching the real tree.

## Decision 4: public documentation sweep

- Decision: a one-time review of docs/ outside docs/lab and README.md for the claim: no hits (the only "benefit" hits
  are in src/ and say "no benefit is claimed").

Sweep result (T005, 2026-12-21): docs/README.md, docs/architecture, docs/cli, docs/guides, docs/mcp, docs/metrics,
docs/mgl and README.md contain no claim that MG-375 measured a benefit (0 hits for "measured a benefit", "tools help",
"tool use improves"). The script read 2211 files under src/ and include/ with 0 hits after the fix, and 1 hit
(src/orchestration/roles/role_tools.cpp:3) before it.
