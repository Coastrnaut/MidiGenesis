# Data Model: MG-188

- **Key** (shared): `{tonic ^[A-G](#|b)?$, scale}`; default C major. Minor = scale's third is 3 semitones.
- **Chord record**: `roman` (may be empty for symbol input), `symbol`, `root` (0..11), `pitch_classes`, `function`
  (`tonic`|`predominant`|`dominant`, roman input only).
- **Progression request**: `key`, `style` enum, `bars` 1..64, `bars_per_chord` 1..8, `cadence` enum, `exception_rate` 0..1,
  `seed`. Result: `steps[]` {chord record + `bars`, `exception`, `note`}, `cadence` {`requested`, `formed`}, `provenance`.
- **Voicing request**: `chords` 1..64 strings, `key`, `voices` 2..6 of {`low`,`high`} 0..127, `forbid_crossing`, `max_spacing`
  1..24, `require_root`. Result: `voicings[]` {`chord`, `pitches`, `names`, `movement`}, `total_movement`.
- **Modulation request**: `from`, `to` keys. Result: `method`, `pivot`, `before[]`/`after[]` chord records (roman in the
  respective key + symbol).
- **Substitution request**: `romans` 1..64 strings 1..16, `key`, `locked` <= 64 integer indices, `diatonic`, `borrowed`,
  `tritone` booleans, `probability` 0..1, `seed`. Result: `romans` (final), `symbols`, `records[]` {`index`, `from`, `to`,
  `rule`}.
- **Cadence request**: `key`, `type` enum (authentic|half|plagal|deceptive), `style`, `bars` 2..16, `seed`. Result: `steps[]`,
  `requested`, `formed`.
- **Apply request**: `session_id`, `project_id`, `candidate_id`?, `base_revision`, `harmony` 1..64, `revisions` 1..64 of {`bar`
  1..10000, `chords` 1..4 strings 1..32}. Result: candidate (`candidate_id`, `project_id`, `base_revision`, `revision`,
  `chords_changed`), `provenance` {`tool`, `harmony`, `bars`, `transaction`}.
