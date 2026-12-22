# Locks Checklist: kick-lock refuses to change locked notes, tracks, sections and regions

**Purpose**: Requirements quality of the refusal and of the list of functions that write a song
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means that the reviewer found the requirement well written. It says nothing about the implementation.

## Requirement Completeness

- [x] CHK001 Are all kinds of lock named for which the command refuses? [Completeness, Spec §FR-001]
  - Track, single note, chord, section, region. kick-lock moves no chord; the rule is the shared one.
- [x] CHK002 Is it specified what a refused run leaves behind, also for an output file that already exists? [Completeness, Spec §FR-002]
  - FR-002: no new file, an earlier one stays as it was, the input too.
- [x] CHK003 Are exit code, stream and wording of the refusal specified? [Completeness, Spec §FR-001, contract]
  - FR-001 (code 5, text of MG-3558); the contract shows the line on stderr.
- [x] CHK004 Is it specified what counts as a function that writes a song? [Completeness, Spec §Clarifications]
  - Third clarification.

## Requirement Clarity

- [x] CHK005 Is it clear whether free notes still move when a locked one would? [Clarity, Spec §Clarifications]
  - First clarification: no, the run is refused.
- [x] CHK006 Are the allowed reasons for "needs no check" a closed list? [Clarity, Spec §FR-005]
  - FR-005: four reasons.
- [x] CHK007 Is "as before" defined so that it can be compared? [Measurability, Spec §FR-004, §SC-003]
  - Same bytes of file, text and JSON.

## Requirement Consistency

- [x] CHK008 Does the refusal text agree with the contract of MG-3558? [Consistency, Spec §FR-001]
  - The contract points to it instead of repeating it.
- [x] CHK009 Does the refusal with `--json` agree with the other refusals of the command? [Consistency, Spec §Edge Cases]
  - No JSON, reason on the error output.

## Scenario and Edge Case Coverage

- [x] CHK010 Is a free note that would move into locked bars addressed? [Edge Case, Spec §Edge Cases]
  - First edge case: refused.
- [x] CHK011 Are a locked drum track and a run without a move addressed? [Coverage, Spec §US1]
  - Scenarios 1.3 and 1.4.
- [x] CHK012 Are outputs that keep no locks (MIDI file, chart) addressed? [Coverage, Spec §Edge Cases]
  - The locks of the input count.
- [x] CHK013 Are stored locks that cannot be read addressed, with and without a move? [Edge Case, Spec §Edge Cases]
  - The case without a move was missing; added.
- [x] CHK014 Does the spec say when the list itself is wrong: a missing line, a line too many, a check after the write? [Coverage, Spec §FR-005]
  - FR-005 names all three.

## Acceptance Criteria Quality

- [x] CHK015 Does each acceptance point of the ledger have a success criterion or a requirement? [Traceability, Spec §SC-001 to §SC-004]
  - AC-1 = SC-001, AC-2 = SC-002, AC-3 = 1.3 and 1.4, AC-4 = SC-003, AC-5 = FR-005, FR-006, SC-004.

## Assumptions

- [x] CHK016 Is it stated why the studio and the MCP tools are not in the list? [Assumption, Spec §Assumptions]
  - They store through the song workspace with its own check.

## Notes

- `/speckit-implement` reads the state of this list and does not change it.
