# Do the papers' statements about code still point at that code?

RP-735, finding i7679. Checked on 2026-12-23 by reading, with no program run and nothing built.

## The question

`docs/lab/paper/manuscript.md` and `docs/lab/paper/technical-report.md` name source files, functions, commands,
options, diagnostic codes, constants and tests of the product. Does each statement hold in the code it describes?

## Method (fixed before the results)

1. **Finding the places.** `runs-53/find_places.py` lists every such name written in backticks, and every bare source
   file name, with its paper and line. Statements about behaviour that name nothing are found by reading.
2. **Which commit.** A statement is checked at the commit it names. If it names none, it is checked at the commit its
   section names: the pin `f30c9b8d` for the system description and X1-X8, the frozen build `3190b5597` for RC1.
   Statements about a later build are checked at that build. Today's main is not used to judge a statement.
3. **What the script can say.** Only that a name occurs in the code at that commit. It says nothing about behaviour.
4. **Reading.** For a statement about behaviour the code is opened at the commit. Those that carry a claim come first:
   translation, metrics, locks, checks, limits, joins.
5. **Verdicts.** *Right*: the named thing is there and does what the sentence says, and a line number is right or at
   most 5 lines away. *Wrong*: the code shows something else. *Unclear*: the code read does not settle it.
6. **Apart.** A statement that was true at its commit and is no longer true on main is listed separately. It is not an
   error.

**Planted check.** Two made-up statements went through the script. One named a real file and function, the other a file
and a function that do not exist. The script found the first two names and reported the other two as not found.
(In the first try the "real" names were guessed and do not exist either; the script reported them as not found too.)

## Result in short

- The script found 753 names (500 different ones) on 398 lines of the two papers. This list also holds names that belong to the experiment
  records rather than to the product, for example `not_estimable`.
- 108 statements about code were checked by reading (`runs-53/checked.tsv`). One row can cover the same statement in both
  papers. **96 are right, 8 are wrong and 4 are unclear.**
- No wrong statement changes a number of X1-X8 or RC1. The statements about locks, stale edits, exports, the decompiler,
  the repair turn, the retry policy and missing latency records all hold at their commit.
- Two of the wrong ones are only a wrong line number.

## Wrong statements

"T" is `technical-report.md`, "M" is `manuscript.md`. All eight are about the pin `f30c9b8d`.

| No. | Where | What the paper says | What the code shows | Proposed text |
|---|---|---|---|---|
| W1 | T511-512 | "The diversity search imputes 0.5" for an unknown metric (`diversity_search.cpp:187`) | An unknown metric has the value 0.0 (`src/analysis/analysis.cpp:107`), and every baseline metric is always present (`:498`). Line 187 uses 0.5 only when a metric is missing or not a finite number, which cannot happen there. So an unknown metric counts as **0** | "The diversity search does not look at the unknown flag, so an unknown metric counts as 0 (its 0.5 is used only for a missing or non-finite value; `src/evolution/diversity_search.cpp:187`)." |
| W2 | T520-521, T1856, T2767, M394 | "The analyzer reads only the first lead track" | Too broad. Only the melody line comes from one track: the first lead track with notes, or the highest pitched track if there is no lead (`analysis.cpp:86-94`, used at `:279`). The harmony metrics read every pitched track (`:201-203`), and others read other tracks | "For its melody metrics the analyzer reads only the first lead track, or the highest pitched track if there is none; other metrics read all pitched tracks." |
| W3 | T955 | "MidiGenesis does not measure articulation" | It does. `expression.articulation_variety` is one of the 39 metrics that `analyze` reports (`analysis.cpp:161`, `:494`), and the registry also has `expressive.articulation_ratio` (`metric_expressive.cpp:60`). T1557 names both metrics | "X3 did not measure articulation, so its link with `energy` is not known." |
| W4 | M369, T478-479 | Each role's tools come from the registry that the MCP server also serves | Only partly. There are two sources: that registry, and a separate set of song tools (`song.summary`, `song.notes`, `song.plan` and others) in the core library (`role_tools.h:41`; `role_tools.cpp:14-28`; `song_tools.cpp:55-75`). The MCP server does not offer these; its own readers are `score.*`. Every role with tools has some of these song tools | "Each role gets at most 16 tools: some from the registry that the MCP server also serves, and some song tools that exist only inside the program." |
| W5 | T429-430 | The build "turns the support off only after the server rejects a request" | No code turns it off. The cited lines only store a note for the person: "assumed; turn off if the server rejects tools" (`model_parameters.cpp:243`, `:246`). The switch is a tick box (`provider_parameters_panel.cpp:187-188`) | "It does not turn the support off by itself; a note tells the person to do so if the server rejects a request." |
| W6 | T2753 | The 16 "recorded" constructs include "CADENCE goals" | Cadence goals are in the group "validated", not "recorded" (`coverage.cpp:70`, `:148`). T391-392 and M326 say this correctly | Remove "CADENCE goals" from the list, or add "; CADENCE goals are validated only". |
| W7 | T2758 | `durable_critique.cpp:80` as the entry point of bounded critique | Line 80 is inside the code that reads a stored state. The loop starts at `:222` (`DurableCritiqueLoop::run`) | `src/orchestration/durable_critique.cpp:222` |
| W8 | T2764 | `real_validation.cpp:28` as the hard cap | Line 28 is a comment about the cap. The constant is at `:115` and is applied at `:759` | `tests/tools/real_validation.cpp:115` |

