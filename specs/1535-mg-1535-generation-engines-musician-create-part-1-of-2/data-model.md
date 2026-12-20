# Data model: MG-1535

- **AccompanyOptions**: grammar (pop), splitBars (true), chord register 48..67, bass register 36..52, strong
  tolerance in ticks (ppq / 8).
- **AccompanyReport**: spans, strongNotes, strongChordTones, strongShare, firstBarBpm, bars [first, last].
- **Accompaniment song**: title "<played title> (accompaniment)"; timeMap, key, keyChanges, keyDeclared, tempoDeclared
  copied; tracks: played part (copy, same id, name, role, channel, program), `CHORDS` (role Chords, channel 1, program 0),
  `BASS` (role Bass, channel 2, program 32); chords = the harmonized chords; sections none.
