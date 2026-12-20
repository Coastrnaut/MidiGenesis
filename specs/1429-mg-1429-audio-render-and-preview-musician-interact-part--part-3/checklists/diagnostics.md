# Diagnostics and Path Spelling Checklist: SoundFont under a non-ASCII path

**Purpose**: Requirements-quality review of the path-spelling and failure-diagnostic requirements of MG-1429 (reviewer: PR review)
**Created**: 2026-12-20
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer judged the requirement quality satisfied; it does not mean implementation is complete. `/speckit-implement` reads
these markers but does not change them.

## Requirement Completeness

- [ ] CHK001 - Is the full ordered list of path spellings tried defined, per platform? [Completeness, Spec §FR-002]
- [ ] CHK002 - Is it specified which spelling the renderer receives after a successful probe? [Completeness, Spec §FR-003]
- [ ] CHK003 - Are all four outcome codes (ok, missing, load_failed, path_encoding) and their conditions listed? [Completeness, Spec §FR-004, §FR-005]
- [ ] CHK004 - Is the musician-facing content of the encoding message (cause and remedy) specified? [Completeness, Spec §FR-004]

## Requirement Clarity

- [ ] CHK005 - Is "lossless spelling" defined precisely enough to exclude best-fit character substitution? [Clarity, Spec §FR-002]
- [ ] CHK006 - Is "non-ASCII path" defined (any character outside 7-bit ASCII anywhere in the path)? [Clarity, Spec §FR-002]
- [ ] CHK007 - Is the condition for `soundfont.path_encoding` unambiguous about prior checks (exists, header, fingerprint, approval)? [Clarity, Spec §FR-004]

## Requirement Consistency

- [ ] CHK008 - Are the Clarifications (message names file and first non-ASCII character) consistent with User Story 2 scenario 1 and FR-004? [Consistency]
- [ ] CHK009 - Is FR-006 (check order unchanged) consistent with probing extra spellings only after approval? [Consistency, Spec §FR-006]

## Acceptance Criteria Quality

- [ ] CHK010 - Do SC-001 and SC-002 name the test and give countable pass conditions (0 false encoding messages)? [Measurability, Spec §SC-001, §SC-002]
- [ ] CHK011 - Do the failure fixtures cover both AC-2 failure modes: a generic message in the encoding case and an unconditional encoding message? [Coverage, Spec §SC-002]

## Scenario and Edge Case Coverage

- [ ] CHK012 - Are Linux and macOS behaviours specified, not only Windows? [Coverage, Spec §Edge Cases]
- [ ] CHK013 - Is the case of disabled 8.3 names and of characters outside the code page addressed? [Edge Case, Spec §Edge Cases]
- [ ] CHK014 - Is the oscillator-selected case stated as unaffected (nothing probed)? [Edge Case, Spec §Edge Cases]

## Non-Functional: Privacy, Offline, Dependencies

- [ ] CHK015 - Is it specified where the diagnostic text goes and that it is never sent off the machine? [Privacy, Spec §Clarifications]
- [ ] CHK016 - Is "nothing downloaded, no new library or asset" stated as a requirement? [Offline, Spec §FR-007]
- [ ] CHK017 - Is the fallback stated as announced, never silent? [Consistency with constitution III, Spec §FR-004]

## Dependencies and Assumptions

- [ ] CHK018 - Is the assumption about which synthesizer builds open UTF-8 paths documented with its consequence? [Assumption, Spec §Assumptions]
- [ ] CHK019 - Are the test fixtures (substitute library, mock mode) documented as substitute evidence, with no claim of real playback? [Assumption, Spec §Assumptions]
- [ ] CHK020 - Is the ownership boundary (no renderer/export changes) documented? [Dependency, Spec §Assumptions]
