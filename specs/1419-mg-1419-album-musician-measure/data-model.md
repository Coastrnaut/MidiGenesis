# Data model: MG-1419

## AlbumFinding
- kind: `palette` | `reprise` | `near_duplicate`
- track (id), position (1-based)
- seam: {from, to, join (1-based)} or null with seam_note "no seam (one track)"
- palette: part, program, rule {field "palette", programs}
- reprise: motif, part (track name), voice, bar, bar_last, form, type, semitones, first_track, left_to_author true
- near_duplicate: other track, representation, kind (whole | span), value, threshold, span (this track), other_span
- statement (one line)

## AlbumFindings (mg.album.findings/1)
- findings (ordered: position, kind, bar, part), counts {palette, reprise, near_duplicate}, not_measured (track ids),
  motifs (name, status), note

## ArcBaseline additions
- rank (1 + orders strictly better), ties (orders with equal score, album order excluded when exhaustive),
  tie_statement (present when ties > 0); written by `studio album arc --rank` only
