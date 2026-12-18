# Data model: MG-3682

## Directive type (from the MG-3674 catalogue, read only)

| Field | Meaning |
|---|---|
| id | `<family>.<name>`; 50 distinct ids; some appear in two catalogue rows (per-dialect version ranges) |
| family | header, pattern, section, take or other |
| funk, industrial, min_version, max_version | where the catalogue lists the type (the generator's in-place set) |
| form | the line form the generator writes; its first word is the leading word checked in the entry |

## Reference entry

| Field | Meaning |
|---|---|
| id | the heading's backticked id |
| Syntax | line forms with placeholders in angle brackets |
| Where | header, pattern or section (or anywhere, for `other.unknown`) |
| Accepted | per dialect and version: accepted, or refused with its code |
| Units and ranges | steps, ticks, half steps, percent, MIDI values, with inclusive bounds |
| Effect | the built notes and events: lane, tick, length, velocity, controller or bend values |
| Precedence | interaction with other directives |
| Refusals | each refusal: condition, code, severity |

## Example

| Field | Meaning |
|---|---|
| name | a test-known label (swing_precedence, take_over_kit, tempo_twice, unknown_outside, unknown_pattern, unknown_section) |
| dialect | funk or industrial |
| text | the chart, LF line ends |
| facts | held in the test: the notes, events or codes the entry states |

## Leading-word exemptions

Exempt ids: `pattern.drum_row`, `section.use`, `section.use_flag`, `section.use_options`, `section.mute`,
`section.derive` and `other.unknown`. Their forms start with a drum name, a place or a made-up word.
