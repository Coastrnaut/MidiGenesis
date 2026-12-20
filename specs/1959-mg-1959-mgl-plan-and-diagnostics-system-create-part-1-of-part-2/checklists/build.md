# Build Checklist: MGL STYLE and the brief genre check (MG-1959)

**Purpose**: Review the requirements quality of the STYLE grammar contract, the brief matching rule, the diagnostics and
the versioning record before implementation
**Created**: 2026-12-19
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement text satisfactory; it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 Is the accepted STYLE word defined (characters, length, case) and the error for any other word named? [Completeness, Spec §FR-001]
- [x] CHK002 Is every reader that must carry STYLE listed (text, JSON, format order, schema, grammar export, coverage, compile metadata)? [Completeness, Spec §FR-002]
- [x] CHK003 Are all outcomes of `validate --brief` defined, including an unreadable brief, a brief without genre and a plan without GENRE or STYLE? [Completeness, Spec §FR-004, §FR-005, Edge Cases]
- [x] CHK004 Are the revision bumps, the frozen grammar copy and the corpus document required? [Completeness, Spec §FR-006]

## Requirement Clarity

- [x] CHK005 Is the matching rule stated precisely (whole text or one word, lower case, separators named)? [Clarity, Spec §Edge Cases]
- [x] CHK006 Is the preset case clear (GENRE equals the preset id; STYLE compared with the preset id and the brief text)? [Clarity, Spec §Clarifications]
- [x] CHK007 Are the exit codes stated for each refusal (5 for mismatches and bad style, 3 for an unreadable brief)? [Clarity, Spec §FR-004, Edge Cases]

## Requirement Consistency

- [x] CHK008 Do the spec, plan and contract name the same five diagnostic codes? [Consistency, Spec §FR-001, §FR-004, §FR-005]
- [x] CHK009 Is "STYLE changes no note" consistent between FR-002 and SC-003? [Consistency]
- [x] CHK010 Is the scope of `--brief` (validate only, not compile, MCP or studio) consistent between Clarifications and Assumptions? [Consistency]

## Acceptance Criteria Quality

- [x] CHK011 Does each success criterion name an observable outcome (code, exit or metadata) and the test that shows it? [Measurability, Spec §SC-001..004]
- [x] CHK012 Is the R-IDEA-43939 example (lofi passes, metal refused) captured as a criterion? [Traceability, Spec §SC-002]

## Scenario and Edge Case Coverage

- [x] CHK013 Are plans without STYLE required to behave exactly as before? [Coverage, Spec §SC-004]
- [x] CHK014 Is a duplicate STYLE statement covered? [Edge Case, Spec §FR-001]
- [x] CHK015 Is placement of brief diagnostics in `--json` and `--lint` output defined? [Coverage, Spec §Clarifications]

## Dependencies and Assumptions

- [x] CHK016 Is the dependence on the `analyze --brief` genre reader stated, so both commands read a brief the same way? [Dependency, Spec §FR-003]
- [x] CHK017 Is the no-vocabulary assumption for STYLE recorded as a reversible decision? [Assumption, Spec §Assumptions]

## Notes

- `/speckit-implement` reads these markers; it does not change them.
