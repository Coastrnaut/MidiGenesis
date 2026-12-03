# MG-621 follow-up: phrase_sentence under chord_snap (research proposal)

Research lab, 2026-12-03. Offline, symbolic metrics only. **Nobody listened to any of these outputs.** No product files
changed, no provider calls, no LM Studio. This is a proposal for the engineering session; it stays backlog until
engineering takes it.

## Problem

MG-621 acceptance: with `PARAM chord_snap = 1` each chord-blind lead engine, at its defaults, must put at least 0.85 of
its strong-beat notes on chord tones and keep `melody.motif_recurrence` at 0.7 or more. Snap off must stay
byte-identical. After the D8 statement snap (specs/621-.../research.md), `phrase_sentence` reaches 0.884 chord tones but
only 0.481 recurrence. Engineering's diagnosis: every 8-bar sentence draws new material, so only the basic idea and its
repetition recur by design.

## Method

- Binary: a copy of `.claude/worktrees/slot-6/build/windows-msvc/Release/midigenesis.exe` (the D8 build that produced
  `.autonomy/evidence/MG-621/measure_snap.txt`; its `catalog phrase_sentence` lists `chord_snap`).
  sha256 `3a4e603479016775b91b5f22b5536419ac40560873719133524b352f85c7d9c2`. The copy ran from a scratch folder.
- Songs, plan surgery, seeds and metrics are the same as `measure_snap.py`. There are four lab songs
  (`docs/lab/songs/*_E.mgl`: folk 3/4, lofi, pop, synthwave) and seeds 1-3. Strong-beat chord tones use the `fit.py`
  rule, and `melody.*` comes from `midigenesis analyze`.
- Reproduction (before any variant). All four engineering rows were reproduced exactly:

  | row | ours (CT / rec.) | measure_snap.txt |
  |---|---|---|
  | defaults, snap 0 | 0.499 / 0.702 | 0.499 / 0.702 |
  | defaults, snap 1 | 0.884 / 0.481 | 0.884 / 0.481 |
  | unit_bars 4, snap 0 | 0.542 / 0.786 | 0.542 / 0.786 |
  | unit_bars 4, snap 1 | 0.985 / 0.651 | 0.985 / 0.651 |

- Variants are emulated without changing the engine. `sentence_lab.py` takes the real `phrase_sentence` output. It
  segments every lead section into sentences the way the engine builds them: one `realize()` per 4u bars from the
  section's first bar, with units BI [0,u), REP [u,2u), F1/F2 the two halves of [2u,3u), the approach line [3u,4u-1)
  and the cadence bar. It then rewrites only the lead notes and keeps the engine's own rhythm cells, register and chord
  map. It writes a new `.mgproj` with the content hash recomputed and rescores it with the same CLI `analyze` and
  strong-beat rule. A Python mirror of the 4-gram metric matches the CLI on all 384 scored projects.
- Extra columns:
  - **design rec.**: the share of lead notes inside a statement (3 or more notes) whose semitone interval sequence
    occurs contiguously in an earlier statement.
  - **longest repeat**: the longest span repeated exactly (pitch interval, inter-onset interval and duration), measured
    in bars.
  - **bar copies**: the share of bars that copy an earlier bar exactly.
  - **max consecutive copies**: the longest run of bars that each copy the bar before. This is the guard against
    looping.

## Variants

- **B**: the continuation is fragments of the sentence's own basic idea (its first half, as `fragmentOf` does now).
  Each fragment is re-placed by one whole-statement shift chosen for strong-beat chord tones. **Bplus** adds a third
  fragment in place of the free approach line.
- **A**: every later sentence restates the presentation (BI + REP) of the first sentence of its group. Each statement
  takes one whole-statement shift, and the continuation stays new. The group is the section type (`A`, cross-section)
  or the section itself (`A-sec`, within one engine call).
- **C**: A + Bplus. The fragments are cut from the shared basic idea, so the continuation recurs too. `C` is
  cross-section and `C-sec` is within one section.
- **D**: C built from the snap-off (raw) material, whose basic idea is first fitted to its own chords and then repeated
  by whole shifts. **Dafter**: C from raw material with exact shifts, then a plain strong-beat snap afterwards.
  **Cafter-sec**: the same within one section.
