# Implementation Plan: A consent read survives another program's write (MG-4201)

**Branch**: `fix/mg-4201-consent-read` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/4201-mg-4201-consent-read-survives-a-write/spec.md`

## Summary

When the consent store's file exists but cannot be opened, every read of it tries again. It keeps trying until the
store's lock wait ends, pausing one lock step between tries. Only after that does it return today's `ws.consent.store_io`
"the consent store cannot be opened". A damaged store, a missing store and a failure to check whether the file exists
keep today's behaviour and do not wait. Writes are unchanged.

## Technical Context

**Language/Version**: C++20 (MSVC, GCC and Clang presets)
**Primary Dependencies**: none new. The change is in mg_core only, which stays Qt-free and network-free.
**Storage**: the one consent store file (JSON) and its `.lock` file.
**Testing**: a new Qt-free standalone check under the mg_core_tests launcher, with the CTest names `backlog.mg4201.*`,
next to backlog.r8_257 in tests/privacy_provider.cmake. The AC-1 check is the shared-store run (T009: r6_consent_single_store's concurrent mode
on ONE consent store path); the many-writers run with a store each is the earlier proof.
**Target Platform**: Windows x64 (of record), plus Linux and macOS (no behaviour change there).
**Performance Goals**: a read that opens at once costs the same as today. A read that cannot open waits at most lockWait
(5 s by default).
**Constraints**: no new public interface; the diagnostic codes and texts are unchanged.
**Scale/Scope**: one function, `ConsentStoreFile::load()` in src/workspace/consent_store.cpp, and one test program.

## Constitution Check

- I. Native toolchains: C++/CMake only. Pass.
- Qt-free core: the change and the test are in mg_core and use no Qt. Pass.
- Offline default and consent: an unreadable store never counts as consent (FR-002), and a refusal stays a refusal. Pass.
- Tests with planted faults: a single attempt is the planted fault (SC-002). Pass.
- No history or evidence is edited. Pass.

## Project Structure

### Documentation (this feature)

```text
specs/4201-mg-4201-consent-read-survives-a-write/
├── spec.md
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── checklists/requirements.md
└── tasks.md            (from /speckit-tasks)
```

### Source Code (repository root)

```text
src/workspace/consent_store.cpp                      # load(): retry the open within lockWait
tests/core_standalone/mg4201_consent_read_check.cpp  # new: held briefly, held too long, damaged, missing
tests/privacy_provider.cmake                         # registers backlog.mg4201.ac0N
```

**Structure Decision**: the test is a standalone core check, like mg2530_consent_rights_check. It needs no Qt and runs on
every platform. A file can be held unopenable only on Windows, where an exclusive share mode does it. On Linux and macOS
those cases print a skip line and pass, because the unopenable moment does not happen there.

## Results

Recorded 2026-12-23 from runs of the combined build of integ/round3-small (.claude/worktrees/integ-q-merge,
build/windows-msvc-ninja/Release).

- Regex `^backlog\.mg4201\.|^backlog\.r8_257\.|consent` at 04e0c32c4d: the 14 tests it names in the full test list all
  passed, the three new ones (backlog.mg4201.ac02_held_open_read, ac03_unreadable_refused, ac04_no_consent_lost) among them
  (C:/GIT/MidiGenesis-tmp/batch-p-logs/r3-tests-final.log).
- Many-writers proof (12 rounds of 8 processes of `r6_consent_single_store concurrent`, 96 runs; each run a store of its own
  with two writing threads, not one store shared by the 8 programs: reader EE, 2026-12-23), the same script pointed at
  the new build (C:/GIT/MidiGenesis-tmp/batch-p-logs/mg4201-proof-A/run.sh) at fd41692173: 96 of 96 rc=0, no refusal
  (mg4201-proof-A/result-fd41692173.txt). Before, on the build of 8aff65a9b8 (C:/GIT/MidiGenesis-tmp/mg4201-proof/result.txt):
  93 rc=0 and 3 rc=1, each "song 2 call 1: ws.consent.store_io the consent store cannot be opened" (AC-1, SC-001).
- The planted fault of T007 (load() with one attempt; C:/GIT/MidiGenesis-tmp/spec-handover/planted-4201-single-attempt.patch),
  run 2026-12-24 on the group-2 branch (slot-2b): backlog.mg4201.ac02_held_open_read failed at
  "CHECK failed: g.ok() && g.value().has_value() (tests/core_standalone/mg4201_consent_read_check.cpp:78)", and
  backlog.mg4201.ac03_unreadable_refused at "CHECK failed: loadMs >= 200 (...mg4201_consent_read_check.cpp:123)" (the refusal
  came before the wait); ac01 and ac04 passed. Log: spec-handover/MG-4201-plants-run-2026-12-24/planted-4201-single-attempt.ctest.log.
  The retry was restored (slot clean after).
- T009 (8 programs on one shared store, 12 rounds): backlog.mg4201.ac01_programs_share_one_store passed on 2026-12-24
  (C:/GIT/MidiGenesis-tmp/group-logs/g2/test-1.log and test-3.log).

## Complexity Tracking

None.
