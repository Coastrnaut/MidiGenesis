# Contract: booking, key ring file, pause, refusals

## Functions for other code

```cpp
// key_ring.h
struct HeldKeyRing { std::shared_ptr<void> lock; KeyRingLedger ledger; };
Result<HeldKeyRing> holdKeyRing(const std::string& pathUtf8, std::chrono::milliseconds wait = kKeyRingLockWait);  // 5 s
void KeyRingSession::followFile(std::string pathUtf8, std::chrono::milliseconds wait = kKeyRingLockWait);

// provider_pause.h
struct PauseResolution { PauseChoice choice; std::string targetProfile; bool consentConfirmed; ai::PriceTable prices; };
```

```cpp
// budget.h: FR-001 for an answer or an error; the closed list and "not sent" are asked before it
struct AnswerBooking { CostEstimate cost; bool priceUnknown; bool dearer; };
AnswerBooking bookAnswer(const PreflightEstimate& reserved, const TokenUsage& usage, const PriceTable& prices, const std::string& asked, const std::string& served, bool nameMissing);

// key_ring.h: called with the key's label and the part of an answer's cost above its reservation, before the file is taken (booked = false) and after it is written (booked = true)
void KeyRingSession::setExtraRecord(std::function<Status(const std::string& label, std::int64_t extraMicros, bool booked)> record);
```

Whoever saves a key ring file holds it: `holdKeyRing`, change `ledger`, `saveKeyRingLedger`, let go. One thread never holds the same file twice; a session that follows a file takes the lock itself.

## Error codes

| Code | When | What the person reads |
|---|---|---|
| `keyring.ledger_busy` | the lock wasn't free within 5 seconds (2 in the window) | "another program is using the key list; nothing was changed. Try again" |
| `keyring.lock_failed` | the lock couldn't be made | "the lock of the key list could not be made on this computer; nothing was changed" |
| `keyring.ledger_changed` | the file holds less than the run knew | "the key list is older than what this program has seen (a key or an amount is missing); it was left as it is" |
| `real.spend_lock` at the start | the money lock couldn't be made, before a key is read | "the lock that keeps two paid runs apart could not be made on this computer; no key was read and nothing was sent" |
| `real.spend_lock` before a later request | the same, in the middle of a run | "the lock that keeps two paid runs apart could not be made on this computer; this request was not sent" |
| `real.spend_lock` when records are compared or corrected | the same | "the lock that keeps two paid runs apart could not be made on this computer; nothing was changed or sent" |
| `keyring.ledger_busy`, `keyring.lock_failed`, `keyring.ledger_changed` in a run, before a request | the same three cases | "Paid Claude work stopped: another program is using the key list. The run was stopped; this request was not sent." or "... the lock of the key list could not be made on this computer. ..." |
| the same in a run, after an answer that cost more than was reserved | the amount can't be booked on the key | "Paid Claude work stopped: the cost of a request could not be recorded: another program is using the key list. 0.011306 USD are not yet counted on key "k1"; the next paid run counts them first. The run was stopped." |
| the same in the studio, after an answer that cost more than was reserved | the amount can't be booked on the key, and nothing notes it for later | "Paid Claude work stopped: the cost of a request could not be recorded: another program is using the key list. 0.011306 USD are not counted on key "k1". Start again to continue." |
| the same in a run, when a key without credit is to be marked | the mark isn't written | "Paid Claude work stopped: key "k1" has no credit left, and this could not be recorded: another program is using the key list. The run was stopped." |
| the same in a run, after an answer that cost no more than was reserved | the reservation stays | "Paid Claude work stopped: the cost of a request could not be recorded: another program is using the key list. Its worst case stays reserved on key "k1". The run was stopped." |
| `real.key_amount_missing` | a paid run starts and an earlier missing amount can't be booked | "0.011306 USD that an earlier answer cost are not yet counted on key "k1", and can't be counted now: <reason>. No key was read and nothing was sent" |
| `real.other_model` | a dearer model answered | "this run asked for claude-sonnet-5-5, and claude-opus-5-5 answered, which costs more. 0.020612 USD were booked for the answer. The answer is kept; the run was stopped" |
| `real.other_model` | a model without a known price answered, or the answer names none | "this run asked for claude-sonnet-5-5, and claude-invented-9 answered (or: the answer names no model): cost unknown. 0.020612 USD were booked for the answer, at the highest known price or as reserved. The answer is kept; the run was stopped" |
| `real.other_model`, the answer can't be used | the same cases, when a part of the answer is damaged or it broke off after its model's name | the same sentence with another end: "... The answer could not be used; the run was stopped" |
| `real.other_model` for each later request | the run has stopped | "another model answered an earlier request of this run; this request was not sent" |
| `real.key_amount_missing`, a damaged line | the run's own spend file has a damaged line that can have named a missing amount | "the spend file "r6-share-research.jsonl" holds a damaged line (line 3) that may name an amount not yet counted on a key. How to repair it: cli-backend-runbook.md, "A damaged line about a missing amount". No key was read and nothing was sent" |
| `budget.records_disagree` (as today, new for other shares) | a paid run starts, and the spend file of a share beside the key list differs from its journal | the text of today; its command names that share's file |
| `budget.share_unreadable` | another share's spend file can't be read or holds a damaged line | "the spend file "r6-share-engineering.jsonl" of another share can't be read" (or "... holds a damaged line (line 3)") "; what it holds can't be counted. How to repair it: cli-backend-runbook.md, "A damaged spend file of another share". Nothing was sent" (in the middle of a run: "This request was not sent"; in `spend-total`: "ERROR: the spend file ..., so more may be spent") |
| (no code) | a cheaper model answered; once in a run, and the run goes on | "real_validation: this run asked for claude-opus-5-5, and claude-sonnet-5-5 answered, which costs no more. The run goes on" |
| (no code) | a paid run starts and books what an earlier answer lacks on its key | "real_validation: 0.250000 USD that an earlier answer cost are now counted on key "k1"" |
| (no code, as today) | the lock for one key ring run at a time couldn't be made | "blocked: the lock that lets only one paid run at a time use the key list could not be made on this computer; nothing was sent" (or "nothing was changed", for a correction) |
| `ws.pause.price` | "wait and try again" without today's price for a request that had one | "the price of this model isn't known now, so the request can't be reserved; the pause stays open" |

