# Research: MG-623 Song-level metrics

Sources (already in docs/research/sources.json and the Round 5 register docs/round5/research/song-craft-register.md):
S1114 Hooked (Burgoyne et al. 2013), S1115 Van Balen et al. 2015, S1116 Margulis 2013, S1120 Temperley 2007,
S1121 Temperley and de Clercq 2013. Lab evidence: docs/lab/songs/fit.py, docs/lab/songs/TRIAL.md,
docs/lab/ai-songwriting-agenda.md (F6), docs/lab/engineering-plan.md (EP-4).

## R1 Why section contrast had confidence 0 on 160 bars
- Finding: `generate --prompt "lofi hip hop" --seed 1` writes 160 bars and a project with 6 sections; `analyze` on the
  project gives `arrangement.section_contrast` confidence 1.0, but `analyze` on the `.mid` (no sections survive MIDI)
  gives unknown, confidence 0 (measured on this branch, probe logs in evidence).
- Decision: `song.section_contrast` falls back to consecutive 8-bar blocks when fewer than two sections are declared;
  confidence = min(1, measured bars / 64) x min(1, segment pairs / 3).
- Rationale: the material is there; confidence should follow measured material, not the count of declared labels.
- Alternatives: novelty-detected boundaries (form.boundary_novelty curve) - rejected for this feature: data-dependent
  segmentation makes known-answer fixtures fragile and the result harder to explain; changing the frozen baseline -
  rejected (baseline values are frozen).

## R2 Melody-chord fit: parity with fit.py
- Decision: re-implement fit.py's documented rules in C++ (chord at onset = last chord by start containing the onset;
  chord-tone time by duration; strong beats = bar start plus 2*ppq when the numerator is 4; in-scale time by duration;
  range), per track for every pitched non-drum track, and pooled over the MG-617 melody tracks for the song metrics.
- Style-aware: planned tensions (`analysis.tensions`, MG-260 HarmonicSettings) extend chord tones; default empty, so
  results equal fit.py. Rationale: S1120/S1121 show melodic departures from harmony are style-dependent; jazz plans
  intend ninths/thirteenths.
- Section-aware: `song.melody_fit_section_min` = lowest per-section strong-beat chord-tone share (sections with >= 4
  strong-beat melody notes), naming the section (S1121: verses depart more than choruses).
- Strong beats are judged in each note's own bar (meter map); identical to fit.py for single-meter songs.
- Alternatives: per-beat chord-tone share (baseline harmony.chord_tone_ratio already does it, all tracks) - kept as is.

## R3 Hook recurrence and distinctiveness
- Decision: hook = interval sequence of the first eight melody-line notes (seven intervals; at least four notes) of the
  first section of type chorus; recurrence = mean over later choruses of the best positional match share of the hook
  in that chorus's interval sequence; distinctiveness = 1 - best match over non-chorus sections.
- Rationale: transposition-invariant interval matching follows the "second-order", corpus-relative view of hook
  features (S1115) and repetition as a recognition aid (S1116, S1114) while making no catchiness claim.
- Alternatives: tagged theme notes (MG-615 longform.theme_recurrence) - only works for MGL THEMEs, not engine leads or
  imported MIDI; audio features - out of scope (symbolic only).

## R4 Energy curve against plan ENERGY
- Decision: measured section energy = mean of (onsets per bar / max over sections, mean velocity / 127, share of
  note-carrying tracks with an onset in the section); both curves min-max normalized; fit = 1 - mean |difference|;
  flat plan -> unknown; flat measured curve -> normalized 0.5.
- Rationale: the baseline correlates density only (longform.energy_arc_fit) and correlation hides level offsets;
  min-max normalization compares shapes on the plan's own scale and names the worst section.
- Alternatives: Pearson of the composite - undefined for flat curves, insensitive to which section departs.

## R5 Kind label
- Decision: new registry kind `guard` (fit metrics, energy curve fit); hook and contrast metrics are `descriptor`.
- Rationale: acceptance wording; a guard warns about a likely problem and is never a quality score.

## Limitations
- fit.py is a lab prototype; parity is with its rules, not with listening.
- Advisory ranges are uncalibrated defaults; no corpus calibration in this feature.
- Hook detection needs section types (TYPE CHORUS); imported MIDI without sections gives unknown hook metrics.
