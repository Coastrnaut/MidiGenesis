# R8F06 planning note: engineering and musical baseline (G1, slot-2)

Static planning only. No MG ids, no bind, no Spec Kit, no builds, no timing runs (quiet windows E46/E41/E49 and the
paid window have priority). Branch `round8/plan-g1-census`, input revision `e2e2415c6`.

## 1. Scope

Plan handle R8F06 (§6), measurement rules §4.2, creative metrics §4.2 second paragraph, OD-R8-11 (pop first),
RC1 closeout X01-X06 (§2.1). Phase 1. Entry: F05. Exit: raw comparable timing samples, actual MIDI/hash and negative
cases, real host/owner evidence or "not evaluated", cost distribution with uncertain charges; never tune on holdout.

Acceptance references:
- **R8F06-AC01** Repeatable baseline: same build/brief/seed twice, bytes and canonical events compared, independent parser.
- **R8F06-AC02** Timing hygiene: fixed preset/jobs/cache, clean and warm samples apart, medians + range, raw samples.
  Shared execution with R8F28-AC01 (comparable raw samples; other host/load excluded).
- **R8F06-AC03** Coverage denominator: critical paths and mutation groups, unexecuted/skipped counted.
- **R8F06-AC04** Musical baseline: requested tempo/harmony vs actual notes, independent of plan metadata; no score.
- **R8F06-AC05** DAW baseline: actual host version, method, note/timing differences; unavailable host = unverified.
- **R8F06-AC06** Cost baseline: authorized RC1 spend/attempt summaries after closeout; missing charge = uncertain.

## 2. Current facts

- **Timing tool exists.** `cmake/build_timing.cmake:1-15` (MG-639/MG-864) times configure, clean, no-op and
  incremental builds and one preset's ctest in a fresh binary folder; `PRESET` accepts only `windows-msvc` or
  `windows-msvc-core`; it no longer records CPU load or concurrent compilers. F27 owns its code (F27 note on
  `round8/plan-f27-f06` §4 P9, §7); F06 runs it.
- **Existing gate step times (gate logs in `.claude/worktrees/`, all -j 24, incremental gate trees, contended):**

  | Gate log | Revision | configure | build-release | test-release | core configure | core build | core test |
  |---|---|---|---|---|---|---|---|
  | gate-candidate.log | d477a5040 | 39.2 | 56.9 | 2256.6 | 6.6 | 30.1 | 379.3 |
  | gate-candidate2.log | 3190b5597 | 30.2 | 62.9 | 2788.2 | 3.7 | 14.4 | 423.6 |
  | gate-cand-b24c1713e.log | b24c1713e | 15.4 | 39.2 | 3335.2 | 4.2 | 18.9 | 542.5 |
  | gate-big-7f7f389af.log | 7f7f389af | 16.7 | 51.8 | 1766.4 | 4.0 | 48.0 | 611.8 |

  The same suite size swings 1766-3335 s across revisions and load. These are not baseline samples (other work ran;
  test sets differ). The master plan's 2257 s (§4.3) is the d477a5040 run; the exact candidate `3190b5597` took 2788 s.
- Per-test times: see the F05 census (`census/test-census.csv`): exact single-run core times at `3190b5597`, Release
  only as CTest running averages. The exact candidate Release log is in `.autonomy/evidence/MG-963/20261209T200610Z/`.
- **Coverage:** no coverage or sanitizer option in `cmake/` or the root CMakeLists. **Mutation:** `tests/harness/
  mutation_driver.cmake` (MG-966) runs baseline/mutation case files for converted tests.
