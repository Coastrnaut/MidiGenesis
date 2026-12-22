# Research: MG-2723

## R1 Where plan fields go in a MIDI file
- Decision: "mg:" text events (meta 0x01) with a JSON body, as the song marks do.
- Rationale: one style and one reader; DAWs keep text events; a file without them is unchanged.
- Alternatives: sequencer-specific meta (0x7F) - less widely kept by DAWs; a sidecar file - lost when only the .mid is moved.

## R2 How motif notes are found again
- Decision: an "mg:motif_note" mark at the note's start on its part track with its pitch; import gives the motif id to
  every note of the parts read from that file track with that start and pitch.
- Rationale: notes have no identity in MIDI; start, pitch and track are what survives. A moved note is not guessed.
- Alternatives: note index - breaks on any edit elsewhere.

## R3 Section fields
- Decision: "mg:section" at the section's start tick on the first track with type, label, bars, energy, tension; import
  updates the section starting at that bar (made from the marker) or creates it.
- Rationale: markers already carry the label; the mark adds what defaults.

## R4 Machine-readable AI involvement
- Decision: read the MG-1225 text ("MidiGenesis AI provenance: AI-assisted; models=..; roles=..; app=..; revision=..")
  and the copyright event into fields; the same from the MusicXML miscellaneous field and <rights>.
- Rationale: the marks already exist and are frozen by goldens; the product proves they can be read without guessing.
- Alternatives: a new JSON meta event - would change marked files' bytes.