W1 matters most for reading results: a song whose metric could not be measured is placed at the low end of that axis, not
in the middle. No experiment in the papers rests on the diversity search as far as this check read. The count of "four
different rules" for unknown values (T513, M391-392) was not checked again.

W3 has a second effect: the sentence after it ("So this dimension is left uncontrolled by `energy`") does not follow from
a missing measure.

## Unclear statements

| No. | Where | What the paper says | What was seen | Proposed text |
|---|---|---|---|---|
| U1 | M379, M438 | "No operation names a track or note by reference" | True for the workspace commands (`commands.cpp:66-80`, `:119-190`), and T493 can be read that way. But MGL transactions, which `midigenesis mgl patch` applies to a project, do name a track (`transaction.h:32`, `regenerate_phrase` and `adjust_track`) | Add "in the workspace commands". |
| U2 | M370, M1829 | The melody specialist is the example of a role that falls back to its offline result | The cited lines do this. But the coordinator does not run this role (M369, T476-478), and no other product file calls its functions. A role that runs would be a better example | Cite `src/orchestration/theorist.cpp:444-463` (the music theorist, which runs) instead. |
| U3 | T2767, T2790 | `longform.theme_recurrence` "reads 0 for MGL songs" | The value field is 0.0, but the metric is flagged unknown (`analysis.cpp:107`, `:429`). M395, T521 and T1856 say "unknown" | "is unknown for MGL songs (its value field shows 0)". |
| U4 | T681 | "124 in the current registry" | 124 is the count at the RC1 build `3190b5597`. M1787 gives 153 on main at 39b9708ea | "124 in the RC1 build". |

## True at their commit, no longer true on main

Read on main at `86b04d6225` (2026-12-22). These are not errors. The paper may want a dated note where Table T2 has none.

| Where | At the pin | On main | In Table T2? |
|---|---|---|---|
| M369, T476-478 | The coordinator's list has 9 roles; the specialists never run | The list has 19: the ten specialists are in it, five of them opt-in (`coordinator.cpp:36-56`) | no |
| W1, T511-512 | An unknown metric counts as 0 in the diversity search | A second version keeps unknown values apart; the first version still counts them as 0 (`diversity_search.cpp:211-212`) | no |
| W2, M394 | One lead track for the melody line | All lead tracks are merged; without a lead, theme tracks are used first (`analysis.cpp:152-153`, `metric_interval.cpp:67`) | no |
| T376 | MIDI export version 2 is the default | Version 3 (`smf.h:108`) | no |
| T2371 | The full-song workflow is called only from tests; two files are "identical to origin/main" | It is called from `ws_cli.cpp:2064` and `song_workspace_tools.cpp:248`; `localization.cpp` has changed and `revision_specialist.cpp` moved to `src/orchestration/specialists/` | the call only |
| M422-423 | The overlap screen has no caller in the product | It is used by the CHART and by `originality_screen.cpp` | in M459, not in T2 |

