# MG-437 Section editing: research notes

This is a Round 3 research note. Its source is registered in docs/lab/engineering/research/sources.json and source-register.md: S570 is new. It was read live on 2026-11-30 as a read-only page fetch, and the claims below are paraphrased.

| ID | Source | Exact section | Paraphrase | Design hypothesis | Alternatives | Test |
|---|---|---|---|---|---|---|
| S570 | Ableton, Live 12 manual, ch. 6 Arrangement View | 6.11 "Using the ...Time Commands"; Lock Envelopes switch in 6.1 | The time commands act on all tracks. Duplicate Time inserts a copy of the span and lengthens the song. Delete and Cut Time remove the span, and later material moves earlier. Time signature markers in the span are affected. Lock Envelopes keeps automation at its song position while clips move. | Section edits behave like whole-song time commands, with an explicit choice to leave material where it is. | Per-track moves (rejected). Markers only (kept as the StayInPlace policy). Moving meter changes (deferred; the edit is refused instead). | `core.section_edit` (section_edit_check.cpp) |

Decisions that need no external source:
- Ownership by onset follows the existing MG-113 selective-regeneration rule.
- Stale detection reuses the MG-432 song fingerprint.

Limitations:
- S570 is a vendor convention, not a usability study.
- MidiGenesis does not support fragmentary bars, so edits across a meter change are refused rather than approximated.
- No listening or user evidence is claimed.
