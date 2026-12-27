# Contract: the MIDI key signature of a key (export version 3)

| Scale | Written signature | Example |
|---|---|---|
| major, ionian, major_pentatonic, phrygian_dominant, lydian_dominant, whole_tone, chromatic, octatonic_hw, in_sen | root's major | A major_pentatonic: 3 sharps, major |
| minor, aeolian, harmonic_minor, melodic_minor, hungarian_minor, minor_pentatonic, blues, hirajoshi, octatonic_wh | root's minor | A minor_pentatonic: 0, minor; A blues: 0, minor; E hirajoshi: 1 sharp, minor |
| dorian, phrygian, lydian, mixolydian, locrian | parent major (F3-03) | D dorian: 0, minor flag |

Every key that is not major, ionian, minor or aeolian is also written as "mg:key <tonic> <scale>" text at the same tick
and gives one remark, for example:

`midi_key_approximated: key A minor_pentatonic at bar 1 written as a minor key signature (A minor, no sharps or flats); the exact key is kept in an mg:key text event`

Versions 1 and 2: as before. Reading: a file of either rule gives back the key of its mg:key text.
