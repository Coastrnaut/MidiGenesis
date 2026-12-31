# Research: MG-4274

Read on main at 496b67fb6a. The places come from the research session's pages `engine-swap-in-results.md` and `false-success-mcp.md`
(branch research/paper); each was looked up again, because the line numbers there are older.

## Decision 1: read the rows, not the warning text

- **Decision**: build the list from the compiler's fallback rows (`FamilyCounts::fallbacks`) and from `ComposeReport::fallbacks`. Add to a row
  what is missing: the bars and the reason text.
- **Rationale**: the rows are made in the same line of code as the warning, so they cannot differ from it, and no text has to be cut apart.
- **Alternatives considered**: reading the warning text (breaks with every change of words); passing on all warnings (an answer without a swap
  would change, and other warnings are not false success).

## Decision 2: the list is absent without a swap, the number is always there

- **Decision**: the writer adds `engine_swap_count` always, and `engine_swaps` only when the list is not empty (ruling of the research session,
  2026-12-23). A caller uses it only where it looked for swaps.
- **Rationale**: with an absent list alone, "no swap" and "not reported" look the same. One small number costs less than an empty list.
- **Alternatives considered**: no number (the earlier default, refused by the ruling); the separate total for a shortened list
  (`engine_swaps_total`, dropped, because the number already says it).

## Decision 2b: pinned results keep the list alone

| Result | Why it does not get the number |
| --- | --- |
| cells of the offline benchmark (`mg-comparative-benchmark/1`) | the committed report is written again from itself and compared; frozen cells |
| `jobs/<id>/result.json` of a campaign | campaign record |
| `jobs/<id>/evolve.json` of a staged campaign | campaign record; a stage reads it again |
| result of `studio lab arm` | read by the registered experiments E57 and E63 |

- The run log of `studio auto` is not on this list: no test and no experiment pins a log of best of n (E29 uses single runs and says why).
  The other kinds of autonomous runs get no number, because they do not look for swaps (MG-4262).

## Decision 3: an edit owns only the bars it wrote

- **Decision**: `regenerate_phrase` compiles the whole plan again and copies some bars. Only the swaps in these bars are kept, cut to them. A
  later step of the same edit writes over the entry of an earlier one.
- **Rationale**: else an edit of the lead would report the bass.
- **Alternatives considered**: all swaps of the internal compile (names parts the edit never touched).

## Decision 4: the evolution takes swaps along

- **Decision**: a crossing takes each section with its notes and its swaps from the same parent. The change "write this part again" runs the
  named engine itself, without a replacement, so it removes the swap in its section. Other changes keep it.
- **Rationale**: the list then always describes the notes that are there.
- **Alternatives considered**: marking only the first batch (wrong after the first crossing).

## Decision 5: what is saved in a song stays

- **Decision**: the song's own text `engine.<track>` keeps the asked engine. The report's `engines` names the one that played.
- **Rationale**: the text is part of the hash of a saved song. The report is not saved. The research session confirmed this on 2026-12-23: the
  text stays and means the asked engine.
- **Alternatives considered**: changing the text, or adding a second one (both change the hash of new songs with a swap).
- **Pinned**: two plans, one with a swap in section B only (`af_ground_bass`, two bars) and one without, were made with the program of 9ad061f557,
  twice each with the same result. Their song hashes are in the tests.

## Decision 6: which places are real

| Place | Finding |
| --- | --- |
| tools that compile or edit | real: open_project, create_song, revise_song, commit_song, candidate.create, edit.preview, edit.apply, generator.apply, rhythm.apply, mgl.compile_candidate (it gave a number of warnings only) |
| song.compose_draft | real, missed at first, found by the independent reader: it threw the generator's report away (decision 8) |
| generator.apply with `context` | not affected: this way runs the named engine directly and gives an error when it cannot |
| arrangement.apply, harmony.apply, melody.apply_motif | not affected: they let no engine write notes |
| best of n (`studio auto run`) | real |
| the search tool (`evolve.search`) | real; its own file, not evolution.cpp |
| evolution.cpp | real in the first batch; the change "write again" runs the engine directly and is not affected |
| comparative_benchmark.cpp | real for the arms A0 and A3; the compile calls (A1, A2 and the model arms) turn the replacement off and are not affected |
| lab_commands.cpp | real |
| song.cpp, the report's `engines` | real |

## Decision 7: pinned files

- The committed benchmark report is checked by its cells' note hash, outcome values and number of evaluations. None of them changes, and the
  report is written again from itself without the new field, so its bytes stay.
- None of the 60 presets has a swap at the seeds 1 and 2026 (run with the shared build of 9ad061f557). The pinned songs of the presets stay.
- The list of tool descriptions (`tools.catalog.txt`) holds a hash for each tool, with its answer description. The eleven tools of that list with the new field
  change there. It is renewed with `cmake/goldens_update.cmake`, class `mcp`, as for every earlier change of a tool; that needs a build.
  song.compose_draft is not in that list; the pinned survey of the tools (census.golden.json) holds the hash of the question only.

## Decision 8: the whole-song draft

- **Decision**: the workflow behind `song.compose_draft` keeps the generator's report. Its list starts with the swaps of the made song, without the
  bars that were not written or that a language model wrote, and each kept review round writes its bars over. The tool gives the list and the number.
- **Rationale**: the tool answers "success" for a whole song. A review round writes a phrase again with the engine of the plan, so it can remove a
  swap or bring a new one; the list must describe the proposal.
- **It happens with today's presets**: 59 presets were run with the program of 9ad061f557, seed 7, in the forms `A:8,B:2`, `A:1,B:4` and `A:3,B:5`
  (177 songs). A section of one bar brings a swap in 23 presets, `baroque_fugue` also in sections of two and three bars, `trip_hop` in one of
  three. So the test needs no planted engine: `baroque_fugue`, `A:8,B:2`, seed 7.
- **Pinned**: the content hashes of three drafts (swapped, plain, and swapped with review rounds) come from the same program; each was
  made at least twice in different workspaces with the same result. The answers are in red-4274-compose-draft.log.
- **Alternatives considered**: replaying the kept rounds after the review (a second compile for each round); the made song's list alone (wrong after
  a kept round).
- **Left out**: `midigenesis_ws compose` prints the same workflow; it belongs to MG-4278 and reads the same list.

## Decision 9: the offline benchmark has no entry point of its own

- **Decision**: `bench::runBenchmark` (src/evolution/comparative_benchmark.cpp) stays behind the developer tool tests/tools/compare_tool.cpp,
  which writes the committed report. No command is added for it.
- **Rationale**: it compares ways of making songs for the project's own pinned report. A person compares them with `studio lab`
  (`labcmd::runArm` and `labcmd::replayA0`, called by src/cli/studio/studio_lab.cpp), and that record gives the swaps of each song.
- **What follows for FR-008 and SC-001**: the "way a person would" is `studio lab`. The cells of the benchmark are tested through the
  function itself.
