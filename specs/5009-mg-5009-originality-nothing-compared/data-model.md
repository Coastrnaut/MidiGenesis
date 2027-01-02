# Data model: MG-5009

## Outcome of a screen report

| Word | When |
|---|---|
| `hit` | a rule of the mode found a shared passage |
| `clear` | no hit, and every reference was compared |
| `not_all_compared` | no hit; at least one reference was compared and at least one was not |
| `not_compared` | no hit; references were given and none was compared |
| `not_screened` | no reference was given, or no screened note starts in the chosen bars |

Checked in this order: no reference, hit, none compared, some compared, clear. The rule for the chosen bars comes last and replaces the word.

## `left_out` (only when it has an entry)

An array in the order of the references. Each entry:

| Field | Content |
|---|---|
| `source` | the label of the reference, as in `sources` |
| `reason` | `song_no_pitched_notes`, `reference_no_pitched_notes`, `song_too_short`, `reference_too_short` or `no_common_rule` |
| `text` | the reason as a sentence |

It's there for a hit too.
