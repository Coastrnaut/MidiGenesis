# Data model: classification table

`evidence/stale-refs.tsv`, tab separated, sorted by class, file and token.

| Column | Meaning |
|---|---|
| class | `fixed`, `noted`, `record` or `false positive` |
| file | file that holds the reference |
| lines | line number for fixed and noted rows; `-` for grouped rows |
| hits | number of hits in the row |
| token | the reference for fixed and noted rows; `-` for grouped rows |
| reason | why the class applies, or the new text |

Rules: every hit is counted in exactly one row; the sum of `hits` equals the scan's hit count; a `fixed` row's file
differs from the base revision; a `record` or `false positive` file may hold fixed rows too.
