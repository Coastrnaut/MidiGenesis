# Tasks: MG-299 Packaging and licensing

**Input**: [spec.md](spec.md), [plan.md](plan.md), [research.md](research.md), [data-model.md](data-model.md),
[contracts/distribution-check-cli.md](contracts/distribution-check-cli.md), [quickstart.md](quickstart.md)

Tests are required (constitution V, test-first). Evidence goes under `.autonomy/evidence/MG-299/`.

## Phase 1: Setup

- [X] T001 Bind the feature and confirm the existing package tooling is unchanged (`scripts/check_package.py`, `scripts/sbom.py`, `tests/scripts/test_sbom.py`); record the source revision in .autonomy/evidence/MG-299/revision.txt

## Phase 2: Foundational (tests first)

- [X] T002 Write tests/scripts/test_distribution_check.py: live-repository case, a complete synthetic package (tree + manifest + SBOM) that passes, and one negative case per rule (see plan "Negative tests") on temporary copies of docs/licenses
- [X] T003 Register CTest `governance.distribution` in tests/CMakeLists.txt next to `governance.sbom`
- [X] T004 Run the new test before the checker exists and save the failing output to .autonomy/evidence/MG-299/red-phase-test.log

## Phase 3: User Story 1 - Every distribution claim is accounted for (P1)

**Independent test**: `python -I scripts/distribution_check.py` on the repository exits 0, lists counts per status and the open decisions; the register negatives fail.

- [X] T005 [US1] Create docs/licenses/distribution-claims.json (schema `midigenesis.distribution-claims` v1) with claims for MIT code, Qt, FFmpeg, SQLite, VC++ runtime, FluidSynth (+SDL3, libsndfile), SoundFonts, libprojectM (+presets), GLEW, model weights, Anthropic API, LM Studio/Qwen, SBOM, LGPL source mechanism, clean install; status enum "verified, not-shipped, open-owner-decision, pending-human-validation"; `verified` requires existing evidence paths; `not-shipped` requires `forbidden_patterns` unless `service: true`
- [X] T006 [US1] Create docs/licenses/packaging-review.md with per-topic facts (Qt LGPL, VC++, optional assets, API terms, SBOM), `## Open owner decisions` list (`- **OD-n** ...`) with facts and options, and the clean Windows Sandbox/VM procedure
- [X] T007 [US1] Add `external_services` (Anthropic API, LM Studio/local Qwen) and update the Qt `release_hold` text in docs/licenses/dependencies.json
- [X] T008 [US1] Implement register validation, owner-decision cross-reference and dependency coverage in scripts/distribution_check.py

## Phase 4: User Story 2 - No bundled optional assets, no missing license texts (P1)

**Independent test**: synthetic packages with one defect each are refused; the complete one passes.

- [X] T009 [US2] Implement package input (`--manifest` / `--package`), forbidden-pattern refusal (case-insensitive basename, any depth), required license texts present and non-empty, shipped-family-to-notices check in scripts/distribution_check.py
- [X] T010 [US2] Implement `--sbom` cross-check (every manifest file present as `./package/<path>`, equal SHA-256, licenseConcluded not NOASSERTION) in scripts/distribution_check.py

## Phase 5: User Story 3 - LGPL relinking and source text (P1)

**Independent test**: removing the LGPL heading or any required statement fails; "written offer is provided" wording fails while OD-1 is open.

- [X] T011 [US3] Add the section "Qt and FFmpeg (LGPL): relinking and corresponding source" and the API/local-model terms paragraph to docs/licenses/THIRD_PARTY_NOTICES.md
- [X] T012 [US3] Implement the LGPL statement checks and the forbidden written-offer wording rule in scripts/distribution_check.py

## Phase 6: User Story 4 - Clean install procedure, pending (P2)

**Independent test**: the clean-install claim is reported pending-human-validation; verified without evidence fails.

- [X] T013 [US4] Implement the `human_validation` rule in scripts/distribution_check.py and keep the clean-install claim pending in docs/licenses/distribution-claims.json

## Phase 7: Polish and evidence

