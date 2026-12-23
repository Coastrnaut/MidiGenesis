# Data model: MG-4251

## `join_checks` in the arm (`mg.factory.arm/1`)

A list of 1 to 5 names in the order `part_length`, `unplaced_part`, `drum_rows`, `empty_bar`, `line_twice`, each at most once. Only with route `cli` and
`"allow_continuation": true`. Missing: no check holds. The field is part of the arm's label and of the plan's hash.

## `joined.checks` in an attempt's `record.json`

| Field | Meaning |
|---|---|
| `version` | 1 |
| `checked` | false: the text can't be read in the run's dialect (or either), so nothing was looked for |
| `signs` | a list; empty: no sign was found |
| `note` | only when nothing was looked for or nothing was found: "not checked: the text does not read as a chart", or "no sign of a lost line was found; some losses cannot be seen from the text alone" |
| `signs[].check` | the name of the check |
| `signs[].line` | a line of the joined text, from 1 |
| `signs[].note` | a sentence with the name of the part |
| `signs[].held` | true when this sign held the song |

## A song held by a check

| Field | Value |
|---|---|
| `state`, `code` | `held`, `factory.seam_unresolved`, as for every held join |
| `joined.resolved` | false |
| `joined.note` | "a line may be missing or doubled at the cut (join check NAME, line N): SENTENCE"; more signs follow after "; " |
| `joined.held_text` | an object: `file` (`joined-held.txt` in the attempt's folder), `sha256` and `seams` of that text |

After a person's acceptance the song's text is `joined.txt` with the same hash, and `checks` stays in what the program reads as the song's record. The
stored record keeps its bytes.
