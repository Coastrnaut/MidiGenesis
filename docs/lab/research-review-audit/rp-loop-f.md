# Research loop group f: form, motifs, phrases and transitions (2026-12-22)

Fifteen items, one row each in `rp-loop-f.tsv`. Code was read on main 39b9708eaf; nothing was run. Results: 7
needs-engineering, 4 covered, 2 needs-run, 1 duplicate, 1 met.

**Main finding.** Most of what these items asked for is built. Two things are left: several finished reports cannot be
reached by a person or by the AI, and the motif finder misses one common kind of return.

## Engineering tasks (none has an MG id today)

Existing reports, and every metric the CHART reads, stay unchanged; new readings are added beside them.

**ENG-1. Find returns moved along the scale (RP-534; also RP-571, RP-610, RP-728).**
`src/analysis/metric_development.cpp:315` and `:365` need the same semitone shift on every note. In C major, C D E F moved up
two steps is E F G A: shifts of 4, 3, 3 and 4. That is no full match, only a two-note fragment. The product writes such
returns itself (`TRANSFORM DIATONIC`, `src/mgl/motif.cpp:92-99`), and `studio melody recurrence` does find them, so two
reports on one song can disagree. The theme search and `studio album motif-map` use the same detector.
Change: an option, off by default, that also compares scale steps and names the kind `scale_shifted`. Measure the
false-positive rate again with the option on.
Test: a theme and its `DIATONIC 2` return are found as `scale_shifted`; a return with one wrong step is not; without the
option the report bytes are unchanged. Planted failure: the option is ignored and the return is reported as a fragment.

**ENG-2. Tell a return from a loop (RP-535).** `src/analysis/hook_recurrence.cpp:517-526` counts every place after the
first as a return: a hook in bars 1-2 and again in 3-4 is "found in bars 3-4".
Change: each entry says whether at least one full bar of other notes in the same part was heard in between; a rest alone
is reported apart.
Test: hook, contrast, hook is a return after contrast; hook, hook, hook is repeats only; hook, silence, hook is "after
rest". Planted failure: the old rule, which calls the loop a return.

**ENG-3. Chance rate beside every recurrence rate (RP-571).** `src/analysis/hook_recurrence.cpp`, `theme_check.cpp` and
`src/evolution/lab_commands.cpp` (`studio lab detect`) give no chance figure; `src/analysis/album/album_motif_map.cpp` does.
Change: reuse the album map's seeded draw and show rate, chance rate, draws and seed.
Test: a song with a planted theme is above chance; one without it stays inside the band; same seed, same bytes. Planted
failure: the chance rate is fixed at 0.

**ENG-4. Give three finished reports a command and a read-only MCP tool (RP-609, RP-749).** `inferForm`
(`src/analysis/form_inference.cpp:43`), `searchTheme` (`src/analysis/theme_search.cpp:56`) and `renderRuleReport`
(`include/midigenesis/generators/engine_rules.h`) have no caller outside their own files. Their specs (2029, 1480, 2128) leave the
command to a later id, and none was allocated. MG-3875 covers only the studio form strip.
Test: each route returns the library's result for a fixed song; A B A with the last A a tone higher shows letter A and +2.
Planted failure: the route reads the section labels, so renaming a label changes the result.

**ENG-5. Show how regenerated bars join the kept bars (RP-622, RP-216).** `joinDiagnostic`
(`src/generators/region_context.cpp:170`) has no caller in the product. MG-2062 AC-1 (pending) names the seam jump only.
Change: put it on each version from `studio part alternatives`, and add density step and shared chord tones at both edges.
Test: a planted leap of 11 semitones at the end shows 11; a region at the song start shows "unknown" there, never 0.
Planted failure: only the entry edge is measured.

**ENG-6. Fills that read both neighbours (RP-536; lowest priority).** The boundary step reads no notes of either section
(`include/midigenesis/generators/transition_generation.h:41-42`), and the fill before a section is always `pc_tom_fill`
(`src/arrange/section_fill.cpp:14`). Change: an opt-in mode sets fill density from the bars on both sides, without calling the
seam measures. Test: a dense and a sparse next section give different fills, with a copy of the previous bar reported as
baseline. Planted failure: the next section is ignored. E17 found no difference for the boundary-aware melody, so claim only
that the rule is applied.

**Small notes.**
- `src/analysis/metric_style.cpp:208-219` says no metric computes the structure indicator, melodic anchoring, beat
  synchronisation, swing ratio or section repeats. MG-1248 to MG-1253 added measures for them
  (`src/analysis/metric_literature.cpp:356-390`). "Definitions differ" may stay; "no registry metric" is out of date.
- The techno, lofi_hiphop and trap score profiles reward repeated bars with no upper limit
  (`src/analysis/analysis.cpp:728`, `:741`, `:743`, `:879-880`). MG-1466 or MG-2047 should name these lines.
- MG-1270, MG-1400 and MG-1409 have code and tests on main but are pending in the ledger.

## Run protocols (offline, no model calls, 0 USD)

**P-216 (RP-216).** Use `after-t6/rp216-context-aware-regeneration.md` as fixed: 4 album fixtures at seed 7200, 24 regions,
seeds 7201 to 7205, 120 pairs. Per pair: `studio part alternatives --track ID --start-bar A --end-bar B --n 1 --seed N`, then the
same with `--context`. First add a dated note with the program's sha256 and, if MG-1062 is not there, "arm B is MG-1061
context only". Valid when the planted joins read 0 and 11 and no locked note changes. Report medians and counts only.

**P-641 (RP-641).** Write seven plans and commit their sha256 before the run: C major, 110 bpm, three sections of 4 bars,
harmony `C | F | G | C`, a `bass_root_fifth` bass and a LEAD with 4-bar themes of eight half notes. M, N and P share no
three-interval pattern.

| Song | LEAD by section | Expected from the notes |
|---|---|---|
| 1 literal | M, N, M | return in bars 9-12 |
| 2 shifted | M, N, M `TRANSPOSE 5` | return in bars 9-12 |
| 3 scale step | M, N, M `DIATONIC 2` | return in bars 9-12 |
| 4 decoy | M, N, P; sections 1 and 3 typed CHORUS | no return |
| 5 loop | M, M, M | repeats, no return after contrast |
| 6 rising | as 1, plus a pad in section 3 | density rises at bar 9 |
| 7 withheld | as 1, LEAD muted in section 3 | no return; density falls at bar 9 |

Per song: `studio melody recurrence --input S.mgl --json` and `studio lab detect --song S.mgl --detector motif --motif-track LEAD
--motif-bar 1 --motif-bars 4 --json`. For songs 6 and 7 also `studio lab seam-table --input S.mgl --seeds 1,2,3 --mode default
--json`, field `density_step_signed`. Total: 16 commands. Pass rule: every report agrees with the last column; each miss is
named. Expected by reading, before ENG-1 and ENG-2: `lab detect` misses song 3 and `melody recurrence` calls song 5 a return.

## Not checked

- No command was run; command forms were read from code and tests. Tests were read in part, not executed.
- "No caller" is a text search over `src/`, `include/`, `tools/`, `apps/` and `examples/` on main.
- "No id" is a word search over all 3,922 ledger entries; an entry in other words could be missed.
- The manuscript was searched only for motif, recurrence, loop and structure wording. No wrong statement was found there.
