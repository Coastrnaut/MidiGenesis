# Implementation Plan: Serial tests off the gate's serial chain

**Branch**: `feat/mg-1204-serial-parallel` | **Date**: 2026-12-11 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/1204-mg-1204-serial-tests-parallel/spec.md`

## Summary

The two heavy client checks get a case-shard argument (`-DSHARD=K/N`, default 1/1) in their CMake script. The
embedded Python driver skips the cases that are not its own. client.cmake registers four shards per check, each with
its own work folder and temporary root, PROCESSORS 6 and a COST, and none is RUN_SERIAL. test_review_hub's settle step
delivers posted events, and its restart/key-press checks wait with QTRY_COMPARE; studio_pages.cmake moves it back to
RESOURCE_LOCK qt-offscreen. The proof is a ×20 run at -j 24 beside a build or gate, a planted run where every shard
fails, and summed counts.

## Technical Context

**Language/Version**: CMake 3.28+ scripts with embedded Python 3 (`python -I`) driver text; C++20 with Qt Test (test_review_hub)
**Primary Dependencies**: CTest (PROCESSORS, COST, RESOURCE_LOCK), scripts/experiments/studio.py client, midigenesis_ws, mg_evidence
**Storage**: per-shard WORK folders under the build tree (`mg752_cp<K>`, `mg752_ar<K>`: short so archive-export paths stay under 260 characters), each with its own `run-*` folders and `_tmp` root
**Testing**: the eight shards and test_review_hub themselves; ×20 proof; planted failure run
**Target Platform**: Windows x64 (gate), Linux/macOS CI unchanged
**Project Type**: test infrastructure
**Performance Goals**: serial chain −8..9 min per warm gate (SC-004)
**Constraints**: no timeout, retry or product change (FR-007); 4-helper-process rule (each shard runs one studio child at a time)
**Scale/Scope**: 5 files plus this specs folder

## Constitution Check

- I (native toolchains): no toolchain change. Pass.
- II (offline, deterministic core): offline checks, no provider; core untouched. Pass.
- V (test-first, evidence): ×20 proof, planted failure in each shard, summed counts, OD-R8-15 rows. Pass.
- VI (honest quality): a test that still fails stays serial with the observed reason; no retries or longer timeouts. Pass.
- VII (provenance): evidence files name the run, machine load and commit. Pass.

## Project Structure

### Documentation (this feature)

```text
specs/1204-mg-1204-serial-tests-parallel/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md, tasks.md
├── contracts/shard-contract.md
├── checklists/
└── evidence/ (test-name-map.md, counts.md, repeat-20.md, planted.md, od-r8-15-rows.md)
```

### Source Code (repository root)

```text
tests/r6/operator/client/client.cmake          # 4 shards per heavy check, PROCESSORS 6, COST, own WORK/temp
tests/r6/operator/client/client_parity.cmake   # -DSHARD=K/N case filter (index i mod N = K-1)
tests/r6/operator/driver/authored_replay.cmake # -DSHARD=K/N unit filter (dedup songs, then hazards)
tests/gui/test_review_hub.cpp                  # settle() delivers posted events; QTRY_COMPARE in the restart tests
tests/studio_pages.cmake                       # test_review_hub: RESOURCE_LOCK qt-offscreen
```

**Structure Decision**: Edit in place. No new files outside the specs folder.

## Complexity Tracking

None.
