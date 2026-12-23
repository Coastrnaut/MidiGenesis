# Data model: MG-4182

**Seam** (record.json `joined.seams[]`), new kind `inside_line`:
- `kind`: "inside_line"; `line`: the seam's line in the joined text (from 1)
- `reading`: "as_sent" | "with_break"
- `reason`: e.g. "only the reading as sent exports to MIDI", "both readings give the same MIDI" (a digit on both sides of the cut holds the cell instead, research 2026-12-22)
- `before`, `after`: up to 60 characters on each side of the seam (whole UTF-8 characters)
- `note`: "joined inside a line: <reason>"

**Join** (`joined`): `rule` "one_reading" when at least one seam inside a line was decided.

**Status** (`factory status` counts): `joined_inside_line`: the cells whose last attempt holds such a seam.

**Held** (`joined.note` with `factory.seam_unresolved`): names both outcomes, e.g. "the replies meet inside line N: both
readings export to different MIDI" or "neither reading exports to MIDI".
