# MIDI lane: frozen baseline vs optimised build (draft, 2026-12-10)

Status: draft for the owner through the PM. Exploratory, not RC1, not an RC1 entry, not pooled with RC1. Nothing
runs until the protocol is frozen by research, the lead's wrapper is reviewed and the owner's spend words are
recorded as a deviation entry in the lead session.

Owner, PM session, 09:38 EST (relayed verbatim): "...create enough midis from the frozen build for evidence for the
experiments, then focus on the rest of the funding for creating the best possible midis with extra adjust token
conext limit length and tool call count and repair attmeps so the midi files are better. focus the funding on
comparing the baseline frozen midis to the optimized build..."

## 1. The frozen baseline already exists

Process counts from MidiGenesis-out/midi (song folders only, no content read), 2026-12-10 ~09:40 EST: M1c-1..10,
M2, M3 and M4 hold 127 distinct brief-seed song attempts on the frozen build, over the 20 briefs of
m-batch-briefs-v1.txt and seed labels 1-7 (M2 s1-s3, M3 s4-s5, M4 s6-s7, M1c the single-brief batches).

For a paired comparison the baseline needs the same briefs and seeds as the optimised arm, not more songs. **20
briefs x seeds 4 and 5 (M3, 40 attempts) is the baseline.** No further frozen MIDI runs are needed for this
comparison; M4 and plan16k finish as planned and are reported as frozen-lane production, not as baseline cells.

## 2. Comparison design

- **Arms.** F = the frozen build's recorded M3 songs (no new spend). O = one optimised preset on the optimised build,
  same 20 briefs, same seed labels 4 and 5, same aisong options otherwise. O's settings are fixed before any O song
  runs: the most generous values the build allows within the per-song cap (session output tokens, role max tokens,
  role tool turns, and repair attempts if the v2 build adds them). One preset, not a search, so the comparison has
  one contrast.
- **Primary (process).** Paired completion: a song is complete when aisong ends rc 0 with a committed song. O minus F
  over the 40 brief-seed pairs, 90% paired Newcombe interval (Newcombe 1998, method 10, as published).
- **Guards (reported, never used to pick a winner).** Validator pass; length and section count within the brief's
  stated form; lock violations 0; tool loop-limit and truncated-answer counts; repairs used; USD per song (mean,
  max); wall time per song.
- **Quality.** Metrics are guards, not quality judgements, and research writes no listening claim. The owner may
  listen blind: research prepares a randomised pair set (F and O of the same brief-seed, order randomised, answer key
  kept outside the listening folder) and records only the owner's stated preferences.
- **Size and cost.** 40 O songs. At the T2 dry-run worst cases the lead logs, research computes the cap as
  C = S + min(40 x W_song, cap) before the owner's spend words.
- **Production after the comparison.** Funding left after O goes to "best possible MIDIs" on the optimised build with
  the same preset on new briefs. That is production, labelled as such, and makes no comparative claim.

## 3. T1b, T2 and RR

- **RR (research share, evidence lane):** keep. It replicates RC1 bench and aisong results and is independent of the
  MIDI lane.
- **T2 (reserve share, role tokens x tool turns, 96 rows):** keep, but shrink if funding is short. It is the
  settings study on the optimised build, so it should run first. Its result may inform only the *next* preset, never
  O's: O's preset is fixed in advance, and choosing it from T2's winners would bias the comparison (winner's curse).
- **T1b (bench tools@6 vs @12, frozen build):** keep as is (small, 120.00 cap); it answers the tool-iteration
  question that O's preset depends on for bench-style work.

## 4. Running two lanes at once

The frozen binary takes a machine-wide key-ring lock (real_validation.cpp:4718/:4935), so two paid runs of the same
binary cannot overlap. Running the optimised build beside a frozen line is allowed for this exploratory lane only if:
the two use disjoint keys; each has its own spend file and share; the credit gate counts both (800 - ring-gap - ring
spent since 22:45 summed over both rings); neither runs in Sunday's quiet window; and every run log names the other
lane's line running at its start and end.
