# Saved And Readable Checklist: What is saved of a very big song can be read again

**Purpose**: Judge whether the requirements say, for everything the program writes of a big song, that it can be read again or is refused
**Created**: 2026-12-25
**Feature**: [spec.md](../spec.md)

**Note**: For an outside judge. `[x]` means that the judge finds the requirement well written, not that the code works. The author ticks nothing here.

## Requirement Completeness

- [ ] CHK001 Is every text that the program writes of a song (version, plan, wishes, project file, recovery copy, kept edit, journal state) paired with the limit of its reader? [Completeness, Spec §FR-001, §FR-003, §FR-005]
- [ ] CHK002 Are all routes that read a stored version named? [Completeness, Spec §FR-002]
- [ ] CHK003 Are all routes that write a project file covered by the refusal, the recovery copy and the kept edit included? [Coverage, Spec §FR-004]

## Requirement Clarity

- [ ] CHK004 Is the claim that no stored version can be unreadable for its number of values given with a reason that a reader can check? [Clarity, Spec §FR-001, Research]
- [ ] CHK005 Is the wording above 64 MiB specified with size, limit and what happened to the version? [Clarity, Spec §FR-006, §US3]

## Scenario And Edge Case Coverage

- [ ] CHK006 Is it specified what happens to songs that are already saved and cannot be opened today? [Coverage, Spec §US1]
- [ ] CHK007 Are a single state above 256 MiB, a damaged last state and a journal that mixes two songs each specified, and what the person is told? [Edge Case, Spec §FR-005]
- [ ] CHK008 Is it specified for every refusal that the earlier file, the song folder and the edit in the window stay as they are? [Coverage, Spec §FR-004, §FR-007]

## Non-Functional Requirements

- [ ] CHK009 Is the larger memory for files from others named, with what still limits it? [Security, Spec §Clarifications, §Edge Cases]

## Acceptance Criteria And Boundaries

- [ ] CHK010 Can each success criterion be measured without knowing the code, the unchanged bytes included? [Measurability, Spec §SC-001 to §SC-004]
- [ ] CHK011 Are the boundaries with MG-4921, MG-4924 and MG-4925 and the limits that stay stated without a contradiction? [Consistency, Spec §Assumptions]
