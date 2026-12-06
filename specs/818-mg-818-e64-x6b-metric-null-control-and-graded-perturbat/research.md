# Research: MG-818

- **Decision**: null control = project round trip (vs the song) and SMF round trip (vs the first SMF). **Rationale**:
  "export and re-import without edits"; the studio offers both formats; the project format carries the whole song.
  The plan-text to SMF crossing drops the chord map and section plan (measured on main-01: 20 metrics turn unknown or
  change, all chord-map or plan dependent), a content loss the SMF format cannot avoid, so it is described, not counted.
  **Alternative**: count plan-text vs SMF as the null (rejected: it measures a format's capacity, not re-serialisation
  stability; it would mark 20 sound metrics invalid). Reversible; reported in the spec notes.
- **Decision**: perturbations written by the analysis as SMF with a small writer in smf.py. **Rationale**: the studio
  has no command that perturbs notes by strength (`lab plant` plants R6-018 motif transforms; `edit apply` needs a
  persistent workspace per cell and note ids); SMF is a standard format and the analysis stays readable.
  **Alternative**: `edit apply` on 216 workspaces (rejected: heavy, and edit operations change the revision kind).
- **Decision**: a writer identity check (re-write the unperturbed SMF) before perturbation cells. **Rationale**:
  separates writer artefacts from perturbation effects.
- **Decision**: expected metrics per kind (frozen in the analysis): displace: harmony.scale_alignment,
  harmony.chromaticism, harmony.dissonance_rate, pitch.class_entropy_weighted, melody.pitch_entropy, interval.mean_abs,
  song.melody_in_scale_time; transpose: harmony.scale_alignment, harmony.chromaticism, harmony.dissonance_rate,
  song.melody_in_scale_time, tension.key_distance; jitter: expression.microtiming, rhythm.meter_coherence,
  rhythm.onset_entropy, rhythm.syncopation, groove.timing_deviation. **Rationale**: the metrics whose definitions (the
  explanations in the registry report) read pitch-class membership, intervals or onset grid positions directly.
- **Decision**: monotone = |change| non-decreasing over strengths 1..3 and above 0 at strength 3. **Rationale**: the
  direction of a change differs per metric; the size is what grades.
