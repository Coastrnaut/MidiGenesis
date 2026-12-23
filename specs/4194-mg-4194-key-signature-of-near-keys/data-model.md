# Data model: MG-4194

- **Written key** (`WrittenKey`, src/midi/smf.cpp): `sf` -7..7, `minor` flag. Version 3 rule, in order:
  1. church mode: parent major signature with F3-03's offset (dorian 2, phrygian 4, lydian 5, mixolydian 7, locrian 11),
     minor flag for dorian, phrygian, locrian;
  2. a scale with 3 and not 4 in its interval list: `majorSf(tonic + 3)`, minor;
  3. otherwise: `majorSf(tonic)`, major.
- **Written key before MG-4194** (reader only): rule 1, then the version 1/2 rule (minor only for minor, aeolian,
  harmonic_minor, melodic_minor).
- **Key approximation record** (`SmfKeyApprox`): unchanged fields; `writtenMinor` and `sharpsFlats` now carry the new
  signature, so the remark names it.
