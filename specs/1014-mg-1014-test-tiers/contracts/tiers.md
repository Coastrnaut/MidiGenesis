# Contract: test tiers (MG-1014)

## tests/tiers.cmake
- `mg_tier_entry(<test> TIER <fast|extended|release> [DISPOSITION <id>] [CONDITIONAL])`
- `mg_tier_unavailable(<name> REASON <text> FOLLOWUP <id>)`
- Deferred pass at the end of the top-level directory: every test gets its labels; configure errors (each prefixed
  `tiers:`) for: missing disposition, unregistered (non-conditional) entry, duplicate entry, test in two primary tiers,
  label `paid`, unavailable declaration without REASON or FOLLOWUP.
- Writes `<build>/tiers/unavailable.txt`.

## cmake/tier_manifest.cmake
`cmake -DBUILD_DIR=<build> [-DCONFIG=Release] -DOUT=<dir> -P cmake/tier_manifest.cmake`
- Lists tests with `ctest -N` in BUILD_DIR (unfiltered and per tier `-L ^tier_<t>$ -FA .*`, research R9) and reads
  `ctest --show-only=json-v1` once for the command check; writes `tier-all.txt` and `tier-<t>.txt` for fast, gate,
  extended, release.
- Fails (exit 1, `tiers: FAIL ...`) when: a test has no primary tier or two; a fast test lacks gate; a test command has
  an argument `real_validation`; while extended and release are empty, gate differs from all.
- Prints `tiers: OK gate=.. fast=.. extended=.. release=.. all=..` on success.

## Presets (CMakePresets.json testPresets)
`agent-ninja-tier-{fast,gate,extended,release}`, `windows-msvc-tier-{...}`, `windows-msvc-ninja-tier-{...}`;
label filter `^tier_<t>$`; extended/release `noTestsAction: ignore`.

## Checks
- `build.tiers` (tests/cmake/tiers_test.cmake): planted refusals T1-T6, a clean planted project labelled as expected,
  and the real-tree reconciliation on the build under test; prints `tiers_test: OK`.
- `build.tier_gate` (tests/cmake/tier_gate_test.cmake): AC05 fast passes, gate fails naming the unrelated test with one
  rerun, rerun-only pass listed by gate.cmake's known-flaky parser; AC06 unavailable check not run with reason and
  follow-up, passed count unchanged; prints `tier_gate: OK`. `SKIPPED:` when no Ninja or compiler (never a pass).
