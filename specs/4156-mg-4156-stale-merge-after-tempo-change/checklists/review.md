# Review Checklist: A proposal can still be merged after an earlier tempo change (MG-4156)

**Purpose**: Requirements-quality review before implement (tempo rule, tempo clash, metre rule, skipped notice, doors)
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement text meets the item; it does not mean the work is done.
`/speckit-implement` reads these markers and never changes them.

## Tempo rule

- [x] CHK001 Is it stated for every position of a tempo change (first bar, inside the proposal's bars, after them) whether it may refuse a proposal? [Completeness, Spec §FR-001, Edge Cases] -> reopened: the spec texts it rests on were changed on fix/mg-4190-4156-reader-ii feaf0af515 after reader II judged them (Clarifications, US2 scenarios 4 and 5, FR-003, SC-002, edge cases, Assumptions, contract, research, plan); open for a second look -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): US1/1 (spec.md:37-38) names the first bar, inside and after; FR-001 says never; the edge cases at 110-112 repeat it.
  - met: US1 scenario 1 names first bar, inside and after; FR-001 says never; Edge Cases repeat after and inside.
- [x] CHK002 Is "tempo change" defined precisely enough to tell it from a metre change (tempo list and declared flag versus time signature)? [Clarity, Spec §Assumptions] -> reopened: the spec texts it rests on were changed on fix/mg-4190-4156-reader-ii feaf0af515 after reader II judged them (Clarifications, US2 scenarios 4 and 5, FR-003, SC-002, edge cases, Assumptions, contract, research, plan); open for a second look -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): spec.md:177-178: tempo is the full list of changes plus the declaration; metre is the time signature (spec.md:75).
  - met: Assumptions (tempo list plus declared flag, the MG-3563 comparison); US3 defines metre as the time signature.
- [x] CHK003 Is the tempo the merged song keeps stated for each case (only the song changed it, only the proposal, both)? [Completeness, Spec §FR-002, §FR-003] -> reopened: the spec texts it rests on were changed on fix/mg-4190-4156-reader-ii feaf0af515 after reader II judged them (Clarifications, US2 scenarios 4 and 5, FR-003, SC-002, edge cases, Assumptions, contract, research, plan); open for a second look -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): FR-002 (spec.md:131-132): the song's, or the proposal's when only that one changed; both: FR-003 refuses.
  - met: FR-002 (song changed: keeps it; only proposal: takes it) and FR-003 (both: refused).
- [x] CHK004 Is the change to the passed MG-2169 behaviour (tempo inside the bars) named explicitly rather than left implicit? [Consistency, Spec §Clarifications] -> reopened: the spec texts it rests on were changed on fix/mg-4190-4156-reader-ii feaf0af515 after reader II judged them (Clarifications, US2 scenarios 4 and 5, FR-003, SC-002, edge cases, Assumptions, contract, research, plan); open for a second look -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): spec.md:16 and 111-112 say that the MG-2169 test line changes from a refusal to a merge.
  - met: Clarifications Q1 and the Edge Cases line name the MG-2169 test line that changes.

## Tempo clash

- [x] CHK005 Is "asks which one counts" turned into an observable outcome on the command line (code, exit, message, what is stored)? [Measurability, Spec §FR-003] -> reopened: the spec texts it rests on were changed on fix/mg-4190-4156-reader-ii feaf0af515 after reader II judged them (Clarifications, US2 scenarios 4 and 5, FR-003, SC-002, edge cases, Assumptions, contract, research, plan); open for a second look -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): FR-003 spec.md:133-138: code, exit 7, content of the message, nothing stored, refusal recorded.
  - met: FR-003 gives code ws.merge.conflicts, exit 7, the message content, nothing stored, refusal recorded.
