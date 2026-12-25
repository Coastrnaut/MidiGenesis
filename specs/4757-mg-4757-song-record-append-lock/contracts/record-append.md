# Contract: adding an entry to a record

Applies to `factory record event`, `factory decision add`, `factory rebuild`, `factory post`, `factory record from-cell` and the Factory panel (note, decision, rebuild).

| Situation | Code | Command exit | Log afterwards |
|---|---|---|---|
| added | - | 0 | one line more |
| another program holds the record for more than 5 seconds | `factory.record_busy` | 5 | unchanged |
| the log has another length than was read | `factory.record_busy` | 5 | unchanged by this program |
| the line could not be written | `io.open`, `io.write`, `io.flush`, `io.disk_full` | 3 | earlier length; no file when there was none |
| the unfinished line could not be removed | the same codes, names the file | 3 | an unfinished line stays |
| the log was broken before | as before (`factory.record_chain`, `factory.record_schema`) | 5 | unchanged |
| a header exists when a new one gets its name | `factory.record_exists` | 5 | the existing header is unchanged |

Order: take the lock, read, check, build the line, compare the length, write, release.
