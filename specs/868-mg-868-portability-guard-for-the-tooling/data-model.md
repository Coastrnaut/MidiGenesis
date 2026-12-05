# Data model: Portability guard for the tooling

## Hit
| Field | Type | Rule |
|---|---|---|
| file | repo-relative posix path | a guarded file |
| line | int >= 1 | line of the construct (directive start, identifier, argument) |
| rule | enum | win-header, import-directive, msvc-pragma-lib, win32-call, shell-launch, shell-command, win-cmake, win-import-lib, shell-script-file |
| text | string | the matched token (header name, identifier, argument word) |

## AllowEntry
| Field | Type | Rule |
|---|---|---|
| file | repo-relative path | a whole file, never a directory (exclusions excepted) |
| rules | set of rule ids | only these rules are allowed for the file |
| kind | enum | permanent, temporary (with successor feature id), exclusion (out of scope, documentary) |
| reason | string | non-empty |

State: a permanent entry is `used` (at least one allowed hit) or `stale` (defect); a temporary entry is `used` or
`resolved` (note only).
