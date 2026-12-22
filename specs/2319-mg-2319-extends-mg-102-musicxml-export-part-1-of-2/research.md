# Research: MG-2319

## R1 Where to keep performed timing in MusicXML
- Decision: the `attack` attribute of `<note>` (MusicXML 4.0, type divisions): "alters the starting time of the note from
  when it would otherwise occur based on the flow of durations - information that is specific to a performance".
- Rationale: standard, valid in the vendored XSD, read by notation programs for playback; keeps the notation readable.
- Alternatives: finer divisions grid (unreadable notation); a miscellaneous field (non-standard, not played).

## R2 How to write expression text
- Decision: a `<words>` direction above the first legato note of a run.
- Rationale: MusicXML's expression text element; valid in a `<direction-type>`.
- Alternatives: slurs (need start/stop pairs across voices and bars; a later id can add them).

## R3 Interchange level without a schema validator in the product
- Decision: levels `none`, `structure`, `read_back`; `schema` stated as not checked by the product.
- Rationale: the XSD validator is a development tool (mg_musicxml_xsd); claiming schema validity at export would be untrue.

## R4 Score reimport entry point
- Decision: extend `ws reimport` (MG-1392) rather than add a verb; a new LegacyFormat value kept out of `ws import`.
- Rationale: one round-trip command; the lock, unchanged and stale checks are shared.

## Planted faults (for each test)
- ac01: interchange block removed or level fixed at `none`. ac02: attack not written / not applied. ac03: legato words not
  written. ac04: score path refused. ac05: percussion, later tempo, key change or voices reverted.
