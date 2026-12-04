# MG-439 Harmony lane: research notes

This is a Round 3 research note. Its source is registered in docs/lab/engineering/research/sources.json and in source-register.md as S572, which is new. I read it live on 2026-11-30 as a read-only page fetch. The claims below are paraphrased.

| ID | Source | Exact section | Paraphrase | Design hypothesis | Alternatives | Test |
|---|---|---|---|---|---|---|
| S572 | W3C MusicXML 4.0 reference, the `<harmony>` element | Element description and content model | Harmony is a measure-placed annotation that sits apart from the notes. It carries a root or a scale-degree numeral, a kind, and an optional inversion and bass. Analyses are typed as explicit, implied or alternate. | A harmony lane that lists stored chords by bar and beat, with symbol, numeral and bass, matches how notation formats model harmony. | Deriving the displayed chords from the notes. Rejected: that would make the notes a second authority, and analysis is a separate feature. | `core.harmony_lane` checkLane |

Two decisions need no external source:
- Symbol edits reuse the MG-111 chord edit rules (lock refusal, Roman numeral cleared, authorized region).
- Stale detection reuses the MG-432 song fingerprint, plus an identity check of the chord.

Limitations:
- S572 is a format specification, not usability evidence.
- No MusicXML export is added.
- No user evidence is claimed.
