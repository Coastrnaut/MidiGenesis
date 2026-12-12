# Implementation Plan: Ledger roundtrip, stale concurrent allocation refusal, status accounting (MG-1001)

**Branch**: `round8/mg-1000-1004-governance` | **Date**: 2026-12-09 | **Spec**: [spec.md](spec.md)

## Summary

Extend `mg_ledger` (tools/ledger, S2 order: chore -> MG-1001 -> MG-1003) with: a stale-ledger refusal in the one save
function (load-to-save change, `MG_LEDGER_EXPECT_SHA256`); optional `successor`/`retired` fields with validator rules,
a `set pass` refusal and a status accounting section plus the Round 6 row note in the evidence report; later-id
ordering read from scope text, enforced by the validator (record) and `premerge check` (ORDER finding); the canonical
id helpers. Extend the Round 6 migration audit (tools/repo_check/checks/round6_migration.cpp) with the round8 split.
New cmake -P tests on copies of the ledger and plan, as the four-digit chore's test does.

## Technical Context

**Language/Version**: C++20; CMake 3.28 scripts for tests
**Primary Dependencies**: mg_ledger_lib (tools/ledger), tools/ledger/sha256.h, tools/ledger/mgid.h; mg_repo_check
**Storage**: ledger JSON (copies in tests only)
**Testing**: CTest cmake -P drivers in tests/ledger_cpp/r8/; existing round6_migration self-test; mgid_test.cpp
**Target Platform**: Windows x64 of record; Linux/macOS dev
**Constraints**: byte-identical output for unchanged ledgers (writer form unchanged); existing expected-output case sets
must stay green, so new report text appears only when its data exists (successor/retired) or the round7 condition holds;
no repository ledger write by tests; no network
**Scale/Scope**: 1095 records; 17 later-id ordering entries (16 enforced, 1 soft edge not enforced: MG-1043 -> MG-1078, FR-016)

## Constitution Check

- I native C++/CMake: PASS. II offline, deterministic: PASS (hash of local bytes only).
- V test-first: planted cases before code (tasks order). PASS. VI honest: retired work never newly passed. PASS.
- VII provenance: original pass kept, successor distinct. PASS. Scope: no Qt; mg_core untouched. PASS.
- Post-design re-check (redo through the Skill tool, after FR-016): the soft-edge rule adds no process, network or
  ledger rewrite; the live plan contradiction is reported, not edited. All gates PASS.

## Project Structure

```text
tools/ledger/ledger.cpp, ledger.h      # save: stale refusal (load hash map, MG_LEDGER_EXPECT_SHA256, test race hook)
tools/ledger/validate.cpp              # successor/retired rules; later-id ordering rules
tools/ledger/commands.cpp, commands.h  # set pass refusal for retired; fnum/mgIdAtLeast3 -> mgid; ordering parser
tools/ledger/premerge.cpp              # ORDER finding for --feature ids
tools/ledger/reports.cpp               # status accounting table, summary rows, Round 6 row note
tools/ledger/round.cpp                 # isMgId -> mgid
tools/repo_check/checks/round6_migration.cpp  # round8 split assertion + planted cases
tests/ledger_cpp/r8/*.cmake            # new drivers
tests/ledger_cpp/CMakeLists.txt        # registrations (S2-adjacent; G1 owns tests/ledger_cpp additions)
tests/ledger_cpp/mgid_test.cpp         # canonical helper cases
docs/lab/engineering/reports/feature-evidence.md, docs/lab/engineering/rounds/round2/owner-review.md  # regenerated
```

## Complexity Tracking

The test race hook (`MG_LEDGER_TEST_RACE_FROM`, tests only, like MG_LEDGER_NOW) is the one test seam; it lets the
load-to-save check be tested without timing.