Many files have also moved on main (for example `src/orchestration/role.cpp` is now `src/orchestration/roles/role.cpp`).
T17 already says that files are named as they stood at their commit.

## What was not read

- Counts that need a run or a full count: 292 strategies, 52 profiles, 126 constructs (101, 9 and 16), 66, 5 and 108 from
  the inventory, and the numbers of registered tests (78, 13, 5). The 32 keywords of the old grammar text were not counted.
- Table T2: the grammar, revision-loop, line-ending and tuning rows were not read. The other rows were checked for the
  named thing at the commit, not by reading the whole change, and their measured numbers were not checked. The 21 fix
  commits tried (from 6a3fe843 to b9fd5893) exist, are later than the pin and are contained in RC1.
- The section on `phrase_sentence` (T2381-2575) describes a proposal and a build that was never committed as such. Its
  names `fragmentOf`, `isStrongBeat` and `cadenceNote` exist at `3190b5597`; `theme_reuse` and the engine field `themeKey`
  do not, as the text says ("such as").
- Sections about RC1 results name metrics, engines and labels. The names were looked for, the analysis code was not read.
- Test names were only looked for; no test was read or run. Python scripts were not read, except `exp/x8_run.py`.
- The papers were not read from end to end. A statement about behaviour that names no code, outside manuscript Sections 3
  and 8.2 and report Sections 2, 4, 6.3, 6.8 and 12, can have been missed.

## Second reading and corrections (research lead, 2026-12-23, 01:29 EST)

I read the code at `f30c9b8d` for W1 to W8 and U1 to U4 again. All eight wrong statements are wrong, and all were corrected in the papers. The four unclear
ones were made precise as proposed. No line was added or removed in either paper, and no measured number changed.

- W1: the unknown metric gets the value 0.0 (`analysis.cpp:107`) and the search takes any finite value as it is (`diversity_search.cpp:184-188`).
- W2: corrected in all places (report 520, 1856, 2767, 2790; manuscript 394).
- W5: a search of `src` and `include` for code that sets tool or structured-output support to false found only the start values of fields.
- U2: the new example, `theorist.cpp:444-462`, belongs to a role on the coordinator's list (`coordinator.cpp:29-37`).

The six statements that hold at their commit but no longer on main stay as they are: both papers say which commit they describe.
What the section "What was not read" names is still open, so RP-735 stays open for that part.

## Third part (2026-12-23)

This part takes up what "What was not read" names: four rows of Table T2, the counts that the source shows, and statements about behaviour that name
no code. Same method and same verdicts as above; no program was run and nothing was built. The papers were not edited. Script and list are in
`runs-55/` (`counts.py`, `checked.tsv`) of the research scratch folder. The counting script first got a planted text with one entry, one entry in a
comment and a group of two; it gave 1 and 2, as planted.

**34 statements were checked: 26 are right, 7 are wrong and 1 is unclear.** No wrong statement changes a measured number.

### Wrong statements

"T" is `technical-report.md`, "M" is `manuscript.md`. The commit is the pin `f30c9b8d` unless the row names another one.

