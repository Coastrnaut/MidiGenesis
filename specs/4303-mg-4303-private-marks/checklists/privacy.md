# Privacy Checklist: Real private marks (MG-4303)

**Purpose**: Are the requirements for private marks complete, clear and safe enough to build from?
**Created**: 2026-12-23
**Feature**: [spec.md](../spec.md)
**Owner**: an independent reader who didn't write the specification. `[x]` means "this requirement is written well enough", not "this is built". No script and no author ticks a box.

## Public texts

- [x] CHK001 Which public page names this behaviour, and does it change with this feature? [Completeness, Spec §Public texts, §FR-036] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): table 'Public texts' spec.md:394-403; the pages say it: docs/guides/privacy-security.md:93,180-216, ai-composer.md:1201-1203, docs/mcp/README.md:215-229, docs/cli/README.md:3445-3472
- [x] CHK002 Is it clear from which moment the public pages may promise private marks, and what they say until then? [Clarity, Spec §FR-036, §FR-037] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): FR-036 (spec.md:389), FR-037 (spec.md:391): no promise before all routes check, and what the pages say until then
- [x] CHK003 Are the limits of a mark (file not encrypted, assistants with file access, earlier sends) required in a place where the person reads them? [Completeness, Spec §FR-004, §FR-030, §FR-034] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): FR-004 (spec.md:291), FR-030 (spec.md:370), FR-034 (spec.md:382) each demand the limit where the person marks or reads

## What a mark is

- [x] CHK004 Is it defined for each kind (track, section, bars, whole song) exactly which music and which text it covers? [Clarity, Spec §FR-005] -> wrong, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): chord symbols in bars marked on only some tracks were undefined; FR-005 now makes them private in every bar marked on any track (lead 2026-12-23); open for a second look -> wrong, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv row 354): repaired with its sentence (lead decisions 3 and 6 for rows 355, 360, 367, 373); open until a reader has seen the repair (reader tick00, 2026-12-24: right)
- [x] CHK005 Is the treatment of notes that only partly sound in a marked range defined? [Edge Case, Spec §FR-005] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): FR-005 (spec.md:296) and the edge case spec.md:206 settle notes that sound into a marked range
- [x] CHK006 Is everything named that is worked out from a marked part, including chart text, locks, history, motifs, counts and fingerprints? [Completeness, Spec §FR-005, §FR-006] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): FR-006 (spec.md:300-305) names chart text, locks, history, motifs, counts, fingerprints
- [x] CHK007 Is what an AI may still learn written as a closed list? [Clarity, Spec §FR-008] -> wrong, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): FR-008's closed list leaves out the version handles and times that FR-032 and SC-008 allow; a263 answered: stage 1 sends neither (server.cpp:294-305, :347-355 refuse song.history and song.info with private.refused); FR-032 and SC-008 now say the handles and times are stage 2, and FR-008 says they join its list then; open for a second look -> wrong, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv row 355): repaired with its sentence (lead decisions 3 and 6 for rows 355, 360, 367, 373); open until a reader has seen the repair (reader tick00, 2026-12-24: right)

## Life of a mark

- [x] CHK008 Are requirements defined for saving, undo, redo, restore, branches, merges, export and import, each with its result? [Coverage, Spec §FR-010 to §FR-016] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): FR-010 (spec.md:316) to FR-016 (spec.md:332) give each action with its result
- [x] CHK009 Is it defined what happens if the marked place can't be found again after a rebuild? [Edge Case, Spec §FR-015] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): FR-015 (spec.md:330): a place that can't be found again leaves the whole song marked
- [x] CHK010 Are copies, moves and variations of marked music covered? [Coverage, Spec §FR-014] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): FR-014 (spec.md:327) names copies, moves and variations
- [x] CHK011 Is it clear who may set and remove a mark, for the window, the command line, assistants and automatic runs? [Clarity, Spec §FR-003] -> wrong, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): FR-003 said only a person sets a mark, against the clarification, docs/cli/README.md:3445-3472 and the data model; FR-003 now: only a person changes, removes or settles a mark, an assistant's command and the program may set one (lead 2026-12-23); open for a second look -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): FR-003 (:296-301): only a person changes, removes or settles; a command in an assistant's session and the program may set. Window (asks once), command line (own word, record) and AI, role, assistant, autonomous run and merge are each named; clarification :52 and US1-3 agree.
- [x] CHK012 Is the protection of older versions and other branches defined? [Coverage, Spec §FR-013] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): FR-013 (spec.md:325) covers older versions and other branches

## Missing, damaged, old

- [x] CHK013 Is "missing or unreadable counts as marked" defined for every form of damage, and can it be told from "no mark was ever set"? [Clarity, Spec §FR-017, §FR-018] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): FR-017 (spec.md:339), FR-018 (spec.md:339-343) separate damage from 'never set'
- [x] CHK014 Is the behaviour of older songs and of older program versions defined? [Coverage, Spec §FR-018, §FR-019] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): FR-018 (spec.md:342), FR-019 (spec.md:344)

## Routes

