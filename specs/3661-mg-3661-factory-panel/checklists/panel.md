# Panel Requirements Quality Checklist: Song factory panel (MG-3661)

**Purpose**: Unit tests for the requirements of the panel: safety, parity with the CLI, accessibility, clarity
**Created**: 2026-12-17
**Feature**: [spec.md](../spec.md), [plan.md](../plan.md), [contracts/panel.md](../contracts/panel.md)

`[x]` means the reviewer found the requirement written well enough; it does not mean the code is done.

## Safety: consent, approval, resend, route

- [x] CHK001 Is it specified that no send starts before the person approves the exact plan sha256 shown? [Completeness, Spec §FR-005, SC-003]
- [x] CHK002 Is it specified what the person sees before approving (arm label, cells, titles, briefs, request hashes, pilot, caps, plan sha256, each cell's request text)? [Clarity, Spec §FR-004]
- [x] CHK003 Is the behaviour defined when the plan's bytes change after approval? [Edge Case, Spec §US2 AS2]
- [x] CHK004 Is "no automatic resend" stated with the only allowed alternative (a person's rerun of one cell as a new attempt)? [Clarity, Spec §FR-009]
- [x] CHK005 Is the uncertain (sending, never finished) cell's treatment on reopen defined? [Recovery, Spec §Edge Cases]
- [x] CHK006 Is "no silent fallback or switch" stated for routes, providers and offline generation? [Completeness, Spec §FR-010]
- [x] CHK007 Are usage readings required to show source and age, with the missing/stale case defined? [Completeness, Spec §FR-008, US2 AS6]
- [x] CHK008 Are spend refusals and weekly stops defined as ending the run without switching key or route? [Exception Flow, Spec §Edge Cases]
- [x] CHK009 Is zero outbound connection in tests stated, with mocks never counting as real models? [Completeness, Spec §FR-014, SC-005]
- [x] CHK010 Is writing of credentials or secrets excluded? [Security, Spec §FR-015]
- [x] CHK011 Is closing the studio during a run defined (confirmation, stop flag, wait)? [Recovery, Spec §Clarifications, Edge Cases]

## Parity with the command line

- [x] CHK012 Is "same runner and records" made measurable (file-for-file equal run folders, timestamps aside)? [Measurability, Spec §SC-002]
- [x] CHK013 Is it stated that the panel has no send loop, retry or resend of its own? [Clarity, Spec §FR-006]
- [x] CHK014 Are pool and prompt outputs required to be byte-identical to the CLI's? [Measurability, Spec §FR-002, FR-003]
- [x] CHK015 Is the route resolver required to be the one `midigenesis_ws` uses, not a studio copy? [Consistency, Plan §Complexity, Research R3]
- [x] CHK016 Are pause, resume and stop tied to the same flags the CLI uses? [Consistency, Spec §FR-006]
- [x] CHK017 Is concurrent use of one run folder by the CLI and the panel addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK018 Are song actions (listen, decision, rebuild) required to add exactly one checked event each through the CLI's record rules? [Measurability, Spec §FR-011, SC-004]
- [x] CHK019 Is the author of person actions defined (name, kind person, empty name refused)? [Clarity, Spec §FR-017]

## Accessibility and keyboard

- [x] CHK020 Is a keyboard path required for every action, with the keys named (Alt mnemonics, Tab, Ctrl+Tab between pages)? [Coverage, Spec §FR-013, Contract §Pages]
- [x] CHK021 Are accessible names defined for every control? [Completeness, Contract §Pages]
- [x] CHK022 Are state changes required to reach assistive technology as polite messages, refusals assertive? [Clarity, Spec §FR-013, Contract §Behaviour]

## Clarity and coverage

- [x] CHK023 Are the shown cell states enumerated with their source? [Clarity, Spec §FR-007, Data model]
- [x] CHK024 Is "shown promptly" quantified (2 s; re-read at least once a second)? [Measurability, Spec §FR-016]
- [x] CHK025 Are empty and missing-data states defined (no song records, no picks, no usage or cost)? [Coverage, Spec §Edge Cases, US3 AS4]
- [x] CHK026 Is the order against unfinished predecessors (MG-3656, MG-3664) stated? [Dependency, Spec §Clarifications, Assumptions]
- [x] CHK027 Is what Plan reads and writes defined (the chosen arm and pool files, no copies, no overwrite of another plan)? [Completeness, Spec §FR-018]
- [x] CHK028 Is unreadable input (pool, arm, broken record) handled with a shown code and nothing written? [Exception Flow, Spec §Edge Cases]

## Notes

- Reviewed 2026-12-17 against spec.md, plan.md, research.md, data-model.md and contracts/panel.md. CHK002, CHK017 and
  CHK025 were open; the spec gained the request-text view (FR-004) and three edge cases, then all items were ticked.
- `/speckit-implement` reads checklist state but does not change markers.
