---
description: "Task list for MG-776 holdout unseal and verification"
---

# Tasks: Holdout unseal and verification after the evidence build freeze

**Input**: Design documents from `specs/776-mg-776-holdout-unseal-and-verification-after-the-eviden/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/holdout-cli.md, quickstart.md

**Tests**: requested (test-first): `governance.r6_holdout_unsealed`, `governance.r6_holdout_after_freeze`.
**Seal rule**: no task opens, lists, reads, hashes or compares {main}/out/r6-holdout or its backup; every test uses
the synthetic stand-in built by tests/r6/holdout/standin.py in a scratch folder under the build tree.

## Phase 1: Setup

- [X] T001 Create tests/r6/holdout/ and register `governance.r6_holdout_unsealed` and `governance.r6_holdout_after_freeze` (TIMEOUT 300, PASS_REGULAR_EXPRESSION "r6_holdout_<name>: OK", LABELS governance, scratch `${CMAKE_BINARY_DIR}/r6_holdout_standin`, `--midigenesis $<TARGET_FILE:midigenesis>`) in tests/r6/experiments.cmake

## Phase 2: Foundational

- [X] T002 Write the synthetic stand-in builder tests/r6/holdout/standin.py: 30 `briefs/brief-NN.md`, 30 `sidecars/brief-NN.targets.json`, 12 `songs/song-NN.mgl` (valid MGL, one optionally invalid), its own sealed.sha256 in the R6-245 format (72 sorted `<sha256>  <path>` lines, final `set <sha256>` over the LF-joined file lines), a planted repository root (git init, tests/fixtures/r6/holdout/sealed.sha256, optional evidence-build record with `source_commit`) and helpers to run corpus.py
- [X] T003 Add the shared holdout helpers (hash-file parse in the R6-245 format, raw-byte sha256, set verification) to scripts/experiments/corpus.py

## Phase 3: User Story 1 - Unseal only after the freeze, verify every file (P1)

**Goal**: `corpus.py holdout unseal|verify` copies a verified set and records it; verification re-checks committed files.
**Independent test**: `governance.r6_holdout_unsealed` on the stand-in.

- [X] T004 [US1] Write tests/r6/holdout/test_holdout_unsealed.py (failing first): US1 AC1 unsealed 72/72 with record fields; AC2 one changed byte -> `holdout_hash_mismatch`, nothing copied; AC3 missing file -> `holdout_files_missing`, nothing copied; AC4 invalid song excluded with its diagnostic code and copied unchanged; AC5 verify after commit -> `verified`, planted one-byte change -> `holdout_hash_mismatch`; exit 2 without `--from`, exit 3 unreadable source, exit 5 malformed sealed.sha256; repository mode: `holdout verify` on the real repository reports `sealed` (before MG-769) or `verified`
- [X] T005 [US1] Implement `holdout unseal --from DIR [--root DIR] [--midigenesis EXE]` in scripts/experiments/corpus.py per contracts/holdout-cli.md (verify before copy, `mgl validate` per song, unseal.json `midigenesis.r6.holdout_unseal.v1` with files, set_sha256, evidence_source_commit, evidence_build_sha256, songs_checked, excluded [{file, code}], users [E43, E63], tool; no content, no home path)
- [X] T006 [US1] Implement `holdout verify [--root DIR]` in scripts/experiments/corpus.py (`sealed`, `holdout_files_unexpected`, `verified`, `holdout_hash_mismatch`, `holdout_files_missing`)
- [X] T007 [US1] Add the post-unseal exemption to `check_absent` in tests/r6/holdout_sealed/check_holdout_sealed.py (with unseal.json present, the listed paths and unseal.json are allowed and not reported as equal to a sealed hash) plus a self-test case

## Phase 4: User Story 2 - Never before the freeze (P1)

**Goal**: no unseal before the evidence build; committed unseal descends from the evidence source commit.
**Independent test**: `governance.r6_holdout_after_freeze`.

- [X] T008 [US2] Write tests/r6/holdout/test_holdout_after_freeze.py (failing first): AC1 no evidence-build record -> exit 7 and nothing touched; target holding more than sealed.sha256 -> exit 7; AC2 committed record after the source commit -> `verified`, record naming another commit or an unseal commit not descending from it -> `unseal_not_after_freeze`, uncommitted record -> `unseal_not_committed`; AC3 ledger scan: only experiment-kind features (MG-800 E43, MG-817 E63) and the R6-060 integration feature list MG-776 as a predecessor; AC4 repository mode: before MG-769 the set is `sealed` and the folder holds only sealed.sha256
- [X] T009 [US2] Implement the refusals (no evidence-build record, non-empty target) and the ancestry checks (`git log --diff-filter=A` for the commit adding unseal.json, `git merge-base --is-ancestor`) in scripts/experiments/corpus.py

## Phase 5: Polish

- [X] T010 [P] Document the holdout group (exit classes differ from the older 0/1/2 commands) in the corpus.py docstring and scripts/experiments/README.md
- [X] T011 Build, run `ctest -R "^governance\.r6_holdout"` through the build token and write dev evidence .autonomy/evidence/MG-776/dev/ (local only)
- [ ] T012 After MG-769 (not in this pre-build): real unseal from {main}/out/r6-holdout, commit, evidence .autonomy/evidence/MG-776/holdout-unseal.json

## Dependencies

T001 -> T002/T003 -> US1 (T004 -> T005, T006, T007) -> US2 (T008 -> T009) -> T010, T011. T012 waits on MG-769.
US2 reuses the unseal command of US1. Parallel: T002 and T003 (different files); T007 beside T005/T006; T010.

## Implementation strategy

MVP is US1 on the stand-in; US2 adds the freeze ordering; T012 is the frozen-build run.

## Phase 6: Convergence

- [X] T013 Accept the listed holdout paths and unseal.json in the MG-659 fixture-manifest check once tests/fixtures/r6/holdout/unseal.json exists (tests/r6/fixture_manifest/check_fixture_manifest.py check 6, plus self-test cases for an accepted listed path and a refused unlisted one) per Spec §Edge Cases "afterwards it accepts exactly the listed files and the record" (missing)
