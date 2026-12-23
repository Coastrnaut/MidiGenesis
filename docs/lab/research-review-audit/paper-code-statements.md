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