| No. | Where | What the paper says | What the code shows | Proposed text |
|---|---|---|---|---|
| W9 | M250, T342-344 | "Every front end acts on one durable song workspace"; T names the command line, the studio, the workspace command line and the MCP server | Only the workspace command line always does. `midigenesis` reads and writes project files (`src/cli/main.cpp:158`, `:519`; `src/cli/mgl_cli.cpp:295`, `:415`). The studio opens a workspace from its start screen, its quick start or `--workspace` (`src/gui/start_screen.cpp:287`; `quick_start_wizard.cpp:278`; `main.cpp:33`), but it can also hold a song without one and then saves a project file (`document.cpp:442-450`). The MCP server opens projects read-only into session memory and writes nothing to disk (`include/midigenesis/mcp/workspace.h:4-7`; `src/mcp/main.cpp:172-178`) | "The workspace command line, and the studio when a workspace is open, act on one durable song workspace, which is then the single authority for the score. The `midigenesis` command line works on project files, and the MCP server on read-only copies in memory." |
| W10 | M76, T2058 | One workspace is designed to guard "every change"; "Every change goes through one revisioned workspace" | Same cause as W9: `midigenesis mgl patch` changes a project file without the workspace (`mgl_cli.cpp:415`) | M: "one revisioned workspace is designed to guard the changes made in it". T: "Changes made in a workspace are revisioned and checked." |
| W11 | M1580-1581 | The validator rejects plans with syntax, name or range errors "and checks nothing more" | It checks more. It also rejects contradictions, such as two tempos at one place (`src/mgl/semantic.cpp:117`), cycles (`:357`, `:369`), parameters without an engine (`:249`) and a cadence goal that the chords do not meet (`src/mgl/harmony.cpp:244`). M1584 itself counts "2 other checks" | "... with syntax, name or range errors and some contradictions inside the plan; it does not check musical quality or the brief" |
| W12 | T391-392 | Cadence goals are validated "against a harmony's last two chords" | The two chords are the last ones up to the bar of the goal, not of the harmony. They are compared only when both are roman numerals; with chord symbols such as `G` and `C` the goal is skipped without a message (`harmony.cpp:236-240`) | "Cadence goals are only validated, against the last two chords up to the goal's bar, and only when both are roman numerals." |
| W13 | M1790-1794 | "On the pinned and the RC1 build": after re-import every section has the default energy, so the energy-fit metric gives 0.5 instead of unknown | True for RC1, which makes sections from the markers (`src/midi/smf.cpp:514`, `:623` at `3190b5597`). The pinned build skips the markers and makes no sections (`smf.cpp:401`), and with fewer than three sections the metric is unknown (`src/analysis/analysis.cpp:419`) | "On the RC1 build every section then has the default planned energy, so ... On the pinned build a re-imported file has no sections, and the metric is unknown." |
| W14 | T688 | "the exported MIDI bends each note to it" (MG-1424, on main) | Drum notes are left alone (`src/midi/tuning_table.cpp:109`). A note that finds no free channel keeps the bend its channel has, and the export report counts it (`:308-313`). Compiling a plan that needs more than 15 melodic channels is refused (`src/mgl/compiler.cpp:263-266`) | "the exported MIDI bends each pitched note to it, as far as the 15 melodic channels reach". Name the commit too: on main since 1882d9f309 (2026-12-21) |
| W15 | M1758-1759 | A later build "can write a tuning table into the MIDI file" | It writes pitch bends and a bend range, no table (`tuning_table.cpp:200-203`, `:294-320`). The table stays in the song's metadata (`compiler.cpp:262`) | "a later build can bend the notes of the MIDI file to a named tuning" |

### Unclear statement

| No. | Where | What the paper says | What was seen | Proposed text |
|---|---|---|---|---|
| U5 | M2314 | The program "sends nothing until the person consents" | Opening the AI settings asks 127.0.0.1 for its list of models (`src/gui/ai_settings_page.cpp:308-315`). This stays on the computer and carries no music; the code calls it the person's request. A plain start makes no connection (`include/midigenesis/qt/local_detect.h:9-12`, read as a comment) | "sends nothing to another computer until the person consents" |

### Table T2: the four rows

