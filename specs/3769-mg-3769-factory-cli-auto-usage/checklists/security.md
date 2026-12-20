# Security, Privacy and Requirements-Quality Checklist: Factory CLI automatic usage reader (MG-3769)

**Purpose**: Unit tests for the requirements of MG-3769 (usage guard, credentials hard rule, byte identity without the
flag, failure handling, testability)
**Created**: 2026-12-19
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer found the requirements-quality criterion met; it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 - Is the credentials rule stated as its own requirement naming the stored credentials and token files, the settings files and the folders `~/.claude` and `%APPDATA%` that are never read, copied or logged? [Completeness, Spec §FR-006]
- [x] CHK002 - Does the spec say which files this feature may write, so that any other file access is out of bounds? [Completeness, Spec §FR-006, §FR-008]
- [x] CHK003 - Are all three commands (run, rerun, interleave) named as taking the flag, and is the detached runner covered? [Completeness, Spec §FR-001, §FR-011]
- [x] CHK004 - Are both the before-send gate and the after-send settlement specified as reader readings? [Completeness, Spec §FR-001, §FR-009]
- [x] CHK005 - Is the record content per cell (usage_source, usage_before, usage_after, settled, source_documented) specified? [Completeness, Spec §FR-007]
- [x] CHK006 - Is the documentation update (usage text and docs/cli/README.md) a stated requirement? [Completeness, Spec §FR-012]

## Requirement Clarity

- [x] CHK007 - Is "reader failure" enumerated (no start, timeout, non-zero exit, missing or out-of-range figures, unwritable log) rather than left general? [Clarity, Spec §FR-004]
- [x] CHK008 - Is "the same isolated child environment" defined by reference to what the factory route's sends receive (allow-listed, isolation variables, test settings, no credential variable)? [Clarity, Spec §FR-005]
- [x] CHK009 - Are the limit values stated precisely (weekly at or above 79%, five-hour at or above the arm's pause limit, readings older than 10 minutes stale)? [Clarity, Spec §FR-003]
- [x] CHK010 - Is "byte-identical without the flag" made concrete (no report started, no usage log written, typed reading the only source)? [Clarity, Spec §FR-002]

## Requirement Consistency

- [x] CHK011 - Is the usage_source value ("reader") consistent between the clarifications, FR-007, the data model and AC-1, and distinguished from the usage-log source name? [Consistency, Spec §Clarifications, §FR-007, §FR-008]
- [x] CHK012 - Are the exit codes and reason codes consistent between the user stories, the contract and the existing runner (4 paused, 5 stopped, 7 route unavailable)? [Consistency, Spec §User Stories 2-4, contracts/factory-auto-usage.md]
- [x] CHK013 - Is the API-key refusal consistent between the reader (`cli.usage.api_key_set` logged) and the run outcome (`factory.usage_unknown`)? [Consistency, Spec §User Story 3, §FR-005]

## Acceptance Criteria Quality

- [x] CHK014 - Does every acceptance criterion AC-1..AC-5 map to at least one measurable success criterion with a count? [Measurability, Spec §SC-001..SC-005]
- [x] CHK015 - Is the credentials test outcome objectively checkable (canary text count 0; file bytes and modification time unchanged)? [Measurability, Spec §SC-005]

## Scenario and Edge Case Coverage

- [x] CHK016 - Are failure after a send (unsettled budget) and failure before a send treated separately? [Coverage, Spec §User Story 3]
- [x] CHK017 - Are plan/dry-run, the mock route, several workers, an unwritable log and a slow reader addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK018 - Is the Qt-free program's behaviour with the flag specified (refusal, nothing sent)? [Coverage, Spec §FR-010]
- [x] CHK019 - Is the "stops before the next send" case (a send already made, then a 79% reading) covered, not only a stop before the first send? [Coverage, Spec §User Story 2]

## Non-Functional (Security, Privacy, Safety)

- [x] CHK020 - Does the spec forbid estimating or reusing figures after a failed reading? [Security, Spec §FR-004, §FR-009]
- [x] CHK021 - Are the unchanged safety rules (consent, outbound byte checks, no automatic resend, no silent fallback or switch, never `--bare`) restated as unchanged? [Safety, Spec §FR-003, §FR-005]
- [x] CHK022 - Does the spec keep the report text and variable values out of every log? [Privacy, Spec §FR-008]
- [x] CHK023 - Is the test-only planted-report passthrough limited to the fake program? [Security, Spec §Clarifications, §Assumptions]

## Dependencies and Assumptions

- [x] CHK024 - Are the predecessors (MG-3662, MG-3768) and the divergence note stated? [Dependency, Spec header]
- [x] CHK025 - Is the assumption about the usage report's two lines and its 90-second limit documented? [Assumption, Spec §Assumptions]
- [x] CHK026 - Are tests restricted to synthetic inputs with the fake program (no real Claude Code, no network, no spend)? [Assumption, Spec §Assumptions]

## Scope addition (owner decision 322)

- [x] CHK027 - Is the weekly-only report case specified with its record form (five_hour_percent null, five_hour_reported false) and with which guard still applies (79% weekly stop) and which does not (five-hour pause)? [Completeness, Spec §FR-013]
- [x] CHK028 - Are the still-failing report shapes (no weekly figure, a present but malformed session line) stated, so a weekly-only plan cannot hide a broken report? [Clarity, Spec §FR-013, §FR-004]
- [x] CHK029 - Is the studio route's behaviour for reports with a session line stated as unchanged? [Consistency, Spec §FR-013]

## Notes

- Items are reviewed against spec.md, plan.md and contracts/ before `/speckit-analyze`.
