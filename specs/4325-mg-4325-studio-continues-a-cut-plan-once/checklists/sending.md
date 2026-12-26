# Spend and Sending Checklist: The studio finishes a plan that was cut at the length limit once

**Purpose**: Unit tests for the requirements of MG-4325 (how many sends, what is reserved, what the person is told)
**Created**: 2026-12-23
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means a reviewer found the requirement well written; it says nothing about the code.

## Requirement Completeness

- [ ] CHK001 - Is the greatest number of sends per plan attempt stated for every path (cut once, cut twice, cut then invalid)? [Completeness, Spec §FR-001, §FR-004, Clarifications]
- [ ] CHK002 - Is what is checked before the first send (both worst cases) and what is reserved before the continuation stated apart? [Completeness, Spec §FR-002, research.md R1]
- [ ] CHK003 - Are the words before the send, during the continuation and at the end defined for each case? [Completeness, contracts/words.md]
- [ ] CHK004 - Is the place where the person raises the limit named in words the person sees? [Completeness, Spec §FR-004]

## Requirement Clarity

- [ ] CHK005 - Is "cut at the length limit" defined (stop reason length limit, with text) and told apart from an empty cut and a refusal? [Clarity, Spec §Edge Cases]
- [ ] CHK006 - Is "room for one request only" defined against the limits the person set (requests, tokens, cost)? [Clarity, Spec §FR-002]
- [ ] CHK007 - Does "reserved before the first" say plainly that the ledger has no hold and what protects the continuation instead? [Clarity, Ambiguity, research.md R1]

## Requirement Consistency

- [ ] CHK008 - Are FR-005 (never resent) and the continuation (a new recorded request) consistent with the fixed rule "no automatic resend of an uncertain request"? [Consistency, Spec §FR-005]
- [ ] CHK009 - Is the Compose route's stop consistent with the studio's offline offer (announced, never silent)? [Consistency, Spec §FR-006]
- [ ] CHK010 - Do the plan limits line and the status before the send say the same about the continuation? [Consistency, contracts/words.md]

## Acceptance Criteria Quality

- [ ] CHK011 - Has each acceptance criterion a named test and a planted fault that turns exactly that test red? [Measurability, quickstart.md]
- [ ] CHK012 - Are SC-001 to SC-004 counted in sends, so that they can be read from the test provider? [Measurability, Spec §Success Criteria]

## Scenario and Edge Case Coverage

- [ ] CHK013 - Are cancel, withdrawn consent, changed network mode and a closed song during the continuation covered? [Coverage, Spec §Edge Cases]
- [ ] CHK014 - Is the reopen case (a recorded continuation with unknown outcome) covered? [Coverage, Spec §Edge Cases]
- [ ] CHK015 - Is a local model connection covered as well as Claude in the studio route? [Coverage, Gap]

## Fixed Rules

- [ ] CHK016 - Is it stated that the continuation uses the same connection and consent, with no switch and no silent fallback? [Spec §FR-007]
- [ ] CHK017 - Is it stated that no text sent to an AI changes except the already approved continuation turn of MG-1128? [Spec §FR-007]
- [ ] CHK018 - Is it stated that the raw answer text is stored only as today? [Spec §FR-008]
- [ ] CHK019 - Is MG-1128's passed spec left unedited? [Assumption, Spec §Assumptions]
- [ ] CHK020 - Are the other ids on the same functions (MG-3985, MG-3988, MG-4068, MG-4314) named so that nothing is built twice? [Dependency, plan.md]

## Public pages

- [ ] CHK021 - Which public page names this behaviour, and does it change with this feature? [Traceability, Gap]

## Added on the second pass (2026-12-23, Spec Kit skills)

- [ ] CHK022 - Does each requirement have its own test and planted fault in the spec's table? [Traceability, Spec §Tests and planted faults]
- [ ] CHK023 - Is the reading "no question before the continuation" marked as the writer's and named for the lead as a spending reading? [Assumption, Clarifications Q2]
- [ ] CHK024 - Are the corrected code references of the plan the ones the requirements rely on? [Consistency, plan §Summary]