- [x] CHK006 Is the wording of both tempos in the message specified (unit, rounding, several tempo changes)? [Clarity, Spec §Clarifications] (reader II, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: tick no longer right, as R06) -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): spec.md:18 and 134-137: unit, fewest decimals up to 6, eight later changes and the rest counted, first difference named; contracts/stale-tempo.md:10-12 agrees.
  - met: Clarifications Q3 and FR-003 (bpm with the fewest decimals, up to 6, that give the stored tempo again when typed in; every later change with its place).
  - repaired on feaf0af515 (builder: "Clarifications Q3 and FR-003, bpm with the fewest decimals, up to 6, that give the stored tempo again when typed in; every later change with its place"); open until a reader judges it.
- [x] CHK007 Is the same-value case (both changed the tempo to the same value) defined? [Edge Case, Spec §US2 scenario 2] -> reopened: the spec texts it rests on were changed on fix/mg-4190-4156-reader-ii feaf0af515 after reader II judged them (Clarifications, US2 scenarios 4 and 5, FR-003, SC-002, edge cases, Assumptions, contract, research, plan); open for a second look -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): US2/2 (spec.md:61-62) and the edge case at 117-118.
  - met: US2 scenario 2 (same value: merged) and FR-003 "to different values".

## Metre rule

- [x] CHK008 Is it required that a metre change still refuses and that the message names the metre, not the tempo, when both changed? [Completeness, Spec §FR-004]
  - met: FR-004 and US3 scenario 2.

## Skipped notice

- [x] CHK009 Are the exact conditions for `skipped` given, and is the case without a moved head kept as today? [Clarity, Spec §FR-006, §US4]
  - met: FR-006 (no --merge-stale and the head moved since the proposal) and US4 scenario 2 (unmoved: nothing, as today).
- [x] CHK010 Is the choice "say" over "check" for AC-4 recorded with its reason? [Assumption, Spec §Assumptions] -> reopened: the spec texts it rests on were changed on fix/mg-4190-4156-reader-ii feaf0af515 after reader II judged them (Clarifications, US2 scenarios 4 and 5, FR-003, SC-002, edge cases, Assumptions, contract, research, plan); open for a second look -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): spec.md:171-174: running the check on every accept would refuse accepts that MG-2169 allows by design.
  - met: Assumptions first bullet (MG-2169 design allows that accept; say instead of check).

## Doors and scope

- [x] CHK011 Are all ways to reach the rule named (accept with the option, the proposals check, accept with the head id), and is it stated which ways are out of scope (MCP promote, studio window, MG-1238 scoped proposals)? [Coverage, Spec §FR-005, §Assumptions, Plan §Doors] -> reopened: the spec texts it rests on were changed on fix/mg-4190-4156-reader-ii feaf0af515 after reader II judged them (Clarifications, US2 scenarios 4 and 5, FR-003, SC-002, edge cases, Assumptions, contract, research, plan); open for a second look -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): Accept with the option and the check FR-005, accept with the head FR-006; out of scope: MCP promote and the studio window spec.md:173-174, scoped proposals 121-122; plan.md:83-89 lists the three doors.
  - met: FR-005 (proposals check), FR-006 (accept with head id), Assumptions (MCP song.promote, studio window out), Edge Cases (MG-1238 unchanged), plan Doors table.
- [x] CHK012 Do the success criteria name a planted fault that today's rule would fail? [Measurability, Spec §SC-001]
  - met: SC-001 plants today's rule back and expects the first two positions refused.
- [x] CHK013 Is the dry run's behaviour for every new outcome stated? [Edge Case, Spec §Edge Cases] -> reopened: the spec texts it rests on were changed on fix/mg-4190-4156-reader-ii feaf0af515 after reader II judged them (Clarifications, US2 scenarios 4 and 5, FR-003, SC-002, edge cases, Assumptions, contract, research, plan); open for a second look -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): spec.md:116: a dry run reports the same as the real accept for every outcome and stores nothing, refusals included.
  - met: Edge Cases dry-run line (same report, nothing stored, refusals not recorded) covers passed, conflict, stale and skipped.

## Notes

- Items are judged one by one below after generation.
