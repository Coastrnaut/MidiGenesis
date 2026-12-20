# Research: Cross-platform MIDI hashes (MG-1733)

## R1 Which MIDI bytes are hashed
- Decision: `midi::writeSmf(midi::compositionToSmf(composition))` with the default export version (V3), the same call
  the MG-984 MGL fixture pins use.
- Rationale: it is the product's canonical MIDI export; one writer for both pin sets.
- Alternatives: hashing the studio export path (needs Qt, not in the Qt-free core check); hashing note lists (already
  done, does not cover the file format).

## R2 Where the check lives
- Decision: a third kind in `r7_note_identity_check` (cells are compiled once).
- Alternatives: a new program (second compile of 20 cells, a second receipt format) rejected.

## R3 Acceptance test name
- Decision: register `backlog.cap_0270.ac04_same_midi_hashes_three_platforms` on the same program and fixture folder,
  without the receipt argument; keep `core.r7_note_identity` (CI regexes and history name it).
- Alternatives: renaming the existing test (breaks the Linux identity step and receipts upload) rejected.

## R4 Pin source
- Decision: the Windows x64 MSVC Release build of this branch; a later Linux/macOS mismatch is a finding fixed in
  its own feature, never a pin change (spec Clarifications).
