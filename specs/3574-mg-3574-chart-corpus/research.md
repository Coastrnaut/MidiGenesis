# Research: MG-3574

## R1 Effective source and raw reply in a delivered folder
- Decision: effective source = `source.txt`, or `source - version N.txt` for `<title> - version N.mid`; raw reply = `<replies>/NNN/reply.txt`, two-digit folder fallback, else `reply-original.txt`, else the source.
- Rationale: industrial `cli/factory.py` (read only) writes `source.txt` as exactly what the MIDI was built from, numbers later versions this way, and writes `reply-original.txt` only when the raw reply differs. Industrial reply folders `01`..`14` use two digits.
- Alternatives: re-deriving the joined or repaired text from `stream.jsonl` (rejected: the delivered source is the record).

## R2 Raw first pass
- Decision: if the raw bytes equal the source bytes, reuse the parity match; else rebuild the raw text alone and compare canonically.
- Rationale: one build per song in the common case; the comparison is the MG-3572 canonical listing, so the two columns are comparable.

## R3 Funk build date
- Decision: the date that follows the funk credit text inside the delivered MIDI (the builder wrote it there) as `build_date`; empty for industrial or when absent.
- Rationale: exact and portable; file times change on copy and need a time zone. The date only feeds the credit text, which the canonical listing ignores.
- Alternatives: the MIDI's last-write date (rejected: copy time and local time zone).

## R4 Order
- Decision: rows in an ordered map keyed by (song number, folder name); no new sort call, so no order_sites row.
