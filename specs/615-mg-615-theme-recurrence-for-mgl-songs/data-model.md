# Data model (MG-615)

No new types or fields; existing ones get populated for MGL plans.

## MotifDef (core/score.h, existing)
| Field | Value for a compiled MGL theme/phrase |
|---|---|
| id | the THEME or PHRASE name (unique across both in a plan) |
| degrees | diatonic offsets of the pitched notes from the first pitched note, start key |
| durations | tick lengths of the pitched notes (same count as degrees) |
| provenance | `mgl theme NAME <identity>` or `mgl phrase NAME <identity>` |

Order: first use while walking arrangement cells (track-major, sections in order), unmuted cells only, once per name.
A theme declared but never tiled is not recorded.

## Note::motifId (existing)
Set to the motif id for every note produced by theme/phrase tiling; empty for engine output, patches that add notes,
and imported MIDI. Locked base notes keep the tag they had.

## Metric longform.theme_recurrence
- unknown: no motifs, or no sections, or no note tagged with any recorded motif.
- else value = max over motifs (ties: first) of sections-with-a-tagged-note / sections; confidence min(1, sections/6).
