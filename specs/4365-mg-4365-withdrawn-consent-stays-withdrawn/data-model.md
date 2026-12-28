# Data Model: A withdrawn consent never comes back by itself (MG-4365)

## New: withdrawal

See [contracts/withdrawal-record.md](contracts/withdrawal-record.md).

## Changed: one more field, `after`, written only when above 0

| Consent | Stored in | Read again |
|---|---|---|
| provider, mock, replay | `consent-store.json`, in the grant | with every load; covered grants are left out of the result |
| provider, "this session" | memory | before each send |
| AI verbs, per song | `claude-api/projects/<song>/consent.json` | before each send |
| Claude Code, per song | `claude-cli/cli-route.json`, in the song's entry | the entry as today; the withdrawals before each send |
| song batch | `consent.json` of the batch | before each song |

Older programs ignore the field and drop it when they write the file. The consent then counts as given before every withdrawal: the person is asked
once more.

## In memory

| What | Rule |
|---|---|
| withdrawal that could not be stored | counts in this program for what it covers; a new yes for one way takes only this way out; the grants it covers leave `consent-store.json` all the same |
| entries already read | kept by number; they never change |

## States of a consent

`given (after n)` -> covering withdrawal with a number above n -> `taken back`, for ever. A new yes is a new consent with a higher `after`.
