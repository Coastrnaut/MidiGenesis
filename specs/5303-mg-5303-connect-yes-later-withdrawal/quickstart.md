# Quickstart: how to check it

Tests only; no provider, no real key store, no real settings. Build with the usual preset, then run:

| Test | Shows |
|---|---|
| `core.claude_connect` | the order of the port's calls: the yes is noted before the first page is asked; a withdrawal found before the key: no other call; found at the permission: rollback; both texts |
| `test_claude_connect` | the studio's own commit step: "Revoke all" and "Revoke consent" from a second store while the list is fetched; from the same program, stored and not stored; between look and saving; damaged and missing entries; earlier key, permission and settings; withdrawals from before the press, of another model, of Claude Code; the record unreadable at the press; the next press connects |
| `test_connect_claude_dialog` | the window: the yes is noted at the press, before the first page is asked, and again at "Use (model)"; the sentence it shows |

Before the code only the tests commit is checked out: all three must be red at the new cases. `onlyALaterWithdrawalOfThisPermissionStopsIt` is green there already: it guards against refusing too much. After the code all are green, with no older expected value changed. `backlog.mg_4365.*` stays green on both: the rule itself is as it was.

By hand, for a person with two windows (not needed for the gate, contacts Claude): press **Connect**, then at once **Revoke all** in the other window. The first one says "Connecting was cancelled. Nothing was stored. (the consent was withdrawn)".

Planted faults, described only (they need the owner's yes): `5303-number-of-the-saving` stores the permission with the number at the saving instead of the press; `5303-no-second-look` leaves out the look after the permission was stored. Each must turn `test_claude_connect` red.
