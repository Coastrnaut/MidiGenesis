# Data model: range bounds by program

## RangeFamily
- `family`: keyboard | guitar | bass | strings | voice | brass | winds | synth | other.
- `open`: true when no bound applies.
- `low`, `high`: sounding MIDI bounds when not open.
- Chosen by program (0..127) and the industrial-lead flag; table in spec FR-002.

## LaneReport (one per non-drum lane, file order; lanes sharing a name are separate rows)
- `name`, `program` (after the rules override), `role` (role word), `family`, `low`/`high` or `open`.
- `notes`, `out_of_range`, `margin` (largest semitones past the broken bound).
- `role_agrees` (FR-004 mapping), `diagnostic` (present when margin > 12).

## Range fault line (existing `faults.list` entry, family range)
- detail `note N outside LO..HI`, plus `; role check: program P is <family>, lane role <role> (agrees|disagrees)` when
  the note's margin exceeds 12.
