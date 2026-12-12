# Data model: MG-1025

## SaveOptions
| Field | Default | Rule |
|---|---|---|
| keepBackup | false | copy old target to `<target>.bak` before replace (overwrite existing .bak) |
| failAt | SaveStep::None | test only: fail at Create, Write, Flush, Backup or Replace |
| pauseBeforeReplace | false | test only: block forever after flush (kill test) |

## SaveStep -> error code
| Step | Code | Old target after failure | Temp after failure |
|---|---|---|---|
| Create | io.open | unchanged | none |
| Write | io.write | unchanged | removed |
| Flush | io.write | unchanged | removed |
| Backup | io.backup | unchanged | removed |
| Replace | io.rename | unchanged | removed |
| Durable (POSIX folder fsync) | io.rename | NEW content in place | none |

## Read result
Content (possibly empty) or `io.not_found` (missing or not a regular file size), `io.too_large`, `io.open`, `io.read`.

## CaseRule
`Exact` (component comparison as std::filesystem::path) or `Insensitive` (ASCII and Unicode simple lower-case of each
component, as ws_cli does on Windows).

## Temp name
`.<target filename>.<pid>-<counter>.tmp` in the target's folder.
