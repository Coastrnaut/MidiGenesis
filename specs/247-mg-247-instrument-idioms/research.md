# Research: MG-247 Instrument idioms

The five idioms are general performance practice: two hands of a keyboard player each covering about an octave
without crossing; a string section dividing into parts (divisi) with sensible spacing; guitar chord shapes with one
note per string inside a small fret window; wind phrases that leave time to breathe; brass call and response between
registers. All constants and the implementation are original; no named work, performer or method book is imitated.
No new source was needed; existing register entries for MG-247 are used.

## Sources (register; feature map MG-247: S060, S061)

| Id | Source | Used for |
|---|---|---|
| S060 | McAdams, Goodchild, Soden (2022) (existing) | context: segmental contrast between registers (call/response), stratified parts (divisi spacing) |
| S061 | Huron (1989) (existing) | context: at most three divisi parts |

Instrument ranges and the standard guitar tuning (E2 A2 D3 G3 B3 E4) are widely documented general-practice values;
they are recorded here as project defaults, not as claims from a cited source.

## Decisions

1. **Effective register** = requested register intersected with a documented range (piano 21-108, violin section 55-103, guitar 40-76); winds and brass use the requested register because ranges differ widely by instrument.
2. **Hand rule**: at most 12 semitones per hand, left below right, hands identified by velocity 70 / 88 (declared encoding).
3. **Divisi**: 1-3 parts per bar, adjacent spacing 3-12 semitones, top part at or above E.low + 12 so all parts fit.
4. **Guitar**: one note per string, ascending in string order, frets 0-12, fretted span <= 3 (four-fret window), open strings free; exhaustive bounded search.
5. **Breath**: phrases <= 16 half beats separated by exactly one half-beat rest; brass bars end h early.
6. **Comparators**: `comp_block`, `vl_spacing_targets`, `at_stride`, `call_response`, `contour_arch`, `ot_antiphonal`.

## Musically meaningful vs arbitrary (honest assessment)

| Strategy | Meaningful aspect | Arbitrary choices |
|---|---|---|
| Piano hands | two playable hands, no crossing | octave span, velocities, 1-2 / 1-3 notes |
| String divisi | divided section with spacing, changes at bar lines | 1-3 parts, 3-12 spacing, top-part floor |
| Guitar voicing | chord shapes with one note per string in a small window | fret limit 12, window 4 frets, uniform choice |
| Wind breath | regular breaths inside long lines | 8-16 half-beat phrases, half-beat rests, 7-semitone leaps |
| Brass call-response | answering phrase in a lower register with the same rhythm | bar-long units, register halves, velocities |

No aesthetic, ergonomic or perceptual claim beyond the stated constraints; no listening or player test was run.

## Provenance and licence

Original implementation, MIT; nothing copied.
