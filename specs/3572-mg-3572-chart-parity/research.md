# Research: MG-3572

## R1 Canonical listing content
- Decision: one line per item; header `mid-canon/1`, `format F ppq P tracks N`; per track `track i name "<escaped>"` then events `tick kind fields` in file order; note-on with loudness 0 becomes `off`.
- Rationale: the brief's list (PPQ, ordered tracks with empty lanes, names, channels, same-tick order, onsets/offs, pitch, velocity, programs, CC, bends, tempo, metre, markers); file order keeps same-tick order.
- Alternatives: sorting events per tick (rejected: loses the order the brief names); hashing raw bytes only (kept separately as raw equality).

## R2 What is left out
- Decision: text (1), copyright (2), instrument (4), lyric (5), cue (7), program name (8), device (9), sequencer-specific (0x7F), sysex, channel prefix, port, end-of-track tick. Track name (3) is kept only as the track's name (first one at tick 0), later ones are left out.
- Rationale: they do not change what is heard or sequenced; the credit text carries the build date, which differs by run.

## R3 Independence
- Decision: the decoder lives in src/midi and includes no chart header; it is written from the SMF specification, not from the writer.
- Rationale: a shared bug could otherwise hide a mismatch.

## R4 First difference
- Decision: compare header, then track by track, line by line; report `track T event E tick K: <rebuilt line> | <delivered line>` (or `missing`).

## R5 Manifest and table text
- Decision: tab-separated, UTF-8, LF; header required; `#` lines skipped; relative paths resolved against the manifest's folder; table cells never contain tabs or newlines (first difference escapes them).
