# Contract: adding an entry to a record

Applies to `factory record event`, `factory decision add`, `factory rebuild`, `factory post`, `factory record from-cell` and the Factory panel (note, decision, rebuild).

| Situation | Code | Command exit | Log afterwards |
|---|---|---|---|
| added | - | 0 | one line more |
| another program holds the record for more than 5 seconds | `factory.record_busy` | 5 | unchanged |
| the log has another length than was read | `factory.record_busy` | 5 | unchanged by this program |
| the line could not be written | `io.open`, `io.write`, `io.flush`, `io.disk_full` | 3 | earlier length; no file when there was none; a foreign line that came in between stays |
| the unfinished line could not be removed | the same codes, names the file | 3 | an unfinished line stays |
| the log was broken before | as before (`factory.record_chain`, `factory.record_schema`) | 5 | unchanged |
| a header exists when a new one gets its name | `factory.record_exists` | 5 | the existing header is unchanged |

Order: take the lock, read, check, build the line, compare the length, write, release.

The table is about the log. What the command leaves beside it when an entry is refused or fails:

| Command | Left behind | Again |
|---|---|---|
| `factory record event`, `factory decision add` | nothing | the same command |
| `factory post` | the attempt's folder with its files, and the entries added before this one | the same command makes a new attempt |
| `factory deliver` | the album files, the print and the index row; only the "delivered" entry is missing | the same command; it adds what is missing (MG-4777) |
| `factory record from-cell` | nothing of its own (MG-4758) | the same command |
