# Research: Every song command names the engine that played (MG-4278)

All statements were read in the source of commit 9d1dafc28e.

## Decision 1: the window adds a short notice to the message it shows today

- **Decision**: `gen::engineSwapNotice(swaps, most)` gives one sentence for each of the first `most` swaps and then the number of the others. The
  plan editor, the workbench and the session add it to their message. Without a swap it is empty.
- **Rationale**: the plan editor adds what the pad and bass guard repaired in the same way (`repairedLines`), so a person already reads there.
- **Alternatives**: a dialog (stops the work for something that is no error); only the diagnostics box (nobody looks there after a success).

## Decision 2: the session keeps its notice apart from its status

- **Decision**: the session service keeps the notice of the plan it started from. The panel shows status and notice together. `statusText()` stays as
  it is.
- **Rationale**: the status changes with every step, so a sentence inside it would be gone at once. Other windows copy `statusText()`.

## Decision 3: a staged change carries the list, its stored summary does not

- **Decision**: `ChangePreview` and `SessionProposal` get the list. The panel adds it to the summary cell when it draws the row. The JSON of a session
  gets the list only when there is a swap, and no number.
- **Rationale**: the summary goes into the history of the song. The JSON of a session is compared byte for byte by tests and kept with runs.

## Decision 4: a model hears it without learning more

- **Decision**: a checked or proposed draft gets the list and the number. In the statistics-only scope both are made from the song without notes, and
  each entry holds only part, section, bars, the two engines and "silent". Code, reason and sentence are left out.
- **Rationale**: a reason can hold a pitch ("range 43 to 50"). In that scope two songs that differ only in their notes must get the same answer.

## Decision 5: a flow in several calls keeps what the first call found

- **Decision**: `song create` writes the list and the number into the running record of the flow when the notes are made. Later calls and `song status`
  give them from there.
- **Rationale**: a later call makes no notes, so it cannot find a swap again. A record from before has neither field; then nothing is said.

## Decision 6: several songs, several lists

- **Decision**: seeds of `analyze` give `engine_swaps_by_seed`, one entry per seed with its number. Attempts keep the list in their own entry. Rounds
  and songs of an arm keep it in theirs.

## Decision 7: the callers are found by scanning the source

- **Decision**: a CMake script counts the calls that turn a plan, a request or an edit into notes, for each file under `src` and `tools`, and compares them with a
  table. Each row says how the swap is told, or why there is nobody to tell.
- **Rationale**: it runs without a build and fails for the next forgotten caller. Counting per file also catches a second call in a known file.
- **Alternatives**: `[[nodiscard]]` on the result (all callers use the result; they only ignore the warnings); reading the syntax tree (no such tool here).

## Decision 8: the stored engine is called the asked engine

The ruling of the research session (2026-12-23) keeps both fields. These places read them; "changed" means that the wording changes.

| Place | What it shows | Outcome |
|---|---|---|
| `core/engine_record.h`, `mgl/engine_coverage.h`, `.cpp` | comments and the list of engines with their bars | changed: "asked" |
| `score.summary` (`inspection_tools.cpp`) | `engine`, `engines` of a track | changed: description and schema |
| `arrangement.*` (`arrangement_tools.cpp`) | `engine` of a role | changed: description |
| `midigenesis generate` (`main.cpp`) | `strategy=` | changed: names both engines |
| manifest of a package (`package.cpp`) | `engines` | comment only; the file is hashed |
| `recipes.cpp`, `score.cpp`, `context_compression.cpp`, `history_manifest.cpp` | the stored name, passed on | no wording says that it played |
| `mgl_editor.cpp`, `mgl_cli.cpp`, `plan_card.cpp`, `ai.cpp`, `genre_specialist.cpp` | the engine of the plan | is the asked engine and called so by its place |
| `version_diff.cpp`, `chart_refresh.cpp`, `findings_repair.cpp`, `contextual_actions.cpp` | compare or copy the field | no wording |
| `selective_merge.cpp`, `merge_numbers.cpp`, `variant_jobs.cpp`, `part_proposals.cpp`, `track_ops.cpp`, `edit.cpp`, `stale_edit.cpp`, `revision_arms.cpp` | carry the field along | no wording |
| mgl/preview.cpp, shown by mgl_editor.cpp | engine of a part that is kept, changed or removed | "engine=": the stored or planned engine; no wording says that it played |
| album_cues.cpp, chart_patch.cpp, full_song_workflow.cpp, evolution.cpp, metamorphic_relations.cpp, memory_budget.cpp | copy, compare, count or ask it again | no wording |
| `studio_part.cpp` | an engine that the command runs itself | it did play |
| `decompiler.cpp:386` | counts the stored engine ("{n} recorded engine(s) are not re-run; their notes are kept exactly", :65) | unchanged; no wording says that it played |
| `mgl/transaction.cpp:380`, `:419` | carries the bars along when a section is written again (engineBars) | no wording |
| `core/score.h:58` | the field's own comment, "generator/engine that produced this track" | to be changed: "the engine that was asked for" (FR-015; not done yet) |
| `hook_checks.cpp`, `listening.cpp` | slot of an experiment, file of a blind session | no wording |

