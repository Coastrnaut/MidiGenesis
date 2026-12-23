# Cost and Safety Checklist: Generate > Compose keeps the person's limits and is entered in the song's cost record

**Purpose**: Judge whether the requirements on limits, the song's cost record and the notice are complete and clear
**Created**: 2026-12-23
**Feature**: [spec.md](../spec.md)

**Review Ownership**: reviewer-owned; every box stays open until a reader who did not write the spec has judged it.
**Marker Semantics**: `[x]` means the requirement is well written, not that the work is done.

## Requirement Completeness

- [x] CHK001 Are all three limits (requests, tokens, cost) and both ways (Claude, local model) named? [Completeness, Spec §FR-001] (right, C:/GIT/MidiGenesis-tmp/rechecks/round2-read-g.md reader G at ddb8b72197: "Boxes 4280 cost.md CHK001-CHK017: all right" (a verdict for the range, not per box); spec unchanged since)
- [x] CHK002 Is it specified when an entry is made, at what amount, and when it is completed? [Completeness, Spec §FR-004] (right, C:/GIT/MidiGenesis-tmp/rechecks/round2-read-g.md reader G at ddb8b72197: "Boxes 4280 cost.md CHK001-CHK017: all right" (a verdict for the range, not per box); spec unchanged since)
- [x] CHK003 Is it specified what happens when an entry cannot be written? [Completeness, Spec §FR-005] (right, C:/GIT/MidiGenesis-tmp/rechecks/round2-read-g.md reader G at ddb8b72197: "Boxes 4280 cost.md CHK001-CHK017: all right" (a verdict for the range, not per box); spec unchanged since)
- [x] CHK004 Is the behaviour without an open song workspace specified? [Completeness, Spec §Edge Cases] (right, C:/GIT/MidiGenesis-tmp/rechecks/round2-read-g.md reader G at ddb8b72197: "Boxes 4280 cost.md CHK001-CHK017: all right" (a verdict for the range, not per box); spec unchanged since)

## Requirement Clarity

- [x] CHK005 Is "session" defined, with its start and end? [Clarity, Spec §Assumptions] (right, C:/GIT/MidiGenesis-tmp/rechecks/round2-read-g.md reader G at ddb8b72197: "Boxes 4280 cost.md CHK001-CHK017: all right" (a verdict for the range, not per box); spec unchanged since)
- [x] CHK006 Is it clear which earlier requests a limit counts? [Clarity, Spec §FR-002] (right, C:/GIT/MidiGenesis-tmp/rechecks/round2-read-g.md reader G at ddb8b72197: "Boxes 4280 cost.md CHK001-CHK017: all right" (a verdict for the range, not per box); spec unchanged since)
- [x] CHK007 Is the content of the notice stated as facts that can be checked (what stopped it, how many sent)? [Clarity, Spec §FR-006] (right, C:/GIT/MidiGenesis-tmp/rechecks/round2-read-g.md reader G at ddb8b72197: "Boxes 4280 cost.md CHK001-CHK017: all right" (a verdict for the range, not per box); spec unchanged since)

## Requirement Consistency

- [x] CHK008 Is "no request is sent again" consistent with the one repair request? [Consistency, Spec §FR-007, §Edge Cases] (right, C:/GIT/MidiGenesis-tmp/rechecks/round2-read-g.md reader G at ddb8b72197: "Boxes 4280 cost.md CHK001-CHK017: all right" (a verdict for the range, not per box); spec unchanged since)
- [x] CHK009 Is the offline song after a stop consistent with the rule that a fallback is always announced? [Consistency, Spec §FR-006] (right, C:/GIT/MidiGenesis-tmp/rechecks/round2-read-g.md reader G at ddb8b72197: "Boxes 4280 cost.md CHK001-CHK017: all right" (a verdict for the range, not per box); spec unchanged since)
- [x] CHK010 Is the separate count per way justified and stated as a choice? [Assumption, Spec §Assumptions] (right, C:/GIT/MidiGenesis-tmp/rechecks/round2-read-g.md reader G at ddb8b72197: "Boxes 4280 cost.md CHK001-CHK017: all right" (a verdict for the range, not per box); spec unchanged since)

## Acceptance Criteria Quality

- [x] CHK011 Can every success criterion be measured as a number of requests, entries or notices? [Measurability, Spec §SC-001..SC-005] (right, C:/GIT/MidiGenesis-tmp/rechecks/round2-read-g.md reader G at ddb8b72197: "Boxes 4280 cost.md CHK001-CHK017: all right" (a verdict for the range, not per box); spec unchanged since)
- [x] CHK012 Is there a criterion that catches a limit that holds only within one Compose? [Coverage, Spec §SC-002] (right, C:/GIT/MidiGenesis-tmp/rechecks/round2-read-g.md reader G at ddb8b72197: "Boxes 4280 cost.md CHK001-CHK017: all right" (a verdict for the range, not per box); spec unchanged since)
- [x] CHK013 Is there a criterion that catches a change for people without limits? [Coverage, Spec §SC-005] (right, C:/GIT/MidiGenesis-tmp/rechecks/round2-read-g.md reader G at ddb8b72197: "Boxes 4280 cost.md CHK001-CHK017: all right" (a verdict for the range, not per box); spec unchanged since)

## Scenario and Edge Case Coverage

- [x] CHK014 Are two Compose jobs at the same time, and a cancelled wait, addressed? [Coverage, Spec §Edge Cases] (right, C:/GIT/MidiGenesis-tmp/rechecks/round2-read-g.md reader G at ddb8b72197: "Boxes 4280 cost.md CHK001-CHK017: all right" (a verdict for the range, not per box); spec unchanged since)
- [x] CHK015 Is a cost limit without a known price addressed? [Edge Case, Spec §Edge Cases] (right, C:/GIT/MidiGenesis-tmp/rechecks/round2-read-g.md reader G at ddb8b72197: "Boxes 4280 cost.md CHK001-CHK017: all right" (a verdict for the range, not per box); spec unchanged since)
- [x] CHK016 Is a limit changed between two Compose jobs addressed? [Edge Case, Spec §Edge Cases] (right, C:/GIT/MidiGenesis-tmp/rechecks/round2-read-g.md reader G at ddb8b72197: "Boxes 4280 cost.md CHK001-CHK017: all right" (a verdict for the range, not per box); spec unchanged since)

## Privacy

- [x] CHK017 Is it stated what an entry may hold and that keys, prompts and answers stay out? [Completeness, Spec §Assumptions] (right, C:/GIT/MidiGenesis-tmp/rechecks/round2-read-g.md reader G at ddb8b72197: "Boxes 4280 cost.md CHK001-CHK017: all right" (a verdict for the range, not per box); spec unchanged since)

## Notes

- Items left open need a reader's judgement or a change of the spec.
