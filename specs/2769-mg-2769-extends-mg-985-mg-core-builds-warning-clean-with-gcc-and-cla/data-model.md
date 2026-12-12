# Data model: MG-2769

**Order site row** (`tests/core_standalone/order_sites.tsv`, tab-separated, `#` comments, sorted by file then line text)

| Column | Rule |
|---|---|
| file | repository path inside the MG-984/985 core folders |
| count | 1 or more; number of identical trimmed lines in that file |
| reason | `values`, `total`, `not-output`, `open-tie` |
| note | why; for `open-tie` it starts with an MG id |
| line | the trimmed source line (last column, may hold any character but a tab) |

Unique key: file + line.

**Receipt** (`<build>/note_identity/receipt.tsv`): header rows `platform`, `compiler`, `commit`, then 40 rows `cell`,
`kind` (`notes` or `identity`), `hash`, sorted. Platform is `windows-x64`, `linux-x64` or `macos-arm64`.
