# Contract: sound rules (MG-3487)

- `midigenesis mgl compile PLAN --out FILE --sound-rules 1|2`: 2 is the default. 1 gives the notes of the builds before
  this change. Any other value exits 2 and names `1|2`.
- With rules 2, an arpeggio step on which no chord sounds uses tonic, third, fifth; the third is minor when the key's
  scale has pitch class tonic+3 and not tonic+4, else major. With rules 1 it is always major.
- When an arpeggio wrote at least one chordless note with a minor third rule in force, the song gets metadata
  `mgl.sound_rules` = `2` and the compile prints one note `mgl.compile.sound_rules`. Otherwise neither appears.
- `studio reproduce` on a stored song: mark present -> rules 2; mark absent -> rules 1.
- `studio reproduce --mgl FILE` with `--recorded` or `--expect-sha256`: rules 2 first; when they do not match and
  rules 1 match, the result is `reproduced` with `sound_rules` = 1 and a warning. When neither matches, the rules-2
  result is reported as `not_reproduced`.
- `sound_rules` is in the result only when it is 1 and changed the notes.
