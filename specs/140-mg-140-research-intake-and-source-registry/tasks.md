---
description: "Task list for MG-140 Research intake and source registry"
---

# Tasks: MG-140 Research intake and source registry

**Input**: Design documents from `specs/140-mg-140-research-intake-and-source-registry/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/research-check-cli.md
**Tests**: Required (constitution V, test-first; spec FR-008).

## Phase 1: Setup

- [X] T001 Create evidence directory `.autonomy/evidence/MG-140/` for red/green logs

## Phase 2: Foundational (test first)

- [X] T002 Write unittest `tests/scripts/test_research_check.py` covering: committed register passes (exit 0, "165/165"); fewer than 40 sources fails ("minimum 40"); empty required field fails naming `<id>.<field>`; duplicate id fails; duplicate DOI fails; malformed URL (no scheme / whitespace) fails; malformed DOI fails; non-ISO access_date fails; verification_level outside {full text, abstract, official page, publisher page, bibliographic record} fails; feature ID uncovered fails; unknown feature ID (MG-136, MG-302) fails; feature map entry with neither sources nor a rationale starting "No external source needed:" fails; feature map referencing a non-existent source id fails; source.informs inconsistent with feature_map fails; forbidden clearance phrase ("cleared for use", "does not infringe", ...) fails; missing file / invalid JSON exits 2. Tests mutate temp copies only.
- [X] T003 Run the test before the checker exists and save output to `.autonomy/evidence/MG-140/red-phase-test.log` (must fail)
- [X] T004 Register `governance.research_register` next to other `governance.*` tests in `tests/CMakeLists.txt`

## Phase 3: User Story 2 — Reviewer confirms no invented or incomplete citations (P1)

**Independent test**: `python -I scripts/research_check.py` exit 0; negative copies fail.

- [X] T005 [US2] Implement `scripts/research_check.py` per contracts/research-check-cli.md and data-model.md rules (`schema_version` must be 1; `id` matches `S\d{3}`; DOI `^10\.\d{4,9}/\S+$` or `none`; URL http(s) with host, no whitespace; ISO dates; MG-137..MG-301 exact coverage; forbidden phrase list from spec Clarifications), stdlib only, no network, no writes

## Phase 4: User Story 1 — Implementer finds verified evidence (P1)

**Independent test**: any MG ID in MG-137..MG-301 has sources or rationale in the register.

- [X] T006 [US1] Write `docs/research/sources.json` from the 2026-11-30 verified research passes: ≥40 sources with all FR-002 fields, `informs` lists, `excluded` list of unverified candidates with reasons
- [X] T007 [US1] Fill `feature_map` in `docs/research/sources.json` for all 165 IDs (sources or "No external source needed: ..." rationale), consistent with `informs`
- [X] T008 [US1] Write `docs/research/source-register.md`: method, per-category tables (id, citation, DOI/URL, level, claim+locator, limitation, provenance, decision, MG IDs), feature-to-source map, exclusions, key downstream findings
- [X] T009 [US1] Add a status/pointer section to `docs/research/round2-musical-intelligence.md` (keep all existing content) naming the register and the superseded `round2-sources.json` name

## Phase 5: User Story 3 — Owner sees legal and license risk honestly (P2)

- [X] T010 [US3] Add license/provenance notes to `docs/research/sources.json` and a license section to `docs/research/source-register.md`

## Phase 6: Polish & verification

- [X] T011 Run checker and unittest green; save `.autonomy/evidence/MG-140/research-check.log` and `unittest-green.log`
- [X] T012 Native gate: `cmake --preset windows-msvc`, `cmake --build --preset windows-msvc-debug -j 24`, `ctest --preset windows-msvc-debug -R governance`; save the log under `.autonomy/evidence/MG-140/` with source revision
- [X] T013 Confirm no changes to `.autonomy/ledger.json`, README.md, scripts/run-gates.ps1, scripts/ledger.py or C++ sources (`git diff --stat main`)

## Dependencies

T001 → T002 → T003 → T004 → T005 → (T006, T007, T010 same file: sequential) → T008 → T009 → T011 → T012 → T013. US2 checker gates US1/US3 data.

## Parallel opportunities

T008 and T009 touch different files and may proceed in parallel after T007/T010.

## Implementation strategy

MVP = checker (US2) + register with ≥40 sources and full coverage (US1); license notes (US3) complete the gate. Commit after each phase.

## Phase 7: Convergence

- [X] T014 Add a drift check so every source id and feature id in docs/research/sources.json appears in docs/research/source-register.md and no unknown S### id appears there, with negative tests in tests/scripts/test_research_check.py and checker option --register in scripts/research_check.py per FR-006 (partial)
