# Tasks: Evidence-build record for build inputs changed after EBR-007

**Input**: spec.md, plan.md, research.md, quickstart.md

## Phase 1: User Stories 1 and 2 (P1)

- [X] T001 [US1] [US2] Write tests/evidence/mg3585_record/mg3585_record.cmake, check mode: FR-001 LF digest of the MG-769 record equals supersedes.sha256 and supersedes.path; FR-002 schema, feature, 40-hex ancestor source commit, exactly release/core-release/fp-fast-probe with build_type Release, held status not live; FR-003 fixture manifest and sealed hash file digests at the source commit; "history missing" on an unknown commit; prints `mg3585_record: OK`
- [X] T002 [US1] [US2] Planted mode in the same script: 4 copies (MG-769 byte, fixture digest, source commit, missing configuration), each must fail naming its field (FR-005)
- [X] T003 Register evidence.mg3585_record and evidence.mg3585_record_planted in tests/evidence/CMakeLists.txt (label evidence, exit-code judged)

## Phase 2: Checks

- [X] T004 Reconfigure; run the two tests and evidence.r7_build_record; run `ctest --preset agent-ninja-product`; record results in quickstart.md

## Dependencies

T001 before T002; T003 with T001.