- **Grammar: right.** The contract names 32 of the 53 keywords, `docs/mgl/grammar.md` at a68a277c names all 53, and the model reference lacks BPM, CLEAR,
  LOCK and TENSION at a68a277c and none at c68c9b4d. The check was for the words, not for the quality of their description.
- **Revision loop: right.** 184cb886 changes comments and pages only. At the pin only a test tool starts the workflow (`tests/tools/real_validation.cpp:1446`).
- **Line endings: right.** The stored bytes at abe6b4e4 give the recorded hashes for 20 of 20 fixtures and 10 of 12 scripts. The other two scripts
  (`x12_analyze.py`, `posthoc_x3_levels.py`) and `briefs.json` match only after conversion to CRLF, as the row says. A real clone was not made.
- **Tuning: one part wrong**, see W14.

### Counts

| Count | Read from the source | Result |
|---|---|---|
| 52 genre profiles | 10 in `song.cpp` and 42 in `genre_profiles.cpp`, all names different | right |
| 126 constructs = 101 + 9 + 16 | `coverage.cpp`: 73 single entries, 40 in groups, 13 track roles | right |
| 110 counted as realised | 101 + 9 | right |
| 32 of 53 keywords | `lexer.cpp:16-22` and the MG-149 contract | right |
| 20 roles | `role.cpp:92-225` | right |
| 5 of 7 lead engines | At 78cd3859a the five place a motif by scale steps, and their chord option is off by default (`melody.cpp:55-56`, `:238`). "Largely" rests on the sweep's numbers | right for the default setting |

These need a running program or its listing and were not checked: 292 strategies, 110 metrics, 66 mutation operators, 5 crossover kinds, 108 arrangement
templates, 70 MCP tools, and the numbers of registered tests (78, 13, 5).

### What was not read in this part

- In the manuscript, the abstract, Sections 1, 7, 8 and 9, the reproducibility statement and the ethics section were read once for statements about our program. Only those in
  `checked.tsv` were compared with code. Statements that rest on run records (counts, costs, orders, key switches) were not checked, and Section 8.3 only for item 11.
  Section 7 was read except for the tables it points to; the manuscript has no section called conclusion. Section 10 was not read.
- In the technical report only Table T2, the count tables, T336-350 and the conclusion (Section 9.5) were read. Its Sections 9.1 to 9.4 were not.
- The parser's silent genre fallback, the refusal of cut role answers and the retry rule were not opened again.

## Second reading of the third part (research lead, 2026-12-23, 01:38 EST)

I read the code for W9 to W15 and U5 again, at the commits the table names. All seven are wrong as stated, U5 is now precise, and all were corrected in the papers
without adding or removing a line. In W9 the MCP server is called "stand-alone": the song tools of `src/mcp/song_workspace_tools.cpp` do act on a workspace when a program binds
one to them, but the server program (`src/mcp/main.cpp`) binds none. Over all parts, 142 statements were checked: 122 right, 15 wrong and 5 unclear.

## Fourth part (2026-12-23)

This part covers Sections 9.1 to 9.4 of the technical report, Sections 8.3 and 10 of the manuscript, and the statements about behaviour in the manuscript's abstract,
introduction and Section 3 that the first three parts did not check. The method is the same: code was read at the commit the paper names, and nothing was built or run.
No planted check was made in this part. The papers were not changed; the texts below are proposals.

**53 statements were checked: 41 right, 8 wrong, 4 unclear.** The list is `C:/GIT/MidiGenesis-tmp/research-r/runs-59/checked.tsv`. Without a commit name, a code reference is to
the pin f30c9b8d; "RC1" is 3190b5597.

### Wrong statements

