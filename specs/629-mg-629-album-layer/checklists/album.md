# Album Layer Requirements Checklist: Album layer (MG-629)

**Purpose**: Requirements-quality review of the album layer (round-trip, sequencing, arc check, export, workspace
invariants, human control, privacy, evidence)
**Created**: 2026-12-03
**Feature**: [spec.md](../spec.md)

**Ownership**: Reviewer-owned. `[x]` means the reviewer judged the requirements-quality criterion satisfied; it does
not mean the implementation is complete. Generated unchecked for the lead.

## Requirement Completeness

- [ ] CHK001 - Are all bible parts (motifs, harmonic signature, palette, tempo band, key set) specified with bounds and formats? [Completeness, Spec §FR-001, data-model.md]
- [ ] CHK002 - Is the content of the export manifest fully enumerated (album, order, slots, readings, check, file hashes)? [Completeness, Spec §FR-011]
- [ ] CHK003 - Are the readings that make up "energy" and their combination formula fully defined, including missing-plan handling? [Completeness, Spec §FR-007, Edge Cases]
- [ ] CHK004 - Are all arc template rules listed with their applicability for 1-, 2- and 3+-track albums? [Completeness, Spec §FR-008, Edge Cases]
- [ ] CHK005 - Is the album history content (author, reason, hash, time) specified? [Completeness, Spec §FR-006]

## Requirement Clarity

- [ ] CHK006 - Is "mid-album" defined unambiguously for even track counts? [Clarity, Spec §Clarifications]
- [ ] CHK007 - Is the margin's unit, default, allowed range and the rules it applies to stated? [Clarity, Spec §Clarifications]
- [ ] CHK008 - Is the sequencing tie-break order (violations, key flow, input order) stated precisely enough to give one answer? [Clarity, Spec §FR-009]
- [ ] CHK009 - Is "key flow distance" defined for minor and modal keys? [Clarity, research.md R4]
- [ ] CHK010 - Are export file names (position, slug rule, fallback) specified? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [ ] CHK011 - Are the opener rule and the interior tempo-peak rule consistent now that a margin exists (the P0 conflict)? [Consistency, Spec §FR-008, Context]
- [ ] CHK012 - Is "sequencing is a preview" consistent between FR-010, User Story 2 and the CLI contract? [Consistency, Spec §FR-010, contracts/album-cli.md]
- [ ] CHK013 - Do track tempo/key band findings consistently count as findings rather than schema errors in spec, data model and check? [Consistency, Spec §Edge Cases]

## Acceptance Criteria Quality

- [ ] CHK014 - Is the round-trip criterion measurable as byte equality of canonical forms after reopen? [Measurability, Spec §SC-001]
- [ ] CHK015 - Is determinism measurable over all 24 input orders of the 4-track fixture? [Measurability, Spec §SC-002]
- [ ] CHK016 - Is the expected sequenced order of the fixture stated as an oracle independent of the implementation? [Acceptance Criteria, quickstart.md, research.md R6]

## Workspace, revision and lock invariants

- [ ] CHK017 - Is every album mutation required to pass through the workspace service write transaction with stale refusal? [Coverage, Spec §FR-004]
- [ ] CHK018 - Is atomicity of "track song version + album revision" specified, including what may remain after failure (branch record)? [Coverage, Spec §FR-005, Gap]
- [ ] CHK019 - Are read-only workspaces and the project lock covered for album writes? [Coverage, Spec §FR-004, contracts/album-cli.md]
- [ ] CHK020 - Is it specified that existing song versions, locks and branches are never modified by album changes? [Consistency, Spec §FR-013]

## Human control, privacy, network

- [ ] CHK021 - Is it specified that assistant callers cannot change the album and that export is never automatic? [Coverage, Spec §Clarifications, §FR-011]
- [ ] CHK022 - Are album records required to exclude credentials, prompts, transcripts and personal paths? [Coverage, Spec §NFR-002]
- [ ] CHK023 - Is "no network" stated for every album path including export? [Coverage, Spec §NFR-001]
- [ ] CHK024 - Is the export location restricted (outside the workspace, explicit overwrite)? [Coverage, Spec §FR-011]

## Edge cases and failure

- [ ] CHK025 - Are corrupted or tampered album revisions in storage addressed (detection and error)? [Edge Case, Gap]
- [ ] CHK026 - Are partial export failures (disk full mid-write) required to leave no partial folder? [Edge Case, plan.md Design]
- [ ] CHK027 - Are limits (16 tracks, 12 KiB canonical album, 8 motifs) and their refusal codes specified? [Edge Case, data-model.md]

## Non-functional, accessibility, evidence

- [ ] CHK028 - Is the sequencing performance target quantified? [Clarity, Spec §NFR-003]
- [ ] CHK029 - Are keyboard/screen-reader needs addressed for the album surface (CLI text/JSON; no new UI)? [Coverage, Spec §NFR-004]
- [ ] CHK030 - Is prior regression coverage (existing workspace, CLI and fixture tests unchanged) required? [Coverage, Spec §FR-013]
- [ ] CHK031 - Is the evidence required (red-phase log, targeted test logs, core-only build) named? [Traceability, plan.md Constitution Check]
- [ ] CHK032 - Is it stated that readings and the arc check are guards, not quality judgements or listening results? [Clarity, plan.md VI]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