- **Determinism inputs:** `examples/` holds `acoustic_sketches.json`, `electronic_set.json`, `seed_sweep.json`;
  `tests/fixtures/` holds campaign/catalog fixtures. The MIDI-for-Ableton plan
  (`docs/lab/engineering/rounds/round6/midi-for-ableton-plan.md`) defines five original briefs (lo-fi F 74, pop C 112,
  R&B Eb 80, rock E 120, trap C# minor 140, all 4/4); its outputs are unverified.
- **DAW:** `docs/lab/reference/guides/daw-compatibility.md:13,16`: REAPER 7.86/x64 portable import passed twice
  (2026-12-01) on SMF export version 2; Ableton Live 12.4.16 automated attempt not completed. Version 3 export
  (RP-178) is current and not REAPER-qualified. Launchers: `cmake/owner/reaper_import.cmake`,
  `cmake/owner/ableton_import.cmake`; comparer: `tools/repo_check/checks/daw_reports.cpp` with the independent SMF
  reader `tests/oracles/fileformat/smf.cpp`.
- **Independent MIDI reader** already exists (`tests/oracles/fileformat/smf.cpp`, used by daw_reports, never mg_core's
  reader). AC01/AC04 should reuse it.
- **Cost:** live limits in `tests/tools/real_validation.h` (research 500, engineering 400, reserve 100 in the RC1
  $1000 ring); `--cap` is cumulative (master plan §1.3). AC06 reads closeout summaries only after X06.

## 3. Proposed design

Four small parts, each its own spec if the lead splits them:

1. **Engineering timing baseline (AC02).** A sample manifest (JSON per sample: revision, host, CPU, RAM, toolchain,
   preset, jobs, cache state (sccache on/off, cold/warm), token wait, step, wall seconds, log sha256). Uses
   build_timing.cmake as-is first (VS `windows-msvc` and `windows-msvc-core` are the only supported presets today);
   Ninja/Linux/macOS wait on F27 P9. Samples: clean >= 3 and warm >= 5 per preset; steps configure, clean build,
   no-op, leaf .cpp, high-fan-in header, test-only file, link, and the ctest step. Only in a window the PM/operator
   releases as quiet; a sample taken while a gate or paid run holds the machine is marked `contended` and excluded.
   A tiny `mg_repo_check timing-summary` computes median and range from the manifests (no p95 under 20 samples).
2. **Repeatability and musical baseline (AC01, AC04).** Offline, permitted development inputs only: the five
   MIDI-for-Ableton brief texts as dev inputs (not their paid outputs), pop first (OD-R8-11). For each: generate twice
   with the same build/seed, compare file sha256 and canonical events from the independent SMF reader; record requested
   tempo/key/meter/sections against measured notes (tempo map, pitch-class profile against the key, bar count, track
   roles, overlaps, note-range). Output a per-song diagnostic row, never a single score. Listening: owner only, blind,
   when available; otherwise "not evaluated".
3. **Coverage and mutation denominator (AC03).** Opt-in Windows coverage is the open choice (see Q2). Until then, the
   denominator comes from the mutation driver: list critical paths (export SMF, scoped regeneration in
   `src/generators/edit.cpp`, workspace commit, consent/no-send) and the planted mutation groups that cover them;
   anything not covered is counted as "unexecuted", never dropped.
4. **DAW and cost baselines (AC05, AC06).** AC05: rerun the existing REAPER automation on the current SMF export
   version 3 sample set when the owner approves the session (owner tool, not CI); Ableton stays "unverified" until a
   completed run. AC06: after X06, read the authorized RC1 summaries and compute per-attempt and per-success cost
   distributions with retries; missing charges stay "uncertain". No new transport, no holdout.

## 4. File ownership

F06 touches: a new `tools/repo_check/checks/timing_summary.cpp`, `tests/governance/r8/baseline_*` (fixtures and
registration), baseline data under the census folder or `.autonomy/evidence/round8/baseline/` (see Q1), and its specs/
folder. It runs but does not edit `cmake/build_timing.cmake` (F27) or the DAW launchers (F22 owns DAW qualification).
It never reads `out/r6-holdout`, the backup, `out/r6-evidence` or live RC1 outputs.

## 5. Predecessors

F05 (census, row keys and test timings). F27 P9 for Ninja/Linux/macOS timing presets. A PM/operator quiet window
for any timing sample. X06 for AC06. Owner session for AC05 and listening.

## 6. Independent oracle and tests

- AC01/AC04: independent SMF reader (`tests/oracles/fileformat/smf.cpp`), expected tempo/key/meter typed from the brief
  text by a reviewer, not from the plan metadata the generator writes.
- AC02: planted manifests (mixed hosts, contended sample, cold mixed with warm) refused by timing-summary; expected
  medians hand-computed.
- AC03: a planted uncovered branch shows up as unexecuted; a planted mutant must be caught.
- AC05/AC06: "not evaluated" / "uncertain" are valid outcomes; fixtures check that the report never prints a pass for
  them.

## 7. Risks

- No quiet window before Dec 12 23:59 EST: timing samples slip; the rest (repeatability, musical diagnostics, mutation
  denominator) needs only small targeted runs through the token and can go first.
- Gate logs look like a baseline but are contended: never cite them as samples.
- SMF export version 3 is not DAW-qualified: the DAW baseline must state the version.

## 8. Open questions (recommended default)

1. Where do baseline samples live? Default: raw manifests in `.autonomy/evidence/round8/baseline/` (gitignored,
   per §12.1(5) style) plus a committed summary TSV with sha256 of each raw file.
2. Coverage tool on Windows: default an opt-in `MIDIGENESIS_COVERAGE` option with clang-cl `--coverage` on the Ninja
   preset, Linux gcov in CI as the second source; never in the default gate. Needs owner OK for any new tool install
   (none is downloaded by the build).
3. Which briefs are the dev panel? Default: the five MIDI-for-Ableton brief texts, pop first; the nine-brief panel of
   §7.0 replaces them once allocated.
4. Split F06 into timing (with F27) and musical/DAW baseline? Default: yes, two features in G1 (see the G1 grouping).