| No. | Where | What the paper says | What the code shows | Proposed text |
|---|---|---|---|---|
| W16 | M250-251, T343-344 | The MCP server is one stand-alone program that works on copies in memory (the text of today's correction for W9) | There are two MCP programs. `midigenesis_ws_mcp` opens one song workspace (`src/cli_ws/mcp_main.cpp:1-6`, `:97-133`). It reads the song and its history and, with `--grant-propose`, stores a proposal on a new draft branch. W9 and its second reading looked only at `src/mcp/main.cpp` | "The workspace command line, the workspace MCP server (`midigenesis_ws_mcp`), and the studio when a workspace is open, act on one durable song workspace …; the other MCP server (`midigenesis_mcp`) works on read-only copies in memory." In T342-343: "The MCP tool servers run as their own processes" |
| W17 | M181, M716, T1990 | Persistent locks shared by every actor "are design only" | Locks are stored in the workspace and checked at every commit, for every caller (`src/workspace/service.cpp:508-524`). Tests in the repository refuse an agent's edit (`tests/core_standalone/region_locks_check.cpp:289-321`) and an MCP proposal (`mcp_song_workspace_check.cpp:137-144`). The manuscript's own Table 3 says "implemented, tested-repo, tested-X4" (M453) | "Persistent locks are implemented and checked for every actor, with repository tests for an agent and for MCP; X4 tested one command-line principal, so no experiment here shows that they hold against an agent" |
| W18 | M437 | "At the pin the three-way merge is untested" | Repository tests at the pin run it, for example `tests/core_standalone/workspace_history_integration_check.cpp:200-218`, `workspace_selective_merge_check.cpp` and `workspace_merge_conflicts_check.cpp` | "At the pin only repository tests cover the three-way merge" |
| W19 | M437 | "A proposal that is not accepted is not committed" | In a workspace a candidate is committed as a version on a new draft branch before anyone accepts it (`src/workspace/workbench_bridge.cpp:86-102`; MCP `song.propose`, `src/mcp/song_workspace_tools.cpp:156-160`). It cannot reach the main branch by itself (`service.cpp:489-490`) | "A proposal that is not accepted does not reach the main branch (it may stay as a version on a draft branch)" |
| W20 | T2025 | "The model label is kept only on agent patches and approvals" | This is true for the version history. The workspace also stores the model with every provider attempt and every audit record (`include/midigenesis/workspace/store.h:241-272`; `src/workspace/schema/0003_provider_audit.sql`) | "In the version history the model label is kept only on agent patches and approvals; the call records hold it for each request" |
| W21 | M1957-1958 | "The run checks only that the requested and served id strings equal the pin" | The RC1 run program connects to the pinned id (`tests/tools/real_validation.cpp:2570-2573`) and writes the served id to the wire log (`:500`). It does not compare them. Scripts did that afterwards (`trackA-scripts/ta_paid.py`, `provenance`) | "The run asks for the pinned id and records the served id; that the two are equal was checked afterwards from the logs, as strings only" |
| W22 | M376-377, M437 | "promotion to a moved branch uses a three-way merge" | One of the two ways to promote does. When a draft of an autonomous or collaborative session is promoted, the pin takes the whole draft as the new main version (`src/orchestration/collaborative_mode.cpp:212-229`; the studio's button, `src/gui/studio_shell.cpp:986-1002`). Edits made on main after the draft began are then missing from the new main version; they stay in the history. The three-way merge came to this route with MG-834 (c457fa0e92, 2026-12-04) and is in RC1 | "accepting a single candidate on a moved branch uses a three-way merge; at the pin, promoting a whole session draft replaced the main version instead (merged since MG-834, also in RC1)" |
| W23 | T1816-1817 | The bands "are self-calibrated. So they show consistency with the engine's output" | The bands come from 36 short pieces written by fixed rules in the calibration source, not from the song engines (`src/analysis/calibration.cpp:201-218`; `docs/metrics/calibration.md`) | "MidiGenesis's bands are calibrated on the project's own synthetic pieces. So they show consistency with the project's own assumptions about style, not with human practice" |

W17 makes our own claim stronger. It should be read a second time before it is used, together with limitation 11 (M1763): on the evaluated builds any command-line call acts as the
person and can remove a lock.

### Unclear statements

| No. | Where | What the paper says | What was seen | Proposed text |
|---|---|---|---|---|
| U6 | M1939-1940 | The packet tool (render, blinding, loudness) "does not exist on the frozen build" | No program offers one. The RC1 library does have a builder for blinded packages that renders, trims, matches RMS and keeps a separate key (`src/analysis/blind_listening.cpp`, MG-284). Its own note says that it measures no integrated loudness (`:272`) | "The frozen build has a library for blinded packages (MG-284), but no program that runs it and no integrated loudness" |
| U7 | M1944-1945 | Turns per role loop, the role on each send and a budget-token counter "are not in the run records" | True for each loop and each send. The result file does hold the number of calls per role for a song (RC1 `real_validation.cpp:3122-3144`), and the wire log holds the number of turns in each request (`:464`) | Add: "(only the total of calls per role is recorded)" |
| U8 | M1928-1929 | The product's validator, "which the tool arm also calls" | The draft check is offered only with `--rich-tools yes` (RC1 `real_validation.cpp:2021-2024`), as item 11 says | "which the tool arm can also call when the draft check is offered (item 11)" |
| U9 | M1952-1953 | Arm B's "final-turn rule" | No rule of that name was found in the code or the pages searched. What exists is the bound on tool turns (`src/ai/toolloop.cpp:66-71`) | Name the document that defines the rule, or describe it in a few words |

### Sentences that still say what was corrected on 2026-12-23

| Where | What it still says | Proposed text |
|---|---|---|
| M313-314 (caption of Figure 1) | "The song workspace is the single authority for the score", without a condition | "When a song workspace is open, it is the single authority for the score" |
| M1540 | One revisioned workspace stands between a language model and the notes, without a condition (a mild case) | Add "when a workspace is used" |
| T2767, T2790 | The melody metrics read only the first lead track | Add "(the highest pitched track if there is no lead)" |
| M2214 (CS-12) | Songs made with "the product's MCP tools" | "the product's in-process musical tools"; M1951 says that no MCP claim is made for them |

No other sentence was found for "articulation is not measured", for the tuning table written into the file or for "every front end". `mgchart-manuscript.md`,
`docs/lab/paper/README.md` and `docs/lab/paper/handoff.md` contain none of the five old statements. The search used key words, so a sentence in other words could be missed.

### True at the date, not now

M2144 and T2038 give 124 metrics in "the current registry on main, 2026-12-10". That was right on that date. The registry on main now has 153. "The registry of 2026-12-10" would
stay true.

### What was not read in this part

- In Section 8.3, statements that rest on run records or rulings were not checked: orders, key switches, costs, the T2 blocks, exposures, the readiness gaps, and items 24 and 26.
- Section 10.3 is a study plan and has no code to compare. The FluidSynth packet of item 8 in Section 8.3 was not looked for.
- Not counted again: the 360 unlogged calls of X6 and X7, the 76 diagnostic codes without a seeded case, and the numbers of registered tests (78, 13, 5).
- Not checked: whether a build gives the same bytes twice, and whether the HTTP library resends a request.

With this part, 195 statements were checked over all parts: 163 right, 23 wrong and 9 unclear.

## Second reading of the fourth part (research lead, 2026-12-23, 02:06 EST)

I read the code for W16 to W23 again at the pin (and at RC1 for W21 and W22). All eight are wrong as stated and were corrected in both papers without adding or removing a line.

- W16 corrects my own correction of W9: I had looked at one of the two MCP servers only.
- W17: "design only" was old wording, not a ruling. The papers now say that repository tests cover locks for an agent and for MCP, and that no experiment here does.
- W22: the promotion of a whole session draft took the draft as the new main version at the pin; no check in the commit refused it. RC1 merges (`collaborative_mode.cpp:224`).
- U6 to U8 were made precise. U9: no document defines a "final-turn rule", so the text now says what the code does at the bound (`toolloop.cpp`, `tool.loop_limit`).
- The sentences that still had the old text were changed. M2144 and T2038 name their date and stay.
