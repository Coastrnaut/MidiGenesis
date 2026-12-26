# Data-Loss Checklist: album export keeps changed files (MG-4478)

**Purpose**: Review that the requirements stop an edited album file from being overwritten silently, before analyze.
**Created**: 2026-12-25
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer (the build agent, at the lead's request) found the requirement written well enough;
it does not mean the code is done.

## Requirement Clarity

- [x] CHK001 Is "changed" defined by content (SHA-256 against the last manifest), never by name alone? [Clarity, Spec §FR-001, Clarifications]
- [x] CHK002 Are an unlisted file, a missing or unreadable manifest and a non-plain file (link) all defined as changed? [Completeness, Spec §FR-001, §Story 1 scenario 3, §Edge Cases]
- [x] CHK003 Is `album.export.manifest.json` itself explicitly left out of the comparison? [Clarity, Spec §FR-001, Clarifications]

## Scope

- [x] CHK004 Is `--replace-changed` limited to exactly the named changed files, with names that are not changed or not written ignored? [Clarity, Spec §FR-003, §Edge Cases]
- [x] CHK005 Are files the export does not write (mix.wav, a DAW project) stated as neither read, named nor changed? [Completeness, Spec §FR-004, §Story 2 scenario 2]
- [x] CHK006 Is the case without `--overwrite` stated as unchanged? [Consistency, Spec §Edge Cases, contract]
- [x] CHK007 Are the JSON parameter (`replace_changed`) and the window panel's behaviour stated? [Completeness, Clarifications, contract]

## Refusal

- [x] CHK008 Does the refusal state its code, exit code and that nothing is written, a dry run included? [Completeness, Spec §FR-002, §Edge Cases]
- [x] CHK009 Is the refusal text marked as owner wording, for one name and for several (singular and plural forms)? [Clarity, Spec §Story 1, §FR-002, contract]
- [x] CHK010 Is the naming order and limit defined (sorted, three, then "and <N> more")? [Clarity, Spec §FR-002]

## Consistency and acceptance

- [x] CHK011 Do the spec and the contract give the same cases, texts, parameter and tests? [Consistency, contract]
- [x] CHK012 Does each planted test name the plant that turns it red (name-only comparison, option ignored)? [Measurability, Spec §FR-006, §SC-003]
- [x] CHK013 Is the shared comparison rule named so the album commands cannot drift apart? [Consistency, Spec §FR-005]
- [x] CHK014 Are the success criteria measurable (0 changed files lost unnamed; unchanged re-export same output and exit)? [Measurability, Spec §SC-001, §SC-002]

## Notes

- Review fixes: FR-002 now names the dry run and the plural owner wording ("were kept", "Name them"); the contract splits the one-file and several-file rows.