- [x] CHK015 Does the table hold every route of research's list, with one result for each mark state? [Completeness, Spec §What each route does] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): R1 to R12 each have a row (spec.md:245-257), whole/unreadable :239, stage 1 :235; provider entry points in include/midigenesis/qt/provider_factory.h:49-63 match; research's own list is not in my copy
- [x] CHK016 Is it explained for each "refuse" why leaving out isn't possible? [Clarity, Spec §What each route does] -> wrong, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): refuse cells R1 (chosen section), R6, R9, R10, R12 had no reason; a line under the table points to research.md D9; open for a second look -> wrong, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv row 357): repaired with its sentence (lead decisions 3 and 6 for rows 355, 360, 367, 373); open until a reader has seen the repair (reader tick00, 2026-12-24: right)
- [x] CHK017 Are roles with tools, Claude Code, local models, assistants over MCP and critique each named? [Coverage, Spec §What each route does, §FR-021] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): roles with tools R7, Claude Code R2, local models R8, MCP R12, critique R8/R9 stand in the table
- [x] CHK018 Is a route that nobody has thought of closed by the requirements? [Coverage, Spec §FR-021] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): spec.md:257 and FR-021 (:350-352): a request that states nothing is refused
- [x] CHK019 Do the requirements for the first stage (refuse everywhere) and for the goal (leave out) agree with each other? [Consistency, Spec §Clarifications O3, §FR-020, §FR-037] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): clarification O3, FR-020 (spec.md:348), FR-037 (spec.md:391) give one order: refuse everywhere first, leave out later

## At the send

- [x] CHK020 Is it defined what the person sees before each send, for routes with and without a text window, on the command line and for assistants? [Completeness, Spec §FR-025] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): FR-025 (spec.md:360) and contracts/send-gate.md:41-43 (command line, assistants)
- [x] CHK021 Are saved requests, waiting tasks, resumed runs, retries, repeats and batches named for the check at the send? [Coverage, Spec §FR-022] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): FR-022 (spec.md:353) names all of them
- [x] CHK022 Is it defined what happens to a running conversation when a mark is set? [Edge Case, Spec §FR-024] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): FR-024 (spec.md:358)
- [x] CHK023 Is a refusal defined completely: nothing sent, no cost, no other way started, reason named, work kept? [Clarity, Spec §FR-023] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): FR-023 (spec.md:356) names all five points
- [x] CHK024 Is it defined what an answer of an AI may do near and in a marked part? [Coverage, Spec §FR-027] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): FR-027 (spec.md:365)

## Proof

- [x] CHK025 Is one test and one planted fault required for each route, and can a new tool or route escape them? [Measurability, Spec §FR-035, §SC-001, §SC-002] -> wrong, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): FR-035 caught no later route that wrongly states "no song"; FR-035 now covers later routes and asks for a named list of the callers that state "no song" with a test (lead; a263 builds it); open for a second look -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): FR-035 (:403-405) asks for one test and one plant for each route, both servers and every role tool, also for later routes, and a named list of callers that state \"no song\" with a test; FR-021 (:365) refuses a route that says nothing. SC-002 measures it.
- [x] CHK026 Can "nothing derived leaks" be measured without a list of words to look for? [Measurability, Spec §SC-008] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): SC-008 (spec.md:428): two songs that differ only in marked parts give the same request
- [x] CHK027 Is it required that songs without marks stay the same, and is it measurable? [Measurability, Spec §FR-018, §SC-004] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): FR-018 (spec.md:342), SC-004 (0 changed bytes)

## Dependencies and open decisions

- [x] CHK028 Is it clear at the top what the owner's yes covers and what isn't built now? [Clarity, Spec §top] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): spec.md:3-5
- [x] CHK029 Are the owner's questions separate from the defaults, each with a recommendation? [Completeness, Spec §Clarifications] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): questions O1 to O8 each with a recommendation, apart from the defaults
- [x] CHK030 Are the neighbouring ids (MG-4314, 4315, 4322, 4323, 4324) named with what is theirs and what is needed first? [Dependency, Spec §Assumptions] -> wrong, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): spec.md:435 and :439 named different needs for stage 2; both now say MG-4314, MG-4315, MG-4323 and for assistants MG-4322, as tasks.md:100 and research.md D12; open for a second look -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): :452 and :455-457 name the same needs for stage 2 (MG-4314, 4315, 4323, for assistants 4322), as research.md D12; each id has its subject in brackets; MG-4324's settings text is in the table of public texts (:420).

## Points added after the critical reading of 2026-12-23

- [x] CHK031 Is it stated whose marks count when a request outlives the open song? [Clarity, Spec §Clarifications, §FR-021] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): clarification (~spec.md:46) and FR-021 (spec.md:350)
- [x] CHK032 Are drafts that wait for a decision covered without breaking their approval? [Coverage, Spec §Clarifications] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): clarification (~spec.md:47)
- [x] CHK033 Are branches, files and songs made from an older version covered? [Coverage, Spec §FR-012] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): FR-012 (spec.md:322)
- [x] CHK034 Is it stated that an assistant can't remove a mark, on any way? [Coverage, Spec §FR-003, §Clarifications] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): FR-003 (spec.md:286-290)
- [x] CHK035 Is each requirement clearly in stage 1 or in stage 2? [Clarity, Spec §What stage 1 builds] -> wrong, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): FR-029 was stage 1 in the table, stage 2 in converge.md; AC-4, SC-007 second half and SC-008 had no stage; FR-029 split (stage 1 refuse, stage 2 MG-4343 to MG-4345, lead) and a stage line for the criteria added; open for a second look -> wrong, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv row 360): repaired with its sentence (lead decisions 3 and 6 for rows 355, 360, 367, 373); open until a reader has seen the repair (reader tick00, 2026-12-24: right)
- [x] CHK036 Which public page names this behaviour, and does it change with this feature? (Table "Public texts"; built in MG-4342) [Completeness, Spec §FR-036] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): as CHK001: the pages in the table already carry the text

## Notes

- `/speckit-implement` reads the state of this list and doesn't change it.
- If an item isn't met, fix the specification first, then judge again.
