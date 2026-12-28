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

Whoever saves a key ring file holds it: `holdKeyRing`, change `ledger`, `saveKeyRingLedger`, let go. One thread never holds the same file twice; a session that follows a file takes the lock itself.

## Error codes

| Code | When | What the person reads |
|---|---|---|
| `keyring.ledger_busy` | the lock wasn't free within 5 seconds (2 in the window) | "another program is using the key list; nothing was changed. Try again" |
| `keyring.lock_failed` | the lock couldn't be made | "the lock of the key list could not be made on this computer; nothing was changed" |
| `keyring.ledger_changed` | the file holds less than the run knew | "the key list is older than what this run has seen (a key or an amount is missing); it was left as it is" |
| `real.spend_lock` at the start | the money lock couldn't be made, before a key is read | "the lock that keeps two paid runs apart could not be made on this computer; no key was read and nothing was sent" |
| `real.spend_lock` before a later request | the same, in the middle of a run | "the lock that keeps two paid runs apart could not be made on this computer; this request was not sent" |
| `real.spend_lock` when records are compared or corrected | the same | "the lock that keeps two paid runs apart could not be made on this computer; nothing was changed or sent" |
| (no code, as today) | the lock for one key ring run at a time couldn't be made | "blocked: the lock that lets only one key-ring run go at a time could not be made on this computer; nothing was sent" (or "nothing was changed", for a correction) |
| `ws.pause.price` | "wait and try again" without today's price for a request that had one | "the price of this model isn't known now, so the request can't be reserved; the pause stays open" |

A paid run that meets one of the three `keyring` codes or `real.spend_lock` stops: no further request, exit 3 (for the key list `real.record_write` names the file).

## What the paid client books

The table of FR-001 in [spec.md](../spec.md). `charged_usd` in the result line is that amount.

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

- The sentences in the table of error codes.
- Nothing else. No confirmation text names a number that this feature finds wrong.
