# Data model: Album near-duplicate guard (MG-746)

- **AlbumDupThreshold**: representation (interval|contour|onset), n, unit, whole (0..1), span (0..1, or null with a span_note: onset), status
  `provisional`, version `mg-746/1`.
- **MaskedSpan**: song (album track id), motif, track, voice, bar, barLast (1-based), notes (removed, >= 1).
- **ReprPairComparison**: representation, n, known, sizeA, sizeB, shared, resemblance, containment a in b, b in a
  (ratios absent when not known).
- **SpanRef**: track (name), label (section label, else type, else `bars A-B`), bar, barLast.
- **DupFlag**: kind (`whole`|`span`), representation, n, threshold, value, size_a, size_b, shared, direction (`a_in_b`|`b_in_a`, span only),
  spanA, spanB (span only).
- **ReferenceScreen**: detector name, version, threshold, per direction outcome (`hit`|`clear`) and max overlap.
- **PairResult**: a, b (song ids, album order a < b), whole comparisons (3), spans compared, spans too small, flags,
  reference, verdict (`flagged`|`clear`).
- **AlbumDupReport**: schema `mg.album.duplicates/1`, detector library (representations version, guard version),
  thresholds, min span set, bible motifs (name, status, reason), masked spans, not measured songs, pairs, verdict
  (`flagged`|`clear`|`too_few_songs`), statement.

Validation: songs with nullptr are `not_measured`; thresholds are constants; every list sorted deterministically
(album order, then representation order interval, contour, onset, then bar).
