# Static answers to the two code questions (engineering reader, code at origin/main baeca9c69, no builds)

## Q1. Chromatic TRANSPOSE: is a transposed motif note outside the target harmony or mode flagged?

Answer: only partly, and not at the transform.

- MGL compile has no diagnostic that checks the result of `TRANSFORM TRANSPOSE n` (or a phrase-item TRANSPOSE) against
  the key or mode of the section that plays it. The transform is a plain semitone shift (src/mgl/coverage.cpp:157,
  "Shifts every pitch by SEMITONES"); the registry's theme/motif codes are only shape and range checks
  (src/mgl/diagnostic_registry.cpp:148-156) plus `mgl.compile.theme_loop` for length (src/mgl/diagnostic_registry.cpp:75).
  `mgl.harm.transpose_range` (src/mgl/diagnostic_registry.cpp:110) is a -24..24 range check from the harmony API.
- After compile, the brief-adherence finding `pitch.out_of_key` (src/analysis/findings.cpp:394-458) flags every pitched
  note outside the brief's ONE key (key taken from the brief, src/analysis/findings.cpp:506-509), as advice
  (findings.cpp:444). Deliberate chromaticism is allowed by the brief field `chromaticism` none | passing | free
  (include/midigenesis/analysis/brief_adherence.h:39): "passing" accepts a non-scale note only when it is approached and
  left by steps of 1-2 semitones from in-key notes and lasts at most a beat (findings.cpp:426-431); "free" accepts all and
  reports a count (findings.cpp:452-456). The metric `harmony.chromaticism` (src/analysis/analysis.cpp:304) only counts
  distinct non-scale pitch classes.
- Gaps for the example (D-major motif, TRANSPOSE -3 into a B natural minor section): -3 semitones maps D major onto
  B major, so F# (the motif's third) becomes D#. It is flagged only if a brief with key B minor (or D major, same scale)
  is given and chromaticism is "none", or "passing" and the D# is not a short stepwise note. It is not flagged per
  section (a song whose sections are in different keys is checked against one key), not tied to the THEME/TRANSFORM line
  that caused it, and not flagged at all without a brief key. Nothing compares the note with the sounding chord (Bm) at
  plan time.
- The scale-step alternative exists only inside FOLLOW HARMONY: `FOLLOW HARMONY name TRANSPOSE` moves every theme note by
  the scale steps from the key tonic to each chord root (src/mgl/coverage.cpp:184; compiler hook src/mgl/compiler.cpp:561);
  SNAP moves strong-beat notes to chord tones (src/mgl/examples.cpp:134-136). There is no scale-step `TRANSFORM` op.
- Note on ep-pilot/BIBLE.md:52-61 (pin f91f77541): line 59 says TRANSPOSE -3 keeps a D-major motif diatonic in B minor.
  That holds only for the relative-key scale set if the motif is moved by scale steps; a chromatic -3 gives B major
  (D# and A#), which is exactly the case above. The table's claim is therefore wrong for the chromatic op MGL compiles.

## Q2. MusicXML / MIDI re-import: are unequal chord durations kept?

- There is no MusicXML importer: MusicXML is export only (include/midigenesis/export/package.h:80-85, src/export/package.cpp:241).
  The export itself does not keep unequal lengths in a chord: notes starting together are notated with the longest
  rounded length (src/export/package.cpp:328-336), and the loss is disclosed as a `chord_duration` "changed" drop and the
  unsupported line "notes starting together with different lengths notated with the longest length" (MG-648 disclosure,
  package.h:104-113). Overlaps into the next onset are truncated (package.cpp:338-343). So a MusicXML round trip through
  another program would lose them, with the loss reported.
- MIDI (.mid) export writes each note's own note-on/off, and the MIDI -> MGL decompile keeps each note's exact length as
  an exact-note PATCH (src/mgl/decompiler.cpp:387, `encodeDuration(n.duration, ppq)`); a length MGL cannot encode is
  dropped and counted as `mgl.decompile.unrepresentable` (decompiler.cpp:388-391). Same-pitch overlaps go to overflow lane
  tracks (MG-665, decompiler.cpp:349-412; test tests/core_standalone/mgl_r6_decompile_overlap_check.cpp). So note-level
  unequal chord durations survive a MIDI round trip.
- Chord SYMBOLS (the harmony track) with unequal lengths do not: the decompiler requires the chords of a bar to split
  it equally (src/mgl/decompiler.cpp:325-328); otherwise the whole harmony is dropped with warning `mgl.decompile.chord`
  (decompiler.cpp:41, 339). E.g. a bar of C for 3 beats and G for 1 beat re-imports with notes intact but no harmony,
  so later FOLLOW HARMONY, cadence and chord-tone checks lose their reference.
