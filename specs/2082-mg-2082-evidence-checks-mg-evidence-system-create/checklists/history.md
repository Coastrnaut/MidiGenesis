# History Integrity Requirements Quality Checklist: MG-2082

**Purpose**: Unit tests for the requirements of the revision history check and its PROV export
**Created**: 2026-12-20
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer found the requirement-quality criterion met; it does not mean the code is done.

## Requirement Completeness

- [ ] CHK001 - Is the identity rule a stored revision must satisfy stated exactly (what is hashed and what it must equal)? [Completeness, Spec §FR-001]
- [ ] CHK002 - Is the ancestry walk specified to the original, with every condition an ancestor must meet? [Completeness, Spec §FR-002]
- [ ] CHK003 - Are all problem codes listed with their meaning? [Completeness, data-model]
- [ ] CHK004 - Are the PROV member names, relation keys and entity attributes all specified? [Completeness, Spec §FR-004]
- [ ] CHK005 - Are exit codes and error codes specified for both commands? [Completeness, Spec §FR-003, contracts/cli.md]

## Requirement Clarity

- [ ] CHK006 - Is it clear why the existing stored id already covers the parent's content, and what the new check adds? [Clarity, Spec §US1, research.md]
- [ ] CHK007 - Is "intact" defined (the revision and its whole ancestry pass)? [Clarity, Spec §FR-002]
- [ ] CHK008 - Is the artifact rule for non-verified revisions stated? [Clarity, Spec Edge Cases]

## Requirement Consistency

- [ ] CHK009 - Do the acceptance scenarios' expected codes match the data model's code list? [Consistency, Spec §US1, data-model]
- [ ] CHK010 - Is the scope split with MG-2083 (AC-2) and MG-1617 (workspace PROV) consistent across spec, clarifications and assumptions? [Consistency]

## Acceptance Criteria Quality

- [ ] CHK011 - Can SC-001 ("100% of single-byte body edits") be measured on the planted store? [Measurability, Spec §SC-001]
- [ ] CHK012 - Is determinism of the export measurable (byte-identical twice)? [Measurability, Spec §SC-003]
- [ ] CHK013 - Is the negative test required by the ledger ("parent hash covers only the revision id") stated as a requirement? [Acceptance Criteria, Spec §FR-006]

## Scenario and Edge Case Coverage

- [ ] CHK014 - Are empty store, unreadable file, id/file-name mismatch, cross-title parent and cycle cases addressed? [Edge Case, Spec Edge Cases]
- [ ] CHK015 - Is refusal of export for a broken or empty history specified, including that no file is written? [Exception Flow, Spec §US2]
- [ ] CHK016 - Is the title filter behaviour specified? [Coverage, Spec §US1 scenario 5]

## Non-Functional, Dependencies and Assumptions

- [ ] CHK017 - Are read-only behaviour, no network and no process start stated? [Security, Spec §FR-005]
- [ ] CHK018 - Is the dependency on the MG-3632 store format and the assumption about PROV-JSON documented? [Assumption, Spec Assumptions]
