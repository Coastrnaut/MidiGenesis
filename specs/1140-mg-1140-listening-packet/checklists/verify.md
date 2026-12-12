# Requirements Quality Checklist: Listening packet per b5 Rev 3 (MG-1140)

**Purpose**: Unit tests for the requirements text of MG-1140 (draw and oracle agreement, loudness, excerpt and O8
details, blinding and leak scan, provenance, refusals, unblind)
**Created**: 2026-12-10
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirements-quality criterion met; it does not mean the code exists.

## Requirement Completeness

- [x] CHK001 - Are both random streams, their seeds and every call they make specified in a fixed order? [Completeness, Spec §FR-006, §FR-007]
- [x] CHK002 - Are the exact bytes of `selection_sha256` and `mapping_sha256` defined, so an independent script can reproduce them? [Completeness, Spec §FR-008]
- [x] CHK003 - Is the packet id (`packet_id` on the sheet and in unblind) defined? [Gap, Spec §FR-017, §FR-022]
- [x] CHK004 - Are all BS.1770-5 steps (filters, blocks, both gates, offset, decoded input) and constants stated? [Completeness, Spec §FR-012]
- [x] CHK005 - Are all five O8 details (fade-in, LUFS per excerpt, section at start, time stamp per item, pause) each tied to a requirement? [Completeness, Spec §FR-010, §FR-012, §FR-014, §FR-016, §FR-017]
- [x] CHK006 - Is the content of `provenance.json` (label, branch, commit, bin-manifest sha256) fully listed? [Completeness, Spec §FR-018]
- [x] CHK007 - Are requirements defined for a render failure part-way through the packet (no partial listener folder)? [Gap, Exception Flow]
- [x] CHK008 - Is the WAV modification-time rule defined well enough to coexist with byte-identical determinism? [Gap, Spec §FR-015, §FR-025]

## Requirement Clarity

- [x] CHK009 - Is "the first bar line at or after 30%" defined with L, the tempo map and the < 60 s rule? [Clarity, Spec §FR-009]
- [x] CHK010 - Are the fade lengths given in frames, not only in milliseconds? [Clarity, Spec §FR-010]
- [x] CHK011 - Is "silent" quantified (dBFS threshold) and is the no-notes case distinct? [Clarity, Spec §FR-010]
- [x] CHK012 - Is the pair flag threshold stated as strict (> 1.0 LU) with the undefined-side rule? [Clarity, Spec §FR-013]
- [x] CHK013 - Is the leak-scan target list explicit, including the 4-character scannability limit? [Clarity, Spec §FR-021]

## Requirement Consistency

- [x] CHK014 - Is the render path consistent everywhere (MG-294 FluidSynth, MG-284 oscillator; no other renderer)? [Consistency, Spec §FR-011, Assumptions]
- [x] CHK015 - Do the provenance rules (build strings outside the listener folder) agree with the README rule and the leak scan? [Consistency, Spec §FR-016, §FR-018, §FR-021, Clarifications]
- [x] CHK016 - Do the refusal codes in the user stories match the FR and contract names? [Consistency, Spec §US2, §US4, §FR-002, contracts/]
- [x] CHK017 - Is the relation to MG-1045's `kit packet` stated without contradiction (unchanged, not extended)? [Consistency, Clarifications, Assumptions]

## Acceptance Criteria Quality

- [x] CHK018 - Is oracle agreement measurable (named digests, number of planted sets, a collision case)? [Measurability, Spec §SC-001]
- [x] CHK019 - Is the 0.1 LU tolerance tied to named reference signals? [Measurability, Spec §SC-002]
- [x] CHK020 - Is the leak-scan acceptance measurable (0 hits on a clean packet, each planted leak caught)? [Measurability, Spec §SC-003]

## Scenario and Edge Case Coverage

- [x] CHK021 - Are empty part A, a small pool, duplicate sha256 values and a brief with more than two rows covered? [Coverage, Edge Cases]
- [x] CHK022 - Are holdout paths, key-inside variants and existing outputs refused before any read or write? [Coverage, Spec §FR-002]
- [x] CHK023 - Are unblind exception flows (changed sheet, changed limitation, wrong packet id, non-owner sheet) covered? [Coverage, Spec §FR-022]
- [x] CHK024 - Is the oscillator route's labelling (whole packet only, recorded) specified? [Coverage, Spec §FR-011]

## Non-Functional, Dependencies and Assumptions

- [x] CHK025 - Are offline, Qt-free, 0 USD, no-telemetry and local-only sheet handling stated? [Non-Functional, Spec §FR-024, §FR-025]
- [x] CHK026 - Is the oracle's independence preserved (no Python in CTest; values pinned with commit and script hash)? [Dependency, Clarifications, Assumptions]
- [x] CHK027 - Are the source-register additions (S883 upgrade, libebur128 entry) and the unverified 15 ms length recorded? [Assumption, Assumptions]

## Notes

- `/speckit-implement` reads checklist state but does not change markers.
- Review 2026-12-10 (doc-only agent): CHK003, CHK007, CHK008, CHK024 and CHK025 failed on the first read and were
  fixed in the spec (FR-017a packet id, FR-011a staging and `listen.render_failed`, FR-015 shared mtime excluded from
  byte identity, FR-011 renderer recorded, FR-025 no telemetry and local-only sheet) and the studio-listen contract.
  The other 22 items were met as written. 27 of 27 ticked.
