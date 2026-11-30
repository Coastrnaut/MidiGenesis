# Catalog Integration Requirements Quality Checklist: MG-252 Catalog integration

**Purpose**: Reviewer-owned "unit tests for the requirements" of catalog integration (target, metadata integrity, reachability, regression, evidence)
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirements-quality criterion satisfied; it does not mean the
implementation is complete. Generated unchecked; `/speckit-implement` reads but never changes these markers.

## Requirement Completeness

- [x] CHK001 - Are all metadata fields that make a strategy "complete" enumerated with a concrete rule each (id, name, version, category, roles, description, provenance, parameters)? [Completeness, Spec §FR-001]
- [x] CHK002 - Are all user-facing paths that must reach a strategy by id listed, including those covered by existing tests (MCP) rather than new ones? [Completeness, Spec §US2, Assumptions]
- [x] CHK003 - Is the content of the generated integration report specified section by section? [Completeness, Spec §FR-007]
- [x] CHK004 - Are genre-profile reference requirements defined for both existence and role compatibility? [Completeness, Spec §FR-006]

## Requirement Clarity

- [x] CHK005 - Is "distinct" for the >= 250 target defined unambiguously and distinguished from MG-253 semantic diversity? [Clarity, Spec §Clarifications]
- [x] CHK006 - Is the category vocabulary a closed, enumerated list with a stated change procedure? [Clarity, Spec §Clarifications]
- [x] CHK007 - Are the CLI output formats and exit codes for describe and strategy selection specified exactly? [Clarity, Spec §FR-005, contracts]
- [x] CHK008 - Is "valid output" on the fixture (span, register, velocity) stated with exact bounds? [Clarity, Spec §FR-002]

## Requirement Consistency

- [x] CHK009 - Is the id pattern in the integration rules consistent with the pattern the MCP tool schemas impose? [Consistency, Spec §FR-001]
- [x] CHK010 - Are the >= 250 target here and the existing >= 100 catalog test consistent (stricter target added, older one preserved)? [Consistency, Spec §Baseline]
- [x] CHK011 - Does the "no strategy added or removed" constraint agree with the "fix integration gaps" requirement? [Consistency, Spec §FR-008]

## Acceptance Criteria Quality

- [x] CHK012 - Can the count target failure be demonstrated with a negative fixture whose expected outcome is stated? [Measurability, Spec §US1-AC2]
- [x] CHK013 - Are the time bounds for the check measurable per build configuration? [Measurability, Spec §SC-005]
- [x] CHK014 - Is "report fresh" defined so that line-ending differences do not cause false failures? [Measurability, Spec §US3]

## Scenario & Edge Case Coverage

- [x] CHK015 - Are error paths for unknown id, unknown role and malformed `ROLE=ID` items all specified? [Coverage, Spec §US2-AC3]
- [x] CHK016 - Are disabled strategies' expected behaviour on each path specified? [Edge Case, Spec §Edge Cases]
- [x] CHK017 - Is behaviour specified for a strategy that produces no notes in the short MGL compile window? [Edge Case, Gap]
- [x] CHK018 - Is a requirement stated for detecting non-determinism (two runs differ)? [Coverage, Spec §FR-002, §FR-010]

## Non-Functional, Dependencies & Regression

- [x] CHK019 - Is the Qt-free / every-preset requirement stated together with the module-direction constraint (generators must not depend on mgl)? [Dependency, Spec §FR-009, Plan §Constitution]
- [x] CHK020 - Are offline-default and no-network requirements explicit for the check and the CLI additions? [Non-Functional, Gap]
- [x] CHK021 - Is preservation of the 118 baseline and all committed fixture hashes stated, with the explicit version-bump procedure for an unavoidable change? [Regression, Spec §FR-008]
- [x] CHK022 - Are the regression suites to rerun (catalog, baseline, cli, mcp) and the evidence log location specified? [Traceability, Plan §Technical Context]
- [x] CHK023 - Is it stated that no new research sources or claims are introduced and provenance is checked rather than asserted? [Assumption, research.md]
- [x] CHK024 - Are lock invariants confirmed out of scope (no score mutation beyond normal compose) or otherwise addressed? [Coverage, Gap]

## Notes

- Lead review pending. The agent does not tick these items.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; spot-checked the integration validator and CLI reachability for all 292 strategies, the enforced >= 250 target, seed policies declared with reasons (independent and limited strategies verified), the near-duplicate threshold with closest pairs reported, and the disclosed threshold history.
