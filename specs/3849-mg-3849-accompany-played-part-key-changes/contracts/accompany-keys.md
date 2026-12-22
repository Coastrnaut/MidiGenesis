# Contract: accompaniment key stretches (MG-3849)

Extends specs/1535-mg-1535-generation-engines-musician-create-part-1-of-2/contracts/accompany.md (not edited).

1. The played bars [firstBar, lastBar] (melodyBarRange) are split into key stretches with the harmonize command's rule:
   the song's first key, then each key change in bar order; the change listed last holds when two share a bar; changes
   after lastBar are ignored; neighbours with the same key are joined.
2. Each stretch is harmonized on its own in its key (harmonizeStretches). No chord crosses a stretch boundary.
3. One stretch: the chords, tracks, notes and ids equal the previous result exactly.
4. `AccompanyReport.keys` lists the stretches; span and strong-beat counts are sums over them.
5. Refusal codes unchanged: accompany.unknown_track, accompany.unpitched_part, accompany.empty_part, then the
   harmonizer's codes (including harmonize.bad_span).
6. The result keeps the played song's key, key changes and key-declared flag.
