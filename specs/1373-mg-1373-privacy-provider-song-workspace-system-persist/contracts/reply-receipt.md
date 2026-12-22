# Contract: reply receipt and recovery (MG-1373)

## Core API (include/midigenesis/ai/factory.h, mg_core, Qt-free)

```text
inline constexpr const char* kReplyReceiptSchema = "mg.factory.reply_receipt/1";
inline constexpr const char* kReplyReceiptFile = "reply-receipt.json";
// Empty when the attempt's saved reply may be adopted; else the first failed check:
// receipt_unreadable | run_id | cell | attempt | request_hash | reply_hash | joined_hash | route.
std::string replyReceiptMismatch(const std::filesystem::path& runDir, int cell, int attempt, const Json& record);
struct RunOptions { ... bool failReceiptWrite = false;  // test seam: the receipt write fails (MG-1373 FR-010) };
```

`recoverSending(runDir, now)` keeps its signature and return value (the cells it wrote a note for, adopted or not).

## Runner order per valid reply

1. `reply.txt` saved (atomic), 2. `joined.txt` saved when joined, 3. `reply-receipt.json` saved (atomic; on failure one
`receipt_unsaved` event, code `factory.io`, and go on), 4. `record.json` rewritten (unchanged), 5. `end` event.

## Recovery note examples

Adopted:
```json
{"schema":"mg.factory.recovery/1","state":"replied","class":"ok","code":"factory.recovered_from_disk",
 "reply_sha256":"<hex>","spend":"unknown_at_bound","recovered_at":0,"recovered_at_utc":"...","runner_pid":0,"epoch":0,
 "next_action":"the reply was saved before the runner ended; it was checked and kept (not resent)"}
```
Refused (stale copy):
```json
{"schema":"mg.factory.recovery/1","state":"uncertain","class":"uncertain","code":"factory.runner_gone",
 "receipt_refused":"run_id","spend":"unknown_at_bound", "...": "as today"}
```
No receipt: as today plus `"spend":"unknown_at_bound"`.

## Unchanged

- The record file is never rewritten by recovery. `spendSoFar` and the caps count the attempt at the worst case.
- Nothing is sent; `factory rerun --cell N` remains the only way to send a cell again, chosen by a person.
- Recovery runs only when a runner takes the folder (no live runner).

## Interface index

New schema row `mg.factory.reply_receipt/1` (regenerate with `mg_repo_check interface-index --write`). No new CLI
command or MCP tool.

## Test

`backlog.cap_0087.ac01_reconcile_dispatched_request_crash_r` (program `factory_reply_recovery_check`,
tests/privacy_provider.cmake).
