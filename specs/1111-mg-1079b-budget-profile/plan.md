# Implementation Plan: Budget profile for paid runs (MG-1079 slice B)

**Branch**: `round8/mg-1079b-followups` | **Date**: 2026-12-10 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1111-mg-1079b-budget-profile/spec.md`

## Summary

A Qt-free reader for `mg.budget_profile/1` and `mg.share_opening/1` (MG-1079 data-model.md) in mg_core, and the
`--budget-profile FILE` option of the paid-run tool (`real_validation`): with a profile the run takes its combined cap
(over the profile's own share files), share caps, campaign end (also the key ring's hard stop for that run), opening
balance and album-bible output limit from the file, refuses owner-only shares without an opening entry for this
profile's SHA-256, refuses unlisted usable key labels at start, and writes `budget_profile_sha256` on dispatch lines.
Without a profile nothing changes (compiled constants, byte-identical outputs).

## Technical Context

**Language/Version**: C++20 (MSVC of record; GCC/Clang dev)

**Primary Dependencies**: mg_core (`Json::parseStrict` refuses duplicate keys, `Result`/`Status`, `sha256Hex`,
`ai::parseUsdMicros`, `ai::parseUtcTimestamp`, key-ring label rule); Qt Core only in the tool

**Storage**: profile file (read only); profile ledger `<key-ring ledger dir>/<ledger_name>` (read only, JSON lines);
profile share spend files `budget-<profile_id>-share-<share>.jsonl` beside the key-ring ledger

**Testing**: core program `budget_limits_check` gains cases `profile_parse` and `share_open` (CTest
`core.budget_profile_parse`, `core.budget_share_open`); Qt test `test_real_validation_budget` gains the tool cases
(11)-(14), (16) with mock runs, planted temporary key-ring ledgers and `mgrv::testing::setCampaignEnd`; core key-ring
test for the hard-stop override

**Target Platform**: Windows x64 (record), Linux, macOS (dev)

**Project Type**: core library + developer tool

**Performance Goals**: profile and ledger read once per run; ledger of 10,000 lines read in < 100 ms

**Constraints**: byte-identical outputs without a profile; no key, credential store entry or network in tests; Qt-free
core; the owner quote never copied out of the profile ledger

**Scale/Scope**: about 5 h (MG-1079 slice B estimate)

## Constitution Check

| Principle | Check | Status |
|-----------|-------|--------|
| I Native toolchains | C++/CMake only; no new Python | PASS |
| II Offline core | profile reader Qt-free and network-free in mg_core | PASS |
| III Safe integrations | a profile can only lower money limits; owner-only shares need an owner entry; no flag opens them | PASS |
| V Test-first | 17 malformed classes, owner-only open/closed/other-hash, byte-identity, cap/end, sha, album limit | PASS |
| VI Honest claims | mock runs labelled mock; no real run claimed | PASS |
| VII Privacy | profile holds labels and amounts only; owner quote stays in the profile ledger | PASS |

Post-design re-check: PASS.

## Project Structure

### Documentation (this feature)

```text
specs/1111-mg-1079b-budget-profile/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/budget-profile-b.md
└── tasks.md (speckit-tasks)
```

### Source Code (repository root)

```text
include/midigenesis/ai/budget_profile.h, src/ai/budget_profile.cpp  (new, mg_core)
include/midigenesis/ai/key_ring.h, src/ai/key_ring.cpp              (KeyRingSession hard-stop override)
src/CMakeLists.txt (or the mg_core source list)                      (new source)
tests/tools/real_validation.{h,cpp}                                  (--budget-profile; optional dispatch field)
tests/core_standalone/budget_limits_check.cpp, tests/orchestration/CMakeLists.txt (core cases)
tests/qt/test_real_validation_budget.cpp                             (tool cases)
docs/guides/privacy-security.md                                      (Recorded fields line)
```

**Structure Decision**: the reader lives beside MG-1079's `checkDeadline` in `src/ai` so the kit and the studio can use
it; the tool keeps all I/O (file reads, ledger paths).

## Complexity Tracking

No constitution violations.
