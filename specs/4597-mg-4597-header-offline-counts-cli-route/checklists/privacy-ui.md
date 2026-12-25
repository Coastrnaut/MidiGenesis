# Privacy and UI Text Requirements Checklist: The header counts the Claude Code route

**Purpose**: Unit tests for the requirements of MG-4597 (privacy signal, shown text, owner gate)
**Created**: 2026-12-24
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means an outside reader judged the requirement text good enough. The writer left every box open.

## Requirement Completeness

- [x] CHK001 - Are all route states named (not chosen, chosen, chosen but stopped by Offline, chosen but stopped by Local only, program not found)? [Completeness, Spec §FR-001, §FR-003, §Edge Cases] (reader T1R, 2026-12-24: right, after the fix: the ModeLost hold, offline_watch.h:19, was missing; now a state in Clarifications, FR-003 and story 2)
- [x] CHK002 - Is the combination with other providers (Claude in the Models panel, a local model, a routing-table profile) specified? [Coverage, Spec §User Story 1] (reader T1R, 2026-12-24: right, after the fix: Clarification and FR-007 say it is one more entry, never merged with the Claude API entry)
- [x] CHK003 - Is the refresh moment for each change (tick, untick, network mode change) specified? [Completeness, Spec §FR-002] (reader T1R, 2026-12-24: right, after the fix: FR-002 and story 2 scenario 3 add the mode change; plan names provider_studio.h:155)
- [x] CHK004 - Are the accessible name and the tooltip covered as well as the visible label? [Coverage, Spec §Edge Cases] (reader T1R, 2026-12-24: right; FR-001 now names text, tooltip and spoken text, project_header.cpp:290)

## Requirement Clarity

- [x] CHK005 - Are the proposed label and tooltip given word for word for each state? [Clarity, Spec §FR-004] (reader T1R, 2026-12-24: right, after the fix: proposals added for the unknown mode and the program not found; all still wait for the owner)
- [x] CHK006 - Is "names Claude Code" precise enough for a test (exact label or substring)? [Measurability, Spec §FR-001] (reader T1R, 2026-12-24: right, after the fix: FR-001 now says the substring "Claude Code")
- [x] CHK007 - Is it clear that "chosen" means the person's tick and never a detection? [Clarity, Spec §Words] (reader T1R, 2026-12-24: right; cli_studio_route.h:69)

## Requirement Consistency

- [ ] CHK008 - Is the tooltip wording consistent with MG-4598's change of the "Nothing is sent without your consent." line in the same element? [Consistency, Spec §Assumptions] (reader T1R, 2026-12-24: open, waits for the owner's text: both sentences are proposals; a Clarification now says how they combine, and the two read consistently as proposed)
- [x] CHK009 - Does the proposed tooltip match what the route really does (preview before each send, per-project consent)? [Consistency, Spec §FR-004] (reader T1R, 2026-12-24: right; it matches the box's own tooltip, cli_route_settings_panel.cpp:39)

## Owner Gate

- [x] CHK010 - Is the shown text marked as waiting for the owner, with where the yes is recorded? [Traceability, Spec §FR-004] (reader T1R, 2026-12-24: right, after the fix: "in this spec" now names an "Owner decisions" section and the ledger notes)

## Acceptance Criteria Quality

- [x] CHK011 - Can SC-001..SC-003 be measured offscreen without a `claude` process? [Measurability, Spec §Assumptions] (reader T1R, 2026-12-24: right; `chosen` is a stored state and connected() needs no process, cli_studio_route.h:147)
- [x] CHK012 - Does the planted fault turn exactly one named test red? [Measurability, Spec §SC-002] (reader T1R, 2026-12-24: right, after the fix: FR-006 is now the one test that measures SC-001, with its file and the log named)

## Scope

- [x] CHK013 - Is the exclusion of command-line batches stated with its reason? [Scope, Spec §Clarifications] (reader T1R, 2026-12-24: right)
- [x] CHK014 - Are other windows (start screen, new-song window) intentionally out of scope or missing? [Gap] (reader T1R, 2026-12-24: right; out of scope with the reason, Assumptions)

## Notes

- `/speckit-implement` reads these boxes; it does not change them.
