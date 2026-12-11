# Data model: RP-233

## MatchRow (`docs/lab/research-review-audit/rp-233/inventory.tsv`)

| Field | Values | Rule |
|---|---|---|
| path | in-scope path (RP-189 row) | |
| line | line number; 0 for a path match | |
| kind | `text` or `path` | |
| term | the matched word, lower case | one of `terms.txt` |
| class | `live`, `kept`, `other-meaning` | research.md D3 |
| reason | empty for live; else one reason value | first rule in research.md D3 order |

No line text is stored (keeps the table small and quotes no record).

## AllowListEntry (`allow-list.tsv`)

| Field | Values |
|---|---|
| kind | `file`, `folder`, `name` |
| value | repository path, path prefix ending in `/`, or a bare name |
| reason | one reason value (spec Terms) |

Validation: no live row's path is covered by a `file` or `folder` entry; every kept row is covered by an entry of its
reason, or (for `frozen-name`) by a `name` entry. Other-meaning rows need no entry; the B27 check is told the two
other-meaning rules (python `round(`, the English phrases) in contracts/allow-list.md.

## TermList (`terms.txt`)
One lower-case word per line, no comments, 27 words.
