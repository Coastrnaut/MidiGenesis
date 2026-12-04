# Build Requirements Quality Checklist: MIDI fidelity (MG-830, R6-254)

**Purpose**: Unit tests for the requirements of MG-830 (domain set: build) before tasks and implementation
**Created**: 2026-12-04
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer judged the requirement-quality criterion met (audience: autonomous feature agent and the lead at merge; depth: merge gate; scope: this feature, out of scope per preamble P2). It does not mean the implementation is done.

## Completeness

- [ ] CHK001 Does every user story (sections, keys, export report) have Given/When/Then acceptance scenarios, negative cases included? [Completeness, Spec §User Scenarios]
- [ ] CHK002 Is every marker outcome (kept, misaligned, empty, same-bar other text, same-bar same text, at/after end, no marker) specified? [Completeness, Spec §FR-001..FR-003, Edge Cases]
- [ ] CHK003 Is every key-signature outcome (tick 0 on any track, later key, conflict on one tick, conflict on one bar, off-bar, malformed, mg:key agree/disagree, no key) specified? [Completeness, Spec §FR-004..FR-008]
- [ ] CHK004 Are all seven export surfaces (5 CLI paths, 2 MCP tools) named, each with where its report goes (stderr, JSON result, MCP result field)? [Completeness, Spec §FR-009..FR-012]
- [ ] CHK005 Is the behaviour for an empty report (nothing changed) specified for both CLI and MCP outputs? [Completeness, Spec §FR-010, FR-011, US3 scenario 4]
- [ ] CHK006 Is the behaviour of refused or failed exports with respect to the report specified? [Completeness, Spec §US3 scenario 6]

## Clarity

- [ ] CHK007 Are the success criteria measurable (counts of sections kept, keys kept or reported, paths reporting, bytes unchanged)? [Clarity, Spec §SC-001..SC-005]
- [ ] CHK008 Is "the same export report the legacy bundle prints" defined line by line (prefixes, order, header, counts)? [Clarity, Spec §FR-010, contracts/export-report.md]
- [ ] CHK009 Is "the RP-178 overlap fixture" defined concretely (content, key, seed, expected counts), for both the CLI and the MCP/core tests? [Clarity, Spec §Assumptions, Plan §F]
- [ ] CHK010 Are "song end", "next bar line" and section length on import defined without undefined terms? [Clarity, Spec §FR-001..FR-002, Plan §A]
- [ ] CHK011 Is the tie-break rule for conflicting keys stated unambiguously (lowest track for one tick, later tick for one bar)? [Clarity, Spec §FR-005]

## Consistency

- [ ] CHK012 Do the requirements agree with Clarification Q2 (no bytes change for files without markers, key changes or rewrites)? [Consistency, Spec §Clarifications, FR-013]
- [ ] CHK013 Does the spec agree with Clarification Q1 (extends MG-648, no reopen; bundle output unchanged)? [Consistency, Spec §Context, Assumptions]
- [ ] CHK014 Do the spec scenarios, success criteria and plan agree on which paths use the fixture song and how `generate --out` is compared? [Consistency, Spec §US3, SC-003, Plan §F]
- [ ] CHK015 Do plan Assumptions (off-bar move rule, section type rule, default seed) agree with the spec edge cases and FRs? [Consistency, Plan §Assumptions]

## Error and exit-code semantics

- [ ] CHK016 Is it stated that no new exit code is introduced and that a report never changes an export's exit code? [Spec §FR-014]
- [ ] CHK017 Are all new diagnostic codes named, with the track and tick they carry? [Spec §FR-002..FR-007, data-model.md]

## Traceability

- [ ] CHK018 Does every acceptance scenario map to one of the four named tests? [Traceability, Spec §US1..US3 Independent Test, Plan §F]
- [ ] CHK019 Is the evidence file named (path under .autonomy/evidence/MG-830/) with command, exit code, log sha256 and revision? [Traceability, Plan §F]
- [ ] CHK020 Is the MCP catalogue re-pin traced to MG-830 with a reason and trailer (MG-651 rules)? [Traceability, Plan §E]

## Constraints

- [ ] CHK021 Are the Qt-free core boundary, offline default (0 USD, no provider) and privacy of report contents (no paths in MCP results, no credentials) stated? [Constraint, Spec §FR-015, Plan §Constitution Check]
- [ ] CHK022 Is the scope boundary explicit about export paths not covered (studio snapshot, pipeline, preview) and recorded as a known issue? [Constraint, Spec §Assumptions, Plan §Known issues]