- **J / J-sec / J2**: the engine's D8 joint fit widened to every statement of the shared material across the song
  (`J`) or the section (`J-sec`): one exact shift per statement plus per-note changes shared by all statements. `J2`
  is J without the third fragment.
- **Shift modes (question E)**:
  - *exact*: a semitone transposition in -12..12 that keeps every note in the scale. Semitone 4-grams are preserved
    exactly.
  - *diatonic*: a scale-step shift in -3..3 (chromatic-within-scale).
  - *hybrid*: exact when it reaches the best diatonic chord-tone count, otherwise diatonic.
  - Every mode keeps all notes in the register. Fragments never repeat the previous fragment's pitches verbatim (no bar
    loop). The cadence goal keeps its pitch class, is re-voiced nearest to the previous note, and the note before it
    becomes the scale step next to the goal (the engine's `cadenceNote` rule).

## Results (4 songs x seeds 1-3, 12 runs per row)

| row | strong CT mean | strong CT min song | motif rec. | stepwise | int. entropy | design rec. | longest repeat (bars, max) | bar copies | max consecutive copies |
|---|---|---|---|---|---|---|---|---|---|
| engine unit_bars 2 snap 0 | 0.499 | 0.448 | 0.702 | 0.649 | 0.644 | 0.456 | 2.3 | 0.530 | 0 |
| engine unit_bars 2 snap 1 | 0.884 | 0.734 | 0.481 | 0.588 | 0.742 | 0.352 | 2.2 | 0.411 | 0 |
| engine unit_bars 4 snap 0 | 0.542 | 0.493 | 0.786 | 0.651 | 0.665 | 0.408 | 4.3 | 0.504 | 1 |
| engine unit_bars 4 snap 1 | 0.985 | 0.969 | 0.651 | 0.621 | 0.722 | 0.303 | 4.3 | 0.402 | 1 |
| B (exact) | 0.864 | 0.731 | 0.628 | 0.582 | 0.749 | 0.553 | 2.2 | 0.508 | 1 |
| B (diatonic) | 0.916 | 0.795 | 0.590 | 0.587 | 0.744 | 0.430 | 2.2 | 0.480 | 0 |
| B (hybrid) | 0.916 | 0.795 | 0.602 | 0.586 | 0.745 | 0.486 | 2.2 | 0.481 | 1 |
| Bplus (exact) | 0.844 | 0.691 | 0.622 | 0.566 | 0.752 | 0.600 | 2.2 | 0.488 | 2 |
| Bplus (hybrid) | 0.911 | 0.787 | 0.573 | 0.568 | 0.749 | 0.531 | 2.2 | 0.469 | 1 |
| A (exact) | 0.893 | 0.772 | 0.661 | 0.616 | 0.705 | 0.548 | 10.1 | 0.570 | 0 |
| A (diatonic) | 0.917 | 0.820 | 0.656 | 0.613 | 0.705 | 0.530 | 10.1 | 0.559 | 0 |
| A (hybrid) | 0.917 | 0.820 | 0.656 | 0.611 | 0.706 | 0.533 | 10.1 | 0.559 | 0 |
| A-sec (exact) | 0.890 | 0.760 | 0.579 | 0.598 | 0.722 | 0.467 | 6.5 | 0.503 | 0 |
| A-sec (diatonic) | 0.912 | 0.818 | 0.573 | 0.597 | 0.723 | 0.439 | 6.5 | 0.485 | 0 |
| A-sec (hybrid) | 0.912 | 0.818 | 0.572 | 0.596 | 0.723 | 0.444 | 6.5 | 0.485 | 0 |
| C (exact) | 0.849 | 0.733 | 0.975 | 0.576 | 0.697 | 0.859 | 36.2 | 0.832 | 2 |
| C (diatonic) | 0.936 | 0.853 | 0.971 | 0.579 | 0.694 | 0.803 | 36.2 | 0.812 | 0 |
| **C (hybrid)** | **0.936** | **0.853** | **0.970** | 0.585 | 0.687 | 0.823 | 36.2 | 0.818 | 0 |
| C-sec (exact) | 0.858 | 0.743 | 0.874 | 0.570 | 0.724 | 0.762 | 8.1 | 0.682 | 2 |
| C-sec (diatonic) | 0.938 | 0.865 | 0.869 | 0.576 | 0.724 | 0.660 | 8.3 | 0.660 | 0 |
| **C-sec (hybrid)** | **0.938** | **0.865** | **0.869** | 0.575 | 0.722 | 0.704 | 9.0 | 0.663 | 1 |
| D (exact) | 0.741 | 0.705 | 0.979 | 0.576 | 0.666 | 0.861 | 36.1 | 0.826 | 2 |
| D (diatonic) | 0.912 | 0.837 | 0.976 | 0.580 | 0.679 | 0.772 | 36.1 | 0.790 | 0 |
| Dafter (exact) | 1.000 | 1.000 | 0.971 | 0.555 | 0.686 | 0.767 | 36.1 | 0.773 | 0 |
| Cafter-sec (exact) | 1.000 | 1.000 | 0.827 | 0.544 | 0.717 | 0.572 | 9.0 | 0.560 | 1 |
| J (exact) | 0.819 | 0.789 | 0.982 | 0.565 | 0.645 | 0.858 | 36.1 | 0.838 | 2 |
| J-sec (exact) | 0.846 | 0.812 | 0.887 | 0.553 | 0.718 | 0.757 | 9.0 | 0.693 | 2 |
| J2 (exact) | 0.799 | 0.696 | 0.914 | 0.598 | 0.671 | 0.768 | 34.0 | 0.797 | 1 |
| B (hybrid), unit_bars 4 | 0.977 | 0.963 | 0.784 | 0.620 | 0.708 | 0.463 | 4.3 | 0.490 | 1 |
| Bplus (hybrid), unit_bars 4 | 0.975 | 0.960 | 0.771 | 0.591 | 0.707 | 0.525 | 4.3 | 0.519 | 0 |
| C (hybrid), unit_bars 4 | 0.976 | 0.964 | 0.978 | 0.616 | 0.673 | 0.753 | 36.1 | 0.762 | 0 |
| C-sec (hybrid), unit_bars 4 | 0.976 | 0.964 | 0.770 | 0.591 | 0.707 | 0.525 | 4.3 | 0.519 | 0 |

These are per-run minima of the recommended rows. C-sec (hybrid): strong CT 0.836 (synthwave, seed 1), motif
recurrence 0.805. C (hybrid): strong CT 0.767, motif recurrence 0.924. Per song, C-sec (hybrid) gives CT / recurrence
of: folk 1.000 / 0.886, lofi 0.992 / 0.839, pop 0.895 / 0.838 and synthwave 0.865 / 0.912.

### Findings

1. **The gap is across sentences, not inside one.** Better fragmentation alone (B, Bplus) lifts recurrence only to
   0.57-0.63. Reusing the presentation alone (A, A-sec) gives 0.57-0.66. Only the combination clears 0.7: C-sec gives
   0.869 and C gives 0.970. In C, the continuation fragments come from the reused basic idea, so they recur too.
2. **Exact and diatonic shifts (question E).** Exact transposition that stays in the scale has few legal values (0 and
   ±12, sometimes ±5 or ±7), so chord tones drop: C-sec exact gives 0.858 with a min song of 0.743, below the 0.85 the
   per-song guard needs. Diatonic shifts reach 0.938 / 0.865 and cost almost no recurrence (0.869 vs 0.874). The
   reason is that the same material over the same harmony takes the same shift, so its 4-grams still recur. Hybrid
   mode (exact on ties) matches diatonic on chord tones and recovers design recurrence (0.704 vs 0.660). Use hybrid.
3. **Chord-aware material vs snapping afterwards (question D).** Fitting the basic idea once to its first chords and
   then using exact shifts (D exact, 0.741) is worse than the existing D8 fit plus hybrid shifts. Snapping after reuse
   (Dafter, Cafter-sec) reaches 1.0 chord tones with recurrence 0.971 / 0.827, but it breaks the designed restatements
   (design rec. 0.57-0.77). Snapping afterwards is viable only because material is repeated over repeated chords. The
   joint per-note fit across every statement (J, J-sec) misses 0.85, because one note cannot suit every chord.
4. **No degenerate looping.** C-sec (hybrid) has its longest exact repeat at 9 bars, and at most one bar ever copies
   the bar before (one run: synthwave seed 1). C (hybrid) has no consecutive copy, and its 36-bar repeat is verse 2
   restating verse 1 plus the pre-chorus and chorus. That is the same profile as the AI-written theme songs (see the
   guard section), whose repeats run 16-36 bars with bar copies of 0.75-0.875.
5. **Melodic side effects.** Stepwise motion falls from 0.649 (snap off) to 0.575 and interval entropy rises from 0.644
   to 0.722, because strong-beat chord tones turn some steps into thirds and fourths. D8 already shows this (0.588 /
   0.742). C-sec does not make it worse.

## Recommendation: "sentence theme reuse" under chord_snap = 1 (variant C-sec, hybrid shifts)

Implement C-sec now. It is engine-local, so there are no compiler or `StrategyInput` changes. Keep C (cross-section)
as a follow-up that needs a song-level theme stream.

### Algorithm sketch for `phrase_architecture.cpp` (all of it only when `r.snap`)

1. **Shared material per engine call.** The strategy lambda already loops `realize()` over the sentences of one
   section. Under snap:
   - Pass a `SharedTheme*` (a `Material m0`, its D8 `shift[0]` / `delta[0]`, and the realised basic-idea notes
     relative to the sentence start) into `realize()`.
   - The first sentence draws `m0`, `m1` and `m2` as now, runs the existing D8 per-material fit, and stores
     `m0 + shift + delta` (the realised BI pitches, relative onsets and durations) in the shared theme.
   - Later sentences still call `makeMaterial` three times, so the random draws stay aligned, but they use the shared
     BI cell instead of their own `m0`.
2. **Statement placement (per statement, not per material).**
   - Place each presentation statement (BI at `s`, REP at `s+u`) with the shared cell.
   - Score shifts:
     - exact transpositions t in -12..12 where every note stays in the scale and in [low, high];
     - diatonic shifts k in -3..3 (`degreeToPitch` on degree + k, keeping each note's chromatic offset), also in
       the register.
   - Pick the one with the most strong-beat chord tones (`isStrongBeat`, `chordAt`). Ties go to exact, then the
     smallest |shift|, then downwards.
   - Mark the notes as statement notes (frozen), as now.
3. **Continuation by fragmentation.**
   - F1 at `s+2u` and F2 at `s+2u+u/2` are the shared cell's first half (`fragmentOf` on the shared cell), each placed
     by rule 2.
   - F3: in the cadential unit, the body `[3u, 4u-1)` gets one more fragment statement by rule 2 instead of
     `approach()`. If the body is longer than the fragment (u >= 3), fill the rest with `approach()` as now.
   - A fragment whose chosen pitches equal the previous fragment's takes the next-best shift (no literal bar loop).
4. **Cadence unchanged.** `cadenceNote()` already voices the goal nearest the last note and turns the previous note
   into the neighbouring scale step.
5. Then `snapStrongBeatsToChordTones(out, ..., &frozen)` runs on the free notes, as now: the cadence notes and any
   approach remainder.
6. **Follow-up C (cross-section).**
   - Add an optional `StrategyInput` field such as `themeKey` (the section type) and a song-level stream. The MGL
     compiler could pass `root.substream("mgl/" + track + "/theme/" + sectionType)`.
   - The engine draws `m0` from that stream instead of the section stream, but only under snap and only when the field
     is set.
   - The fit stays per call, because chords may differ between sections.
   - Measured upside: recurrence 0.970, CT 0.936, with a verse-2 = verse-1 profile.
   - Gate it behind its own opt-in parameter (e.g. `theme_reuse`), because it changes form across sections.

### Snap off stays byte-identical

- Every change is inside `if (r.snap)` branches. Under snap 0, `realize()` runs the same `makeMaterial` calls in the
  same order with the same random draws, and it places the same notes.
- The random draws under snap 1 also stay aligned (each sentence still draws m0, m1, m2), which keeps the other tracks
  untouched.
- Catalogue fixtures use defaults (snap 0), so they stay byte-identical.
- Snap-1 fixtures or tests added by MG-621 for `phrase_*` will change and should be re-baselined. The redesign changes
  the musical design under snap, which is opt-in.
- Scope: `phrase_sentence`, and also `phrase_compound_period`, which uses the same sentence builder. The other
  `phrase_*` structures can share the code path but were not measured here.

### Proposed acceptance (defaults, 4 lab songs x seeds 1-3, `measure_snap.py` method)

| criterion | proposed | measured (C-sec hybrid) | margin |
|---|---|---|---|
| strong-beat chord tones, mean of 12 runs | >= 0.85 (unchanged) | 0.938 | +0.088 |
| strong-beat chord tones, per song (mean of seeds) | >= 0.82 | 0.865 (synthwave) | +0.045 |
| melody.motif_recurrence, mean | >= 0.75 (stricter than 0.7) | 0.869 | +0.119 |
| melody.motif_recurrence, every run | >= 0.70 | 0.805 | +0.105 |
| relative: snap-on mean recurrence >= snap-off mean - 0.02 | >= 0.682 | 0.869 vs 0.702 | +0.187 |
| design: in every sentence, REP and F1..F3 restate the BI cell (prefix for fragments) with identical scale-step pattern; exact semitone pattern whenever the chosen shift is exact | unit test | by construction | - |
| anti-loop: no bar copied by its next two bars (max consecutive copies <= 1) | <= 1 | 1 | 0 (tight; see note) |
| unit_bars 4 still meets 0.85 / 0.7 | yes | 0.976 / 0.770 | +0.126 / +0.070 |
| snap off byte-identical (catalogue fixtures, `measure_snap` snap-0 rows 0.499 / 0.702) | identical | - | - |

Notes:
- The anti-loop limit equals the measured worst case. If engineering wants headroom, the fragment rule can also refuse
  a fragment that copies the bar before it (any statement), which makes 0 reachable.
- unit_bars 1 and 3 were not emulated, so engineering should measure them.
- These are emulation numbers. The in-engine version re-runs the D8 fit on the first sentence only, as emulated here,
  so the numbers should be close but are not guaranteed. Expect ±0.02.

## Second question: is motif_recurrence >= 0.7 the right guard for a sentence engine?

Reference material available offline: the repo holds no human-composed melodies (every in-repo MIDI file is MidiGenesis
output). The closest references are the THEME melodies of the lab H plans, written by Claude in earlier lab rounds.
They are written to a plan rather than generated by an engine, but they are **not** human references.
`reference_recurrence.py` scores them at seeds 1-3:

| material | motif rec. (whole song) | within-section rec. | longest repeat (bars) | bar copies | max consecutive copies |
|---|---|---|---|---|---|
| lab H themes, 7 songs with a Lead track | 1.000 | 0.82-1.00 | 15.6-35.8 | 0.75-0.875 | 0 |
| cinematic H (no Lead track; the analyzer takes its own melody source) | 0.917 | n/a | n/a | n/a | n/a |
| phrase_sentence snap 0 | 0.702 | 0.645 | 2.3 | 0.530 | 0 |
| phrase_sentence snap 1 (D8) | 0.481 | 0.448 | 2.2 | 0.411 | 0 |
| C-sec hybrid | 0.869 | 0.907 | 9.0 | 0.663 | 1 |
| C hybrid | 0.970 | 0.912 | 36.2 | 0.818 | 0 |

Reasoning from the form:
- In Caplin's sentence the presentation phrase states a basic idea and repeats it, and the continuation fragments it
  and moves to the cadence. So inside one 8-bar sentence roughly the presentation plus the fragments recur by design,
  and the free cadential notes do not.
- In songs, recurrence comes mostly from sections restating material: verse 2 restates verse 1 and choruses repeat.
  That is why the written themes sit at 1.0 for the whole song and 0.82-1.0 within a section.
- So 0.7 is not too strict for a sentence engine. A sentence engine that reuses its basic idea within a section reaches
  0.87, and one that reuses it across sections reaches 0.97.

The metric is still a weak guard on its own:
- It cannot tell design from chance. Snap-off reaches 0.702, but only 0.456 of its notes are in designed restatements.
  The rest are chance repeats of small scale steps, which is engineering's D8 diagnosis and the reason snapping
  "loses" recurrence it never designed.
- It has no ceiling, so looping one bar scores 1.0.

Guard recommendation:
- Keep the absolute floor of 0.7. It is reachable and in line with the other snap engines (0.71-0.96 at defaults).
- Add the relative guard (snap-on >= snap-off - 0.02).
- Add the design-recurrence unit test (repetition and fragments restate the basic idea's scale-step pattern).
- Add the anti-loop cap (max consecutive bar copies <= 1).
- Do not cap the longest repeated span or the share of copied bars. Written songs repeat whole sections (up to 36 bars,
  with 0.75-0.875 of bars copied), so such a cap would punish normal song form.

## Sources (identities checked 2026-12-03)

- W. E. Caplin, *Classical Form: A Theory of Formal Functions for the Instrumental Music of Haydn, Mozart, and
  Beethoven*, Oxford University Press, 1998, DOI 10.1093/oso/9780195104806.001.0001. Chapter "Sentence", pp. 35-48,
  DOI 10.1093/oso/9780195104806.003.0004 (Crossref).
  - The chapter abstract (read) says the sentence is an eight-measure theme of two four-measure phrases with three
    functions: presentation, continuation and cadential.
  - The book was not read in full here. Fragmentation and sequence as continuation traits are the book's general
    account (source register S017), cited without page numbers.
- A. Schoenberg, *Fundamentals of Musical Composition*, ed. G. Strang and L. Stein, Faber & Faber, 1967. The book was
  not read. Its identity was checked through OpenAlex W2167379809, which is the review "Fundamentals of Musical
  Composition", *Notes* 25 (1968), DOI 10.2307/893988.
- Á. Heneghan, "Schoenberg's Sentence", *Music Theory Spectrum* (2018), DOI 10.1093/mts/mty014. Title and identity
  only, via Crossref and OpenAlex; not read. Cited for the sentence's origin in Schoenberg's teaching.
- E. H. Margulis, *On Repeat: How Music Plays the Mind*, Oxford University Press, 2013 (Oxford Academic 2014), DOI
  10.1093/acprof:oso/9780199990825.001.0001. From the abstract only: repetition is pervasive in music worldwide and lies
  at the core of musical experience.
- S. Dai, H. Zhang, R. B. Dannenberg, "Automatic Analysis and Influence of Hierarchical Structure on Melody, Rhythm
  and Harmony in Popular Music", Proc. CSMC-MuMe 2020, arXiv:2010.07518. From the abstract: repetition is a basic
  indicator of structure, and detected two-level phrase/section repetition interacts with melody, rhythm and chords.
  - Correction to the brief: the structure-analysis paper is Dai, Zhang and Dannenberg (CSMC-MuMe 2020). Dai, Jin,
    Gomes and Dannenberg is the ISMIR **2021** paper below.
  - The abstract does not name the dataset, so this note does not claim it was POP909.
- S. Dai, Z. Jin, C. Gomes, R. B. Dannenberg, "Controllable deep melody generation via hierarchical music structure
  representation", Proc. ISMIR 2021, arXiv:2109.00663. From the abstract: full-length melody generation guided by
  section- and phrase-level repetition structure, a precedent for planning repetition above the phrase (variant C).

## Files

- `sentence_lab.py`: stage 1 reproduction plus stage 2 variants. Usage:
  `python -I sentence_lab.py EXE OUTDIR RESULTS_JSON`. Each run compiles and scores 48 engine projects and rescores 336 variant
  projects (about 30 s, 4 helper processes).
- `reference_recurrence.py`: the guard question. Usage: `python -I reference_recurrence.py EXE OUTDIR
  [SENTENCE_LAB_OUTDIR]`.
- `results.json`: per-run records and the summary table above.
- `reference_recurrence.json`: per-run records for the guard table.
- Large outputs (`.mgproj`, `.mid`) were written to a scratch folder and are not kept.
