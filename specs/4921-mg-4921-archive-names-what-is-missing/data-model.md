# Data Model: MG-4921

`HeadWithoutCopy`: `branch` (name), `revision` (its newest version), `reason` (`room`: more than 64 versions; `size`: a file above 16 MiB). Sorted by branch name.

| Newest version of a branch | Readable copy | Named |
|---|---|---|
| none | - | no |
| of `main`, files within the limit | always | no |
| shared with a branch that has a copy | the same files | no |
| of another branch, within the limit, a place is free | yes, newest branch first | no |
| of another branch, no place is free | no | `room` |
| a file above the limit | no; no place used | `size` |

`renders/index.json` keeps its form: every branch, with null names where there is no copy; `truncated` is true when any branch has none.
