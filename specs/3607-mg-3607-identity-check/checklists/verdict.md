# Verdict and Evidence Checklist: MG-3607 chart identity check

**Purpose**: Unit tests for the requirements on the verdict (decision 128), unknown handling, exit codes, determinism,
CLI/MCP parity, privacy and the amendments
**Created**: 2026-12-18 (spec set backfill under the owner's 12-17 rule)
**Feature**: [spec.md](../spec.md) · amendments [001](../amendments/001.md), [002](../amendments/002.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item satisfied, not that code is done.

## Requirement Completeness

- [x] CHK001 Are the blocking checks named exactly (attacks, denominators) and every other check stated as report-only? [Completeness, Spec decision-128 block, data-model]
- [x] CHK002 Is every check's report location defined (per lane and phrase, `report_only` with its first finding)? [Completeness, Spec decision-128 block, FR-7]
- [x] CHK003 Is the full exit-code table stated, including the holdout refusal? [Completeness, Spec FR-8, amendment 002 item 4, contracts/cli.md]
- [x] CHK004 Is the MCP tool's input, permission and output defined, with MIDI inputs stated as CLI only? [Completeness, Spec FR-10, contracts/mcp.md]

## Requirement Clarity

- [x] CHK005 Is "attack identity" defined (added, deleted, split, merged, substituted, moved to another lane; pairing in onset order)? [Clarity, Spec decision-128 block, FR-3]
- [x] CHK006 Is "denominators" defined (same known metric ids and count, lost and gained ids reported, `unknown` when unmeasurable)? [Clarity, Spec decision-128 block]
- [x] CHK007 Is the reading of "fails" for non-blocking checks stated ("reports a failure")? [Clarity, Spec decision-128 block, amendment 002]
- [x] CHK008 Is the 15 ms nudge and the beat-slot rule defined numerically? [Clarity, Spec FR-16]

## Requirement Consistency

- [x] CHK009 Is the rules version consistent across spec, data model and code (`mgchart-identity/2`)? [Consistency, Spec FR-9, resolved by amendment 002 item 1]
- [x] CHK010 Is the number of known checks consistent (eight with denominators)? [Consistency, Spec anchors section, resolved by amendment 002 item 2]
- [x] CHK011 Does SC-9 agree with amendment 001's T007 reading (report, verdict pass; 103-s003 negative control)? [Consistency, Spec SC-9, resolved by amendment 002 item 3]
- [x] CHK012 Do the CLI and MCP contracts promise the same object for the same chart texts? [Consistency, Spec FR-10, contracts]

## Scenario and Edge Case Coverage

- [x] CHK013 Are unknown required checks, unresolved anchors and missing harmony all defined to give `unknown`, never `pass`? [Coverage, Spec FR-5, FR-15, SC-6]
- [x] CHK014 Are malformed anchors (unknown keys, duplicate phrase id) defined to stop before judging, exit 4? [Edge Case, Spec anchors section]
- [x] CHK015 Are linked phrases defined (group status is the worst member)? [Coverage, Spec FR-7, SC-4]

## Acceptance Criteria Quality

- [x] CHK016 Is determinism measurable (same inputs give identical bytes; no paths in the object)? [Measurability, Spec FR-9, SC-6]
- [x] CHK017 Is SC-13 measurable for both outcomes (report-only failure keeps exit 0; attack or metric-set change gives exit 5)? [Measurability, Spec SC-13]

## Non-Functional, Dependencies and Assumptions

- [x] CHK018 Is the privacy rule stated (Music's charts run locally, recorded by hash, never committed)? [Privacy, Spec Assumptions, amendment 001, quickstart]
- [x] CHK019 Is the read-only, offline, Qt-free constraint stated? [Non-functional, Spec FR-1, FR-11, plan Constitution Check]
- [x] CHK020 Is the open owner question (making hook checks blocking, Q2) recorded as the owner's, with no default taken? [Assumption, amendment 001, research R6]

## Notes

- Reviewed 2026-12-18 (autonomous). Three spec wording drifts were found (CHK009-CHK011); spec.md stays as gated and
  amendment 002 records the readings, so the items are ticked against spec plus amendments.
