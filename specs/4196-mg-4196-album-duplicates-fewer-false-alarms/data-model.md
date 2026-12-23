# Data model: MG-4196

- `DupPair.verdict`: `flagged` | `worth_a_look` | `clear`.
- `AlbumDupReport.verdict`: `flagged` | `worth_a_look` | `clear` | `too_few_songs`.
- `MaskedSpan.kind`: `whole` | `bent` (new; JSON `kind`).
- Bent use (prime form, from a fragmented occurrence o of motif M with n notes, in voice line V of track T):
  for an alignment k (0..n-1) with start s = o.startTick - (M[k].start - M[0].start): for every i, V has a note with onset
  s + (M[i].start - M[0].start) and length M[i].duration; with d_i = pitch - (M[i].pitch + o.semitones), at least ceil(n/2)
  have d_i = 0 and every |d_i| <= 2. The first alignment that holds is masked over [s, end of the last note).
- Schema `mg.album.duplicates/2`; guard version `mg-4196/1`; thresholds unchanged (`mg-746/1` values).
