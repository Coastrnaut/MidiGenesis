# Research: MG-1533

- Decision: a new `rampLine` instead of changing `drawLine`. Rationale: `drawLine` drops repeated values (MG-424 contract and
  tests); a ramp needs every step. Alternative: change drawLine (rejected: breaks MG-424).
- Decision: SMF import already reads the AI mark (text event) and the licence (copyright event); MusicXML import reads the
  mark but not `<rights>`. Only the MusicXML licence needs code.
- Decision: the class is derived from the kind, not stored. Rationale: keeps export_report.json bytes and schema; every
  reader can derive it the same way. Alternative: a per-item field (rejected: changes every bundle with items).
- Decision: independent reader in test code only, written from the SMF 1.0 and MusicXML 4.0 partwise formats (track chunks,
  running status, meta events; `<sound tempo>`, `<note>`, `<dynamics>`, `<accent>`, `<key>`). Rationale: no download or
  third-party library; independent of src/midi and src/export readers.
- Decision: the register check counts pitched notes outside `theory::instrumentInSong` ranges, as MG-618's hard gate does,
  but never blocks (report only).
- Decision: top-voice accent threshold 10 velocity steps; the score writes a chord with the
  articulation of its first note (`<accent/>`, `<strong-accent/>`), so a chord whose first note is accented or marcato
  keeps its accent; an accent on the top note alone is not written and the chord is listed.
