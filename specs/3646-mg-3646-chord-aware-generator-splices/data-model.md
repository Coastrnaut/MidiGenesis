# Data model

- **Chord plan entry**: bar (0-based, relative to the preview or song), symbol, roman (when given as one), root, pitch
  classes (root first, slash bass included), source `given | diatonic | declared | estimated`.
- **Fit move**: track name, index (position of the note in the output, 0-based, in output order), start tick, from
  pitch, to pitch, rule `chord | key`.
- **Fit report** `mg.fit.report/1`: `schema`, `key {tonic_pc, scale, source given|declared|estimated}`, `plan [entry]`,
  `tracks [{track, fitted (false for percussion), notes, strong, moved}]`, `moves [move]`, `parent {sha256, section,
  lane} | null`.
- Validation: plan has 1..64 entries; pitches stay 0..127; notes keep start, duration and velocity; count unchanged.
