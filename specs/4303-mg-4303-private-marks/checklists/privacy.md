# Privacy Checklist: Real private marks (MG-4303)

**Purpose**: Are the requirements for private marks complete, clear and safe enough to build from?
**Created**: 2026-12-23
**Feature**: [spec.md](../spec.md)
**Owner**: an independent reader who didn't write the specification. `[x]` means "this requirement is written well enough", not "this is built". No script and no author ticks a box.

## Public texts

- [ ] CHK001 Which public page names this behaviour, and does it change with this feature? [Completeness, Spec §Public texts, §FR-036]
- [ ] CHK002 Is it clear from which moment the public pages may promise private marks, and what they say until then? [Clarity, Spec §FR-036, §FR-037]
- [ ] CHK003 Are the limits of a mark (file not encrypted, assistants with file access, earlier sends) required in a place where the person reads them? [Completeness, Spec §FR-004, §FR-030, §FR-034]

## What a mark is

- [ ] CHK004 Is it defined for each kind (track, section, bars, whole song) exactly which music and which text it covers? [Clarity, Spec §FR-005]
- [ ] CHK005 Is the treatment of notes that only partly sound in a marked range defined? [Edge Case, Spec §FR-005]
- [ ] CHK006 Is everything named that is worked out from a marked part, including chart text, locks, history, motifs, counts and fingerprints? [Completeness, Spec §FR-005, §FR-006]
- [ ] CHK007 Is what an AI may still learn written as a closed list? [Clarity, Spec §FR-008]

## Life of a mark

- [ ] CHK008 Are requirements defined for saving, undo, redo, restore, branches, merges, export and import, each with its result? [Coverage, Spec §FR-010 to §FR-016]
- [ ] CHK009 Is it defined what happens if the marked place can't be found again after a rebuild? [Edge Case, Spec §FR-015]
- [ ] CHK010 Are copies, moves and variations of marked music covered? [Coverage, Spec §FR-014]
- [ ] CHK011 Is it clear who may set and remove a mark, for the window, the command line, assistants and automatic runs? [Clarity, Spec §FR-003]
- [ ] CHK012 Is the protection of older versions and other branches defined? [Coverage, Spec §FR-013]

## Missing, damaged, old

- [ ] CHK013 Is "missing or unreadable counts as marked" defined for every form of damage, and can it be told from "no mark was ever set"? [Clarity, Spec §FR-017, §FR-018]
- [ ] CHK014 Is the behaviour of older songs and of older program versions defined? [Coverage, Spec §FR-018, §FR-019]

## Routes

- [ ] CHK015 Does the table hold every route of research's list, with one result for each mark state? [Completeness, Spec §What each route does]
- [ ] CHK016 Is it explained for each "refuse" why leaving out isn't possible? [Clarity, Spec §What each route does]
- [ ] CHK017 Are roles with tools, Claude Code, local models, assistants over MCP and critique each named? [Coverage, Spec §What each route does, §FR-021]
- [ ] CHK018 Is a route that nobody has thought of closed by the requirements? [Coverage, Spec §FR-021]
- [ ] CHK019 Do the requirements for the first stage (refuse everywhere) and for the goal (leave out) agree with each other? [Consistency, Spec §Clarifications O3, §FR-020, §FR-037]

## At the send

- [ ] CHK020 Is it defined what the person sees before each send, for routes with and without a text window, on the command line and for assistants? [Completeness, Spec §FR-025]
- [ ] CHK021 Are saved requests, waiting tasks, resumed runs, retries, repeats and batches named for the check at the send? [Coverage, Spec §FR-022]
- [ ] CHK022 Is it defined what happens to a running conversation when a mark is set? [Edge Case, Spec §FR-024]
- [ ] CHK023 Is a refusal defined completely: nothing sent, no cost, no other way started, reason named, work kept? [Clarity, Spec §FR-023]
- [ ] CHK024 Is it defined what an answer of an AI may do near and in a marked part? [Coverage, Spec §FR-027]

## Proof

- [ ] CHK025 Is one test and one planted fault required for each route, and can a new tool or route escape them? [Measurability, Spec §FR-035, §SC-001, §SC-002]
- [ ] CHK026 Can "nothing derived leaks" be measured without a list of words to look for? [Measurability, Spec §SC-008]
- [ ] CHK027 Is it required that songs without marks stay the same, and is it measurable? [Measurability, Spec §FR-018, §SC-004]

## Dependencies and open decisions

- [ ] CHK028 Is it clear at the top what the owner's yes covers and what isn't built now? [Clarity, Spec §top]
- [ ] CHK029 Are the owner's questions separate from the defaults, each with a recommendation? [Completeness, Spec §Clarifications]
- [ ] CHK030 Are the neighbouring ids (MG-4314, 4315, 4322, 4323, 4324) named with what is theirs and what is needed first? [Dependency, Spec §Assumptions]

## Points added after the critical reading of 2026-12-23

- [ ] CHK031 Is it stated whose marks count when a request outlives the open song? [Clarity, Spec §Clarifications, §FR-021]
- [ ] CHK032 Are drafts that wait for a decision covered without breaking their approval? [Coverage, Spec §Clarifications]
- [ ] CHK033 Are branches, files and songs made from an older version covered? [Coverage, Spec §FR-012]
- [ ] CHK034 Is it stated that an assistant can't remove a mark, on any way? [Coverage, Spec §FR-003, §Clarifications]
- [ ] CHK035 Is each requirement clearly in stage 1 or in stage 2? [Clarity, Spec §What stage 1 builds]
- [ ] CHK036 Which public page names this behaviour, and does it change with this feature? (Table "Public texts"; built in MG-4342) [Completeness, Spec §FR-036]

## Notes

- `/speckit-implement` reads the state of this list and doesn't change it.
- If an item isn't met, fix the specification first, then judge again.
