# Data Model: MG-2310

- **Genre mismatch warning** (one summary string): candidate id, the GENRE as written in the song, the profile name.
  Given only when a weight profile is used, the candidate records a GENRE, and the normalised GENRE differs from the
  normalised profile genre. Candidate order follows the `candidates` array.
- **Count line**: `<n> of <m> candidates record a GENRE other than the profile's`, only when n >= 1.
