# Implementation Plan: MG-1199 temp_leak first-run per-test check

**Branch**: `round8/gate-time-specs` (specs); implementation on a slot branch after MG-1197 lands | **Date**: 2026-12-10 |
**Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1199-mg-1199-temp-leak-first-run-per-test-check/spec.md`

## Summary

Give each temp_leak subject its own temporary root under `<build>/test-temp/lNN` (`e01` for research.r6_e51; MG-1034's convention and its reset
fixture `mg_test_temp`), wrap each subject's command in the helper's stamp runner (a `.ran` stamp per run), order
`governance.temp_leak` after the subjects with DEPENDS, and change
tests/governance/temp_leak.cmake from "re-run every subject" to "read each subject's root from its first run; re-run only
the subjects that did not run in this invocation". research.r6_e51 moves to a new tier_extended check
`governance.temp_leak_extended`. A CMake self-test plants a leaked file, a leaked child process holding an open file and
a clean subject. Proof: old = new verdicts on the same commit, planted cases, timing from the next two gates.

## Technical Context

**Language/Version**: CMake 3.28+ script mode and test properties (portable rule: no Python, no new C++ program)
**Primary Dependencies**: CTest (ENVIRONMENT, FIXTURES_REQUIRED, DEPENDS, RESOURCE_LOCK, LABELS), MG-1034's
`governance.r8_test_temp_reset` and `tests/governance/r8/test_families.cmake MODE=reset`, MG-1014's tiers.cmake
**Storage**: files under `<build>/test-temp/` and `<build>/temp_leak/` (build tree only)
**Testing**: `governance.temp_leak_selftest` (planted cases), `ctest -R "^governance\.temp_leak$"` alone (re-run path),
the default-tier preset (first-run path), the extended preset (r6_e51), `^(governance|docs)\.`, `build.tier`
**Target Platform**: Windows x64 of record; Linux/macOS registrations get the same properties (TMPDIR set too)
**Project Type**: test-suite configuration
**Performance Goals**: governance.temp_leak < 30 s in a default gate (from 343 s); 0 re-runs
**Constraints**: subject names, original commands and arguments, labels, timeouts and pass expressions unchanged (the
command is wrapped, output and exact exit code passed through); no timeout cut, no retry;
MG_KEEP_TEMP and MG_LEDGER_GIT_CACHE behaviour unchanged; Windows outputs byte-identical
**Scale/Scope**: 17 default subjects + 1 extended; 2 CMake files and 1 CMake script changed, 1 self-test script added

## Constitution Check

- I Native toolchains: CMake only. PASS.
- II Qt-free core: no product or mg_core change. PASS.
- V Test-first, evidence-backed: the self-test's planted cases fail before the check change (the old check re-runs and
  cannot see first-run leftovers of a planted subject) and pass after; old/new verdict listing in evidence/. PASS.
- VI Honest measurement: before/after times taken from gate manifests (MG-1009), not estimated. PASS.
- Workflow: Spec Kit steps, one commit per step, no attribution. PASS.

Post-design re-check: unchanged, PASS.

## Project Structure

### Documentation (this feature)

```text
specs/1199-mg-1199-temp-leak-first-run-per-test-check/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md, tasks.md
├── contracts/temp-leak-check.md
├── checklists/
└── evidence/ (old-new-verdicts.txt, selftest.log, timing.md)
```

### Source Code (repository root)

```text
tests/governance/CMakeLists.txt        temp_leak block: subject list (17), DEPENDS, the deferred per-directory pass
                                       adds TEMP/TMP/TMPDIR + FIXTURES_REQUIRED mg_test_temp to each subject;
                                       governance.temp_leak_extended (tier_extended) and governance.temp_leak_selftest
tests/governance/temp_leak.cmake       first-run mode: read the .ran stamps, judge roots, re-run absent subjects (old path)
tests/cmake/MidiGenesisParamTests.cmake   helper gains mg_test_stamp_wrap(<test>) (MG-1034 file; coordinate)
tests/cmake/mg_test_stamp_run.cmake   stamp runner (or a tiny C++ launcher if CMake cannot pass the exact exit code)
tests/governance/r8/test_families.cmake   MODE=reset also writes <build>/temp-leak/invocation.start (MG-1034 file)
tests/governance/temp_leak_selftest.cmake   planted subjects in a scratch folder (file, child process, clean)
tests/tiers.cmake                      mg_tier_entry(governance.temp_leak_extended TIER extended DISPOSITION ...)
```

**Structure Decision**: keep the check in its existing script and registration block; MG-1198 leaves these files to this
feature (gate-time plan, wave A).

## Design

0. **Stamps (build engineer review).** The helper's stamp runner writes `<build>/temp-leak/<test>.ran` with a run id
   and UTC start time before the command, runs the original command with inherited stdout/stderr, then adds the end
   time and exit code and exits with the same code. The reset fixture writes `invocation.start`. A stamp counts only
   when complete and newer than `invocation.start` (research R1).
1. **Per-test roots.** The deferred `_mg_temp_leak_lock_dir` pass that already adds `temp_leak_<name>` locks to each
   subject also sets ENVIRONMENT `TEMP|TMP|TMPDIR=<build>/test-temp/lNN` (APPEND after existing entries, replacing
   none: a subject that already sets TEMP keeps its own value and the check reads that folder) and FIXTURES_REQUIRED
   `mg_test_temp`; the folder is created at configure time.
2. **Ordering.** `governance.temp_leak` gets DEPENDS on every default subject. DEPENDS orders without pulling, so a
   filtered subject run never starts the check (research R2).
3. **Check.** temp_leak.cmake reads `invocation.start` and each subject's `.ran` stamp; a complete stamp newer than the
   marker marks it run, and its `pass` field (the runner applies the subject's registered pass expression to the output it
   passes through, or exit code 0 when there is none) marks passed/failed. The re-run path's commands, read from the
   listing, now start with the stamp runner; a re-run rewrites that subject's stamp, which is accepted (TEMP still points
   to the private folder). For each run subject: failed → "cannot judge"; passed → list the
   root (minus the mg_ledger cache file). For each subject not run: the old re-run path unchanged. Leftovers go to
   `<build>/temp_leak/leftovers.txt`; the files stay. Summary line as today plus "first-run N, re-run M".
4. **Extended.** `governance.temp_leak_extended` runs the same script with `-DTESTS=^research\.r6_e51$`, labels
   governance + tier_extended, DEPENDS research.r6_e51, FIXTURES_REQUIRED r7_oracle_runner (for its re-run path).
5. **Self-test.** Scratch folder with an `invocation.start` marker, `.ran` stamps for three planted subjects (plus one
   stale stamp older than the marker, which must cause a re-run) and their roots: leaked file →
   FAIL naming `leak.txt`; child process started with its PID recorded (PowerShell `Start-Process -PassThru` on
   Windows, `sh -c '... & echo $!'` elsewhere) writing to `held.txt` → FAIL naming `held.txt`, then that PID is stopped;
   clean → OK. Judged by the expected lines.

## Complexity Tracking

None.
