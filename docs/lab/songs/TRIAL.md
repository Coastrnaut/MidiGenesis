# MGL song trial 1: AI-written melodies vs engine melodies (2026-12-02)

The research lead (Claude Code, acting as the AI songwriter, offline, no provider spend) wrote four songs from
briefs as MGL plans, compiled them with the Release CLI and revised them from the numbers. Each song has two
versions with identical accompaniment: **H**, melody written note by note as THEMEs; **E**, melody from the top
cookbook lead engine with a REGISTER. Reproduce: `python -I docs/lab/songs/build.py out/songs-2026-12-02`.
Seed-1 MIDI files are in [midi/](midi/). Metrics are estimates, not judgements; nobody has listened yet (a blind
set is in `out/listening-songs-2026-12-02/`).

| song (brief) | ver | stepwise | interval entropy | lead strong-beat chord tones | register collisions | gate |
|---|---|---|---|---|---|---|
| lofi_window_seat (lofi study beat) | H | 0.70 | 0.51 | 1.00 | 0.22 | pass |
| | E `antecedent_consequent` | 0.52 | 0.70 | 0.77 | 0.31 | pass |
| pop_paper_planes (upbeat pop, catchy chorus) | H | 0.81 | 0.55 | 0.99 | 0.37 | pass |
| | E `motif_interval_contraction` | 0.62 | 0.64 | 0.69 | 0.37 | pass |
| synthwave_night_drive | H | 0.77 | 0.44 | 1.00 | 0.11 | pass |
| | E `motif_interpolation` | 0.78 | 0.49 | 0.44 | 0.13 | pass |
| folk_hill_road (3/4 fiddle waltz) | H | 0.89 | 0.48 | 1.00 | 0.13 | pass |
| | E `motif_interval_contraction` | 0.72 | 0.62 | 0.49 | 0.09 | pass |

Means over seeds 1-3. **Caveat (found in songs2):** the product melody metrics (stepwise, interval entropy) read only the first LEAD-role track, so for H versions they describe the verse theme only; strong-beat chord tones come from fit.py and cover every lead track. "Strong-beat chord tones" comes from [fit.py](fit.py) (beats 1 and 3 in 4/4, beat 1
otherwise), a lab prototype of a melody-chord fit metric.

## What happened, in order

1. **First drafts of the AI melodies were arpeggios.** Writing chord tones everywhere gave stepwise ~0.30. Rewriting
   with chord tones on strong beats and steps or passing tones on weak eighths raised stepwise to 0.70-0.89 and kept
   strong-beat fit at ~1.0. An AI writing melodies should be told this rule explicitly.
2. **THEMEs loop blindly.** A THEME repeats verbatim through its section at fixed pitch and does not follow the
   harmony. The corpus pop song's 3-bar hook over a 4-bar loop lands on chord tones on only 49% of strong beats.
   Themes must be exactly as long as the harmony loop (or a multiple of it).
3. **Register planning decides clashes.** Setting registers part by part made synthwave clashes worse (0.46 to 0.66);
   a whole-mix layout (bass A1..A2, pad and chords C3..G4, arpeggio A5..A6, lead between) cut them to 0.11.
   Accompaniment engines refuse ranges of about an octave or less (`gen.bad_range`); `bi_*` bass engines need at
   least 15 semitones (`bass_interaction.infeasible`, with a helpful hint).
4. **An engine lead without REGISTER sprawls**: in the corpus pop song `contour_arch` spans MIDI 36-96.
5. **`longform.theme_recurrence` reads 0 for every MGL song**: the metric counts notes tagged with a project motif,
   and the MGL compiler does not tag theme notes (nor register themes as motifs). It should be unknown, and it is in
   the default composite weights, so MGL songs are penalized. Lab note for the Round 5 backlog (R5-E).
6. **Unrealized constructs**: ENERGY ... TO, VARIATION, DEVELOPMENT, VOICING and CADENCE goals are recorded or
   validated but not generated; an AI should not rely on them (the compiler says so in notes).

## Open questions for listening

- Do the AI-written melodies (higher chord fit, more stepwise) sound better than engine melodies, or just safer?
  Folk H at 0.89 stepwise may be too smooth.
- The owner's first ratings (pairs 01-04) agreed with the metrics in only 1 of 3 decisive pairs; the AI should treat
  metrics as guards (gate, collisions, chord fit), not as the goal.

> 2026-12-05: the listening set (`out/listening-songs-2026-12-02/`, its answer key) and the build output
> (`out/songs-2026-12-02/`) were deleted by owner decision (disk cleanup). The committed text and numbers here stand;
> the songs can be rebuilt with `build.py` (new runs keep every song under `out/experiments/`, RP-185).
