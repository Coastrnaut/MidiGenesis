# Contract: MG-2035

## sectionCadencesLocalKey(const Composition&) -> SectionCadenceReport
- One row per section with bars > 0, or per 8-bar window from bar 0 when the song has no sections.
- Key: a covering declared key change (source `key_change`); else the section's own notes-only estimate when defined and
  untied (source `local_estimate`); else the MG-1985 choice (`declared` or `estimated`).
- Cadence fields as in sectionCadences. JSON through sectionCadencesJson (schema unchanged).
- sectionCadences and sectionCadencesInKey unchanged.

## analyseCounterpoint (existing)
- Polyphony 3: three pairs with ids above, reviewed with the style rules; polyphony 2 and 1 unchanged; 4+ texture.

## VOICING drop3 (MGL) and voiceChord("drop3")
- Three voices: second and third from the top each -12. Four or more: unchanged (third from the top -12).
