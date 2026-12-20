# Contract: MG-1533

## Ramp (AC-1)
- Ticks: t0, next(t0), next(next(t0)), ... while < t1, then t1 (t0 > t1 swapped with their values). Values:
  round-half-away(v0 + (v1 - v0) * (t - t0) / (t1 - t0)), clamped to the lane range; every point kept. Sustain lane: the
  drawLine on/off rule. Shift-drag in a lane draws a ramp; plain drag keeps drawLine.

## Marks (AC-2)
- SMF: copyright meta (licence), text meta `MidiGenesis AI provenance: ...` -> metadata `licence`, `ai_provenance`.
- MusicXML: `<rights>` -> `licence`; `<miscellaneous-field name="midigenesis-ai-provenance">` -> `ai_provenance`.

## Classes (AC-3)
- cosmetic: key_change, chord_symbol, muted_track. audible: every other kind, unknown kinds too.
- CLI `export`: after the `export_drop:` lines, one `export_drop_class: <kind>=<class>` line per kind present.

## Independent reader (AC-4)
Checks per file: MIDI - same-key overlap rewrites (two note-ons of one key without a note-off between them never occur;
song overlaps -> items same_pitch_overlap), key signature naming (mode text event present when the song key is modal ->
key_change item); controllers present (no `controllers` item for MIDI). Score - tempo marks (`<sound tempo>`) vs song tempo
changes (missing late tempo -> tempo_change dropped item), no controller element (song controllers -> `controllers` item),
dynamics marks fewer than distinct velocities (-> `velocities` item), accented chord tops without `<accent/>` (->
top_voice_accent item).

## Report rows (AC-5)
`<target> | <kind> | <disposition> | <class> | track <name or -> | tick <n or -> | <detail>`.

## Register check (AC-6)
- pass: `register check: pass - every pitched note is inside its instrument's range`
- else: `register check: <n> note(s) outside their instrument's range - first: track <name> note <pitch> at bar <b> (<range>)`
- CLI prints it as `register_check: ...` (the text after "register check: ") after the `bundle` line.

## Top-voice accent (AC-7)
Detail: `chord at bar <b>: top-voice accent (velocity <v> over <w>) not written`.
