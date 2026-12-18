# Data model: MG-3532

**Table** tests/docs/failure_paths/failure-paths.tsv: UTF-8, tab separated, lines starting with `#` are comments, the
first other line is the header `id area kind path tests guide status reason` (tab separated).

| Column | Rule |
|--------|------|
| id | `S-NN` studio, `C-NN` song command line, `T-NN` tool servers; unique |
| area | `studio`, `cli` or `tools`, matching the id prefix |
| kind | `failure`, `cancel` or `recovery` |
| path | plain words, not empty |
| tests | comma-separated registered test names, or `-` |
| guide | `<repo path>#<heading text>`, or `-` |
| status | `covered` (tests and guide given) or `open` |
| reason | empty for covered; for open, what is missing |

No `;`, `[` or `]` anywhere in the file.
