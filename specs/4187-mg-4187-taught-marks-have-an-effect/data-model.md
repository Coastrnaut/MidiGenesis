# Data model: MG-4187

No stored data changes. Two in-memory shapes matter.

## Remark (an existing `Diagnostic`)

- `code`: one of the codes in contracts/check-findings.md
- `severity`: Note, never Warning or Error (lead's decision 1 of 23 December)
- `phase`: Expand for the two notes (made through the expander's `say()`), Check for the other five
- `span.line`: the KIT use's line, the LAYER line, the N line, the PAT line, the copy's PAT line, the SWING line or `swing=` PAT
  line, or the first listed M line
- `message`: begins `line N: ` and says what to write instead where the format has a way
- Rules: one KIT-over note per KIT use with `over` that removes at least one own-lane note; one LAYER note per (LAYER, section);
  one note per offending line or PAT; one `chart.velocity.late_at` per pattern listing its late-`@` lines.
- Check rules version: {id, chart version, drum row filled, MG-4187 notes}, twelve rows (contracts/check-findings.md); a song
  record's `check.rules` names one; `CheckOptions::marks` and `PostOptions::checkMarks` off check as `/3` to `/9`.

## Taught-mark row (test only)

- `mark`: the mark or option as the song sheet writes it
- `with`, `without`: two small funk charts, identical except for the mark
- `code`: the remark expected when the MIDI of `with` and `without` is the same
- Pass rule: MIDI differs, or `check(with)` holds `code` and `check(without)` does not.
