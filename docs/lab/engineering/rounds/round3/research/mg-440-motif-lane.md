# MG-440 Motif lane: research notes

This is a Round 3 research note. Its source is registered in docs/lab/engineering/research/sources.json and source-register.md: S573 is new. Only its Crossref bibliographic record was fetched, on 2026-11-30, so no content of the paper is claimed.

| ID | Source | Exact section | Paraphrase | Design hypothesis | Alternatives | Test |
|---|---|---|---|---|---|---|
| S573 | Meredith, Lemström and Wiggins (2002), JNMR 31(4) | Bibliographic record only | A peer-reviewed article on algorithms for discovering repeated patterns in multidimensional representations of polyphonic music (title and venue only). | Each occurrence is related to the stored motif by one exact transformation in a pitch-time representation. When no transformation fits, the relation is explicitly unknown. | Approximate similarity scores (rejected: they present guesses as facts). Pattern discovery (non-goal). | `core.motif_lane` checkRelations |

Decisions that need no external source:
- Stored motif degrees are tonic-relative scale steps (MG-033), so comparisons are made in scale steps of the key in force, and transposition ignores the octave.
- Lineage is the provenance text stored with each motif.

Limitations:
- Verification is bibliographic only.
- Untagged repetitions are not discovered.
- No listening or user evidence is claimed.
