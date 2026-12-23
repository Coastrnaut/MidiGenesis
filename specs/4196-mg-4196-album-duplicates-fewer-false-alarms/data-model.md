# Data model: MG-4196

Lead ruling 2026-12-22: `verdict` stays exactly as stored today; the finer level is a new field.

- `DupPair.verdict`: `flagged` | `clear` (unchanged). `DupPair.level`: `worth_a_look` or empty (JSON `level`, written only
  when `worth_a_look`): every flag of the pair is a contour flag.
- `AlbumDupReport.verdict`: unchanged. `AlbumDupReport.level`: `worth_a_look` when the verdict is `flagged` and every flagged
  pair is worth a look, else empty (JSON `level` only when set).
- `MaskedSpan.kind`: `whole` (JSON: no key, as today) | `bent` (JSON `"kind": "bent"`).
- Bent use (prime form, from a fragmented occurrence o of motif M with n notes, in voice line V of track T):
  for an alignment k (0..n-1) with start s = o.startTick - (M[k].start - M[0].start): for every i, V has a note with onset
  s + (M[i].start - M[0].start) and length M[i].duration; with d_i = pitch - (M[i].pitch + o.semitones), at least ceil(n/2)
  have d_i = 0 and every |d_i| <= 2. The first alignment that holds is masked over [s, end of the last note).
- `detector.hints_version`: `mg-4196/1`, only in a report that has a level or a bent entry. Schema `mg.album.duplicates/1`,
  guard version `mg-746/1` and thresholds unchanged.
