# Research: MG-3056

- **R1 the border.** Written music marks staccato as a shortened note whose place stays its own, and a rest as a place of its own. MIDI keeps only sounding lengths, so a border has to be set. One beat is a place of its own in every metre; half a beat counts only when the silence is longer than the note, so eighth notes played staccato stay shortened notes. Hand-set, no measurement.
- **R2 existing values.** `rhythm` and `density` metrics count onsets; none uses the end of a note against the next start per track.
- **R3 goldens.** `analyze --all` is compared with stored bytes in tests/cli/studio/analyze_seeds; the default output is not.
