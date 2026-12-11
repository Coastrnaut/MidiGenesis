# Review Checklist: Readability audit of scripts/experiments (RP-226)

**Purpose**: Unit tests for the requirements text (file coverage, line references, proposed change and equivalence test per finding, retention rules, plain English, no edits)
**Created**: 2026-12-10
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement text meets the item. Evaluated by the research agent at the research
lead's request (autonomous run); fixes made to the spec are marked (fixed).

## Requirement Completeness

- [x] CHK001 Is the file set defined exactly (tracked `.py` files under `scripts/experiments/` at a named commit)? [Completeness, Spec §FR-001, §Clarifications]
- [x] CHK002 Are the four finding kinds (regex site, long function, branchy function, hidden logic) each defined with a threshold or list? [Completeness, Spec §Terms]
- [x] CHK003 Is a row required for files with no findings so coverage is total? [Completeness, Spec §Clarifications, §SC-001]
- [x] CHK004 Is the scan method required to be written down so the audit can be repeated? [Gap, Spec §FR-010] (fixed)

## Requirement Clarity

- [x] CHK005 Is "line refs" made concrete (line numbers per site or function)? [Clarity, Spec §FR-002]
- [x] CHK006 Is "proposed change" bounded to named kinds (existing command, new command, deletion, plain-string rewrite)? [Clarity, Spec §US2, §FR-004]
- [x] CHK007 Are the equivalence test kinds defined, each with its pass condition? [Clarity, Spec §Clarifications, §FR-009]
- [x] CHK008 Is "no importer" (dead code) defined so it can be checked by a fixed-string search? [Ambiguity, Spec §Edge Cases] (fixed)

## Consistency

- [x] CHK009 Are retention rules sourced from named files and consistent with CLAUDE.md's Python exceptions? [Consistency, Spec §FR-005, §Assumptions]
- [x] CHK010 Is the equivalence standard consistent with B14 / MG-1170's acceptance (byte-identical on dev, synthetic and planted inputs)? [Consistency, Spec §Input, §Clarifications]

## Scenario and Edge Coverage

- [x] CHK011 Are owner-kept Python files (stats oracle, theory reference, citations) covered without proposing a C++ move against the owner's rule? [Edge Case, Spec §Edge Cases]
- [x] CHK012 Is the byte-identical pin case (corpus.py, E48) covered? [Edge Case, Spec §Edge Cases]

## Safety and Plain English

- [x] CHK013 Is it stated that research edits nothing under `scripts/`, `tools/`, `src/`, `tests/`? [Coverage, Spec §FR-007, §SC-004]
- [x] CHK014 Is the plain-English rule measurable (0 regex patterns reproduced)? [Measurability, Spec §FR-006, §SC-003]
- [x] CHK015 Is the hand-off path and form (one note, ordered packets, via the research lead) specified? [Completeness, Spec §US2, §FR-008]

## Notes

- 15/15 ticked after two spec fixes: FR-010 (scan method written in words) and the "no importer" definition.