## Finding: a check with one seed stands before four of the places

`mgl::checkPlan` compiles a plan once with seed 1 and without another engine as help. The plan editor, `studio plan diff` and `apply`, `studio song create` and
`mgl fix-preview` call it first, so a plan with `bass_walking` in seven semitones is refused there, with the engine named. A swap reaches them
only when the engine works with seed 1 and fails with the chosen seed.

This happens. All 299 engines were tried with the program of 9ad061f557: 589 plans, 266 refused by the check, 322 never swapped with the seeds
2, 3, 5, 8 and 13, and one did: `expect_phrase_arch` in C4..D5. With two sections of four bars it fails with the seeds 2 and 3 in section B and
with seed 4 in section A, and `contour_arch` plays. `studio plan apply --seed 3` of that program answers with success and an empty list of
warnings. The tests of these places use this plan.

The workbench, the session, `studio analyze --seeds` (after an import), the receipts of edits, batch, reproduce, compose, contrast, effects and the
commands of the lab have no such check; there the plan with seven semitones is used.

## Finding: a plan read as a song

`ws::readLegacy` plays a plan when a command gets one as its song. It gave the warnings of the compiler in words. `studio` commands with `--input` and
`midigenesis_ws import` show them. `studio analyze seeds` and the lab commands threw them away; now they give the list. The two `album add-track`
commands threw them away too; that is repaired by MG-4262, so nothing is changed there here.

## Open: the number in commands that experiments call

`studio plan apply` is called by E05 and E08, `studio song create` by E42 and E65 and by the robustness run. They read single named fields, so these commands
give the number (Clarifications). MG-4262 leaves it out where an experiment records the whole answer. The lead decides if the same holds here.

## Places with nobody to tell

- **Adherence check** (`adherence_instrument.cpp`): plays a plan to know its bars and chords; the notes are thrown away and no engine is named.
- **Benchmark of running times** (`studio_bench.cpp`): fixed plans; the answer holds times.
- **`composeRouted`** (`ai.cpp`) and **`runBatchExport`** (`library.cpp`): only tests call them. They hand the list out so that the first real caller has it.
- **One-cell motif edit** (`melody_tools.cpp`): lays a theme again; no engine is asked, so no swap can come from it.
- Reading a plan back, checks of the language (`decompiler`, `grammar_fuzz`, `robustness`, `roundtrip_check`, `diagnostic_census`, `value_ranges`,
  `section_activity`), and fixtures for research: the song is compared or measured and then dropped.

## Answers of experiments: the list, never the number

`studio lab critique-loop` (E56), `studio critique consistency` (E48), `studio analyze seeds`, the other lab commands that read a plan as a song (`plant`,
`detect`, `rank`, `critic-ablation`, `qd`, `seam-table`), revision arms, album arm with a shared bible. MG-4274 lists four more: cells of the
offline benchmark, job records of a campaign and of a staged campaign, `studio lab arm` (E57, E63).
