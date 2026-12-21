# Data model

**Contract row** (one line of `lab-outputs.tsv`, tab-separated, `#` starts a comment)

| Column | Meaning | Rule |
|---|---|---|
| output | `arm`, `labels`, `detect` or `rank` | any other value is refused |
| field | dotted path from the root of the output; `[]` after a name means every element of that list | not empty |
| kind | `string`, `integer`, `number`, `boolean`, `array` or `object` | an integer is also a `number` |
| reader | repository path of the source file that reads the field | the file exists and holds the last field name in quotes |

`output` + `field` + `reader` is unique. For `arm`, `detect` and `rank` the root is the `result` of the answer; for `labels` it
is the label file that `lab plant --labels-out` writes.
