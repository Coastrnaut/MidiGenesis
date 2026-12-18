# Implementation Plan: MG-3686 title-anchored briefs and per-parent provenance records

**Branch**: `feat/mg-3686-3687` | **Date**: 2026-12-18 | **Spec**: [spec.md](spec.md)

## Summary

The work splits into these pieces:
- **Records.** One Qt-free module builds and checks two records: the forward record (`mg.provenance.forward/1`), for a
  factory parent or a later step, and the historical V1->V2 record (`mg.provenance.historical/1`).
- **Writing.** The post-step writes a forward record into every attempt.
- **CLI.** Three subcommands check a record, write a step record and build the historical record.
- **Checks.** accept.py classifies the parent and refuses `provenance_missing` and `provenance_mismatch`. The reprover
  quarantines an unrecorded parent chart and a record that disagrees with the re-run.
- **Anchors.** Pool cells may carry an anchor, and the run record keeps it.
- **No moved numbers.** Nothing that is scored changes.

## Technical Context

**Language/Version**: C++20 (MSVC, GCC/Clang presets); the experiment Python of scripts/experiments (accept.py) as a
thin caller.
**Primary Dependencies**: the existing core JSON, sha256 and file helpers, the MG-3659 song record (`frec::appendEvent`)
and the post-step (`factory_post`).
**Storage**: JSON files beside the attempt (`provenance.json`); the step and historical records go to paths the caller
names.
**Testing**: a new core test `core.factory_provenance` (C++, synthetic folders); additions to `cli.chart_accept`
(accept_test.py) and to the reprove test; the existing factory post, run and reprove suites must stay green.
**Target Platform**: Windows primary; Linux and macOS through the same code (no platform seam needed).
**Project Type**: CLI plus core library.
**Performance Goals**: a record is one small file. Building the historical record over 200 titles hashes at most
1000 files.
**Constraints**:
- Qt-free core.
- No network, model call or new process.
- No change to post.json, scores or MIDI bytes (FR-009).
- Holdout paths refused.
**Scale/Scope**: one module (~400 lines), three CLI subcommands, two Python hooks and three tests.

## Constitution Check

- I (platforms, Qt-free core): pass. Everything is in src/orchestration and src/ai, which are part of mg_core.
- Offline default: pass. Nothing is sent, and the records only read local files.
- Determinism and evidence: pass. Each record is sealed by its sha256, and the historical record is byte-stable.
- Experiment Python is a thin wrapper: pass. accept.py calls `midigenesis factory provenance check`; the hashing and
  comparison stay in C++ (governance.r7_thin_wrappers).
- Preserve historical evidence: pass. Old attempts are never rewritten, and a missing record on an old attempt is
  reported, not "repaired".

## Research decisions

- **R1. The record sits beside post.json, never inside it.**
  - Decision: write the record as its own file after the attempt's files.
  - Rationale: the MG-3680 re-proof compares post.json byte for byte with an archive, and computeAttempt must stay
    unchanged.
  - Alternative rejected: a `provenance` block in post.json, which would quarantine every archived attempt.
- **R2. The record file is registered as an MG-3659 event.**
  - Decision: register it with a `step` event named `provenance` (input: the MIDI sha256, or the chart's when there is
    no MIDI; output: the record's sha256).
  - Rationale: `factory state` reports an unrecorded file as a record problem.
- **R3. Accept classifies the parent; it does not search for records.**
  - Decision: O is matched by pinned hashes, the forward record comes from the contract path, and a legacy step id is
    accepted.
  - Rationale: Music's existing chains must keep working overnight (lead guard rail). O's provenance is the
    historical record by definition.
- **R4. The historical transform is known only on a byte match.**
  - Decision: a submission whose sha256 equals the V2 chart's sha256 gives a known transform; anything else is
    `unknown`.
  - Rationale: R10-1 says no record ties each edit to a session; anything more would be invented.
- **R5. The step record is a forward record with cohort `step` and `parent_record_sha256`.**
  - Decision: one schema for parents and steps, so the check is one function.
  - Alternative rejected: a separate step schema.
- **R6. The anchor is a label, not a gate.**
  - Decision: a mismatched anchor digest adds `anchor_mismatch` to the record; it does not refuse the send.
  - Rationale: the brief is a writing instruction; checks belong to accept.

- **R7. Accept's provenance step runs in `main()`, outside `accept()` and `verdict()`.**
  - Decision: classify and refuse in `main()`.
  - Rationale: the 128-142 and chain_revoked rule code hashes cover the sources of `accept()` and `verdict()`. Editing
    them would change the rule versions Music's credit relies on (lead guard rail). The batch path (parent = O) is
    unchanged.
- **R8. The MG-3659 song record allows the step name `provenance`.**
  - Decision: it is one more allowed name; older records stay valid.
  - Rationale: the post-step registers provenance.json as an event, as R2 requires.
- **R9. The reprover's provenance part is a public function, `addAttemptProvenance`.**
  - Decision: make it public so planted records can test `absent`, `ok` and every code.
  - Rationale: a re-proof of a real song reaches the record-problem check first whenever a file is altered.

## Project Structure

```text
include/midigenesis/orchestration/factory_provenance.h   new: records, check, historical
src/orchestration/factory_provenance.cpp                 new
src/orchestration/factory_post.cpp                       write provenance.json, register the event
src/orchestration/factory_reprove.cpp                    parent_provenance and own-record checks
include/midigenesis/ai/factory.h, src/ai/factory/factory_spec.cpp, factory_run.cpp
                                                         Cell.anchor parsed and carried in the attempt record
src/cli/factory_post_cli.cpp                             `factory provenance check|step|historical`
scripts/experiments/review/accept.py                     parent classification and the two refusals
tests/core/test_factory_provenance.cpp                   new (core.factory_provenance)
scripts/experiments/review/tests/accept_test.py          the planted accept cases
tests/core/ (the reprove test)                           the two quarantine cases
docs/cli/README.md                                       the three subcommands
```

## Complexity Tracking

None. There is no new module edge: orchestration already reads ai factory types.

## Phase 0/1 artifacts (backfilled 2026-12-18)

[research.md](research.md) (index of R1-R9 and the 12-18 clarifications), [data-model.md](data-model.md),
[contracts/provenance.md](contracts/provenance.md), [quickstart.md](quickstart.md). Constitution re-check: unchanged,
pass.
