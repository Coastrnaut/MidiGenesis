# Contract: listening settings of the fair pair

| Setting (panel words) | Works on | Side A | Side B |
|---|---|---|---|
| Fits the other tracks | bars or the whole song | plain generation | fits the other tracks |
| Fits the other tracks and repeats the song's motif | bars or the whole song | fits the other tracks | fits the other tracks and repeats the song's motif |

Guarantees of side B (measured on the candidate's notes of the made track that are new):

- no clash (1 or 11 semitones modulo 12) with a note of a listened-to track (not the made track, not drums or percussion, not muted) sounding at the same time;
- with the motif: every section start in the chosen bars (every four bars without sections) opens with the motif's rhythm and steps, except the starts counted as left out.

Refusals: `fair_ab.drum_track`, `fair_ab.no_other_tracks`, `fair_ab.no_motif`, each with what to do instead; nothing is stored.

Records: methods in words "fits the other tracks" and "fits the other tracks and repeats the song's motif". Verdict as in MG-1384, with the two new pairs added.