- [X] T014 [P] Add research sources S170-S172 to docs/research/sources.json and docs/research/source-register.md, extend the MG-299 feature map, and add an MG-299 paragraph to docs/research/round2-musical-intelligence.md; run `python -I scripts/research_check.py`
- [X] T015 [P] Point docs/licenses/review-register.md to the MG-299 review (history preserved)
- [X] T016 Build Debug and Release presets and the Qt-free core (configure + core Debug build + `ctest` core subset); save logs to .autonomy/evidence/MG-299/
- [X] T017 Run `ctest --preset windows-msvc-release -R "governance\.(distribution|sbom|research_register)"` and save the log to .autonomy/evidence/MG-299/
- [X] T018 Stage the Release install to build/stage-mg299, run check_package.py --manifest, sbom.py --package and distribution_check.py --manifest --sbom; save logs and reports to .autonomy/evidence/MG-299/staged-package/
- [X] T019 Confirm the sbom.py source scan stays clean with the new script (`python -I scripts/sbom.py --out <tmp>` reports 0 unresolved)

## Dependencies

T001 ÃƒÆ’Ã‚Â¢ÃƒÂ¢Ã¢â€šÂ¬Ã‚Â ÃƒÂ¢Ã¢â€šÂ¬Ã¢â€žÂ¢ T002..T004 ÃƒÆ’Ã‚Â¢ÃƒÂ¢Ã¢â€šÂ¬Ã‚Â ÃƒÂ¢Ã¢â€šÂ¬Ã¢â€žÂ¢ US1 (T005..T008) ÃƒÆ’Ã‚Â¢ÃƒÂ¢Ã¢â€šÂ¬Ã‚Â ÃƒÂ¢Ã¢â€šÂ¬Ã¢â€žÂ¢ US2 (T009, T010) and US3 (T011, T012) ÃƒÆ’Ã‚Â¢ÃƒÂ¢Ã¢â€šÂ¬Ã‚Â ÃƒÂ¢Ã¢â€šÂ¬Ã¢â€žÂ¢ US4 (T013) ÃƒÆ’Ã‚Â¢ÃƒÂ¢Ã¢â€šÂ¬Ã‚Â ÃƒÂ¢Ã¢â€šÂ¬Ã¢â€žÂ¢ T014..T019.
US2 and US3 touch the same checker file, so they run sequentially; T014 and T015 are parallel.

## Implementation strategy

MVP is US1 (claim register + checker on the repository). US2/US3 add the package and notices checks; US4 is a
record plus one rule. All work stays in scripts/, tests/scripts/, tests/CMakeLists.txt and docs/.

## Phase 8: Convergence

- [X] T020 Require every runtime dependency in docs/licenses/dependencies.json to be covered by at least one claim with notice_terms in scripts/distribution_check.py, with a negative test in tests/scripts/test_distribution_check.py, per FR-009 (partial)

## Phase 9: Owner decisions 2026-11-30 (amendment)

- [X] T021 Tests first: written-offer section and each element required, e-mail address refused, `on-hold` needs owner_decision/decided/revisit, taken decisions listed under "Decided owner decisions" (and the reverse), live decision states; red run saved to .autonomy/evidence/MG-299/owner-decisions/red-phase-test.log
- [X] T022 Implement the written-offer, e-mail, `on-hold` and decided-decision rules and the OWNER HOLDS report in scripts/distribution_check.py
- [X] T023 OD-1: add the written offer to docs/licenses/THIRD_PARTY_NOTICES.md; DC-05 verified (counsel review still advised)
- [X] T024 OD-2: read Microsoft's Visual Studio 2026 distributable-code page (S200), compare the shipped CRT DLLs with Microsoft.VC145.CRT (od2-crt-provenance.log); DC-06 verified
- [X] T025 OD-3: compare the deployed Qt modules/plugins with the local Qt 6.11.1 attribution pages (od3-qt-attribution-coverage.log); record the gap and keep DC-15 open
- [X] T026 OD-4: DC-18 on-hold with revisit condition; OD-5: read the official Qwen3.8-27B model card (S201), name the tested model with its stated license and link in docs/guides/provider-operations.md and docs/guides/api-mcp-setup.md; DC-19 verified
- [X] T027 Add S200/S201 to docs/research/sources.json and source-register.md (totals), update packaging-review.md (open and decided lists), review-register.md, dependencies.json and round2-musical-intelligence.md
- [X] T028 Build Release; run `python -I scripts/research_check.py`, `ctest --preset windows-msvc-release -R "governance|^docs\."` and the staged-package check; save logs to .autonomy/evidence/MG-299/owner-decisions/