A paid run that meets one of the three `keyring` codes, `real.spend_lock`, `real.other_model` or `budget.share_unreadable` stops: no further request, exit 3 (for the key list `real.record_write` names the file). In these texts of a run "nothing was changed" never stands once a request was sent (FR-029).

## What the paid client books

The table of FR-001 in [spec.md](../spec.md). `charged_usd` in the result line is that amount.

## Missing amounts in the spend file

New fields in the two lines of a request that went through the key ring, and two new kinds of line, written by the paid client only. None of these amounts is part of the share's sum: `charged_usd` holds the full cost.

```text
{"event":"dispatch","id":"<id>","worst_usd":0.012,"key":"k1","key_worst_usd":0.0093, ...}
{"event":"result","id":"<id>","charged_usd":0.020612,"key_missing_usd":0.011312, ...}      key_missing_usd only when it is above 0
{"event":"key_missing","id":"<id>","key":"k1","missing_usd":0.011312,"utc":"..."}          the same amount again, for version dcd82139a6
{"event":"key_booked","id":"<id>","key":"k1","booked_usd":0.011312,"utc":"..."}
```

Old records (dcd82139a6): `key_missing` has an id of its own (`missing#1@<time>`), no other line names the amount, and `key_booked` has no `booked_usd`: it means the whole amount.

| Which version reads | which records | What it finds |
|---|---|---|
| this one | its own | the amount, once |
| this one | dcd82139a6's | the amount; a damaged line that can have been a `key_missing` line stops the start |
| dcd82139a6 | this one's | the amount, from the `key_missing` line; nothing when the program ended before that line, and nothing for a corrected request |
| any before MG-5239 | either | nothing: it doesn't know missing amounts |

A damaged line in the run's own file can't have been a `key_missing` line when it still begins as a line about a request, an answer, a correction or a booking. The comparison with the journal finds those.

What FR-027 looks for, for each request: `key_missing_usd` or `missing_usd`, the higher of the two, or for a result line that a correction added (`reconciled`) its `charged_usd` above `key_worst_usd` (a correction adds this line for every request that has none); less every `booked_usd` with the same id. The order at an answer: journal, result line, `key_missing`, key ring file, `key_booked`. The order at the next start: key ring file, `key_booked`.

## Which command lines need a record

As in MG-4538's contract, with one change: `--preflight yes` without `--mock yes` needs a record like a paid run of that command, whatever else is on the line. Exit 3, `auth.missing`.

| Command line, no record | Exit | Key |
|---|---|---|
| any command that can send, no other option | 3 | not read |
| any of them with `--preflight yes`, alone or with others | 3 | not read |
| `--dry-run yes` where the command has it | 0, or 2 or 3 with its reason | not read |
| `fullsong --variant offline` | as a dry run | not read |
| `--consent denied` | 3, for a run that would use Claude | not read |
| `resolve` or `production --resolve ID` with `--choice abandon` | 0, or 2 or 3 with its reason | not read |
| `--help` as the command | 0 | not read |
| `--help` or a switch without a value after a command | 2 | not read |
| `spend-total`, `gen-census`, `gen-replay`, `fullsong-summary`, `dry-compare` | their own | not read |

## New and changed words for the owner

- The sentences in the table of error codes. New with ruling 469: `real.other_model` (three), `real.key_amount_missing`, `budget.share_unreadable`, the three of the key list in a run, and the line about an earlier answer that is booked at a start. New with ruling 477: `real.other_model` for an answer that can't be used, the line about a cheaper model, the hint how to repair a damaged file, and better words for a key without credit and for an older key list.
- Nothing else. No confirmation text names a number that this feature finds wrong.
