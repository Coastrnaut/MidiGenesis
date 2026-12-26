# Data model: MG-4716

## Call record line (`mg.studio_api_call/1`, schema id unchanged)

The open line is as today (`src/ai/api_verb_route.cpp:359-376`) plus one optional field:

| Field | Rule |
|-------|------|
| `journal` | **new**. `"project"` when the reservation is in the project's journal. Absent (every line written before MG-4716) means the shared journal. Any other value: the call is still shown as open; `journalPathFor` returns no path |

Close and resend lines are unchanged. Pairing: an open line with no close line of the same `call` number in the same file is
an open call.

## OpenCall (`include/midigenesis/ai/api_verb_route.h:80-87`)

| Field | Change | Source |
|-------|--------|--------|
| id, call, project, model, keyLabel, at | unchanged | open line |
| worstMicros | **new** | `worst_micros`; -1 when missing or unreadable (the notice then says "reserved amount unknown", never 0) |
| mock | **new** | `mock`; false when missing |
| journal | **new** | `journal`; empty = shared |
| group | **new** | from the state of the line's `reservation` in the journal from `journalPathFor`, read with `journalRequestDetails` (`budget_journal.h`): `reserved`/`dispatched` → Held; `uncertain` → NoKnownOutcome; `charged` → Booked; `rate_limited`/`spend_refused`/`not_sent` → NoCharge; an entry counts only when it also names this call's request (an entry not named "api-call-N" by its id alone); not found (or the journal file known not to exist) → NotInRecord; not found in a journal with a damaged line, or an unknown `journal` value → EntryDamaged; journal unreadable (its existence check failing included) → RecordUnreadable |
| resentAt | **new** | `at` of a later `resend` line whose `resend_of` is this call's id, only when the new call's open line (the open line written for that resend) exists; -1 otherwise (a mark only; the group is unchanged) |

Held and NoKnownOutcome calls count against the cost limit; NotInRecord calls may not, EntryDamaged calls may, RecordUnreadable
calls cannot be known (the AI verbs' Claude API sends are refused while the journal can't be read). All five are "with no
known outcome" (the status count and MG-4666's number), and so are the unlisted held requests (`unlistedHeld`); Booked and
NoCharge hold no amount. Group order: Held, NoKnownOutcome, NotInRecord, EntryDamaged, RecordUnreadable, Booked, NoCharge. A settle line alone never makes a call Booked.

## OpenCallsRead (new)

| Field | Rule |
|-------|------|
| calls | open calls of one project, oldest first (`at`, then `call`) |
| unreadableLines | lines of `calls.jsonl` that could not be parsed (torn or corrupt); skipped, never repaired |
| folderUnreadable | true when `claude-api/` or the project folder exists but cannot be listed or read |
| missingRecord, missingRecordCostUnreadable | MG-4776: calls.jsonl gone beside a spending record that shows requests, or that is damaged or can't be read |
| unlistedHeld | requests the song's spending record holds as reserved, dispatched or uncertain under "api-call-N" that no open line lists (FR-011) |

States: no folder or no file -> empty, not an error, nothing created.

## Notice (new, text only in the core)

| Element | Rule |
|---------|------|
| shown | `calls` not empty, or damaged or newer lines, or `missingRecord`, or `folderUnreadable`, or `unlistedHeld > 0` |
| lines | at most 20 calls in all, in group order Held, NoKnownOutcome, NotInRecord, EntryDamaged, RecordUnreadable, Booked, NoCharge (newest first within each; the 20 newest calls in all; every group with calls keeps its sentence), each: time (UTC), model, key label, reserved amount in USD (Held and NoKnownOutcome), ", highest possible cost X USD" (NotInRecord, EntryDamaged, RecordUnreadable, when known), ", sent again by you <time>" when resent, ", mock, never charged" for mock calls |
| where | message box, or the status-line count in a window that asks no questions |
| overflow | "and N older ones" at the end of a group with calls not listed |
| effects | none: no route, no provider, no file written, no reservation settled |

Lifecycle: shown at every opening while a call stays open; it goes only when a close line exists for the call, written by
MG-4666's explicit step. Nothing records a late answer after a stop. Dismissing it changes nothing.

## Files under `claude-api/`

| Path | Role | Written after MG-4716 |
|------|------|-----------------------|
| `budget-journal.jsonl` | shared journal of earlier versions | never by this feature; only MG-4666's settling of one of its own held reservations |
| `projects/<key>/budget-journal.jsonl` | **new** project journal | every new reservation and settlement of that project |
| `projects/<key>/calls.jsonl` | call records | unchanged (open line gains `journal`) |

No lock file: the limit lock is a named process lock.

## Limit check (before each reservation)

```text
others = sum over the shared journal and every other projects/*/budget-journal.jsonl of (settled + held + reserved)
         (a projects/ folder that cannot be listed refuses, as an unreadable journal does)
room   = max(0, cap - others)
reserveAndDispatch(pot, worst, stamp, room, id)   on the project journal, under the named limit lock
```

An unreadable journal refuses the send before the reservation (`route.api.limit_unreadable`); a lock timeout refuses with
`journal.lock_timeout`; over the room refuses with the journal's `journal.over_pot`. Each refusal is before the open line and
sends nothing.
