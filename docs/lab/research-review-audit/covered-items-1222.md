# Which open research items can close because the work they waited for is done? (2026-12-22)

Group R28. No product program was run. Everything about the code is by reading.

## Question

In the research ledger 367 items are pending. The outcome of 189 of them begins with "covered" (113), "duplicate" (58) or
"not-worth-it" (18). Which of these can close now, and which must stay open?

## Inputs

| Input | Revision | sha256 |
|---|---|---|
| Research ledger, `docs/lab/paper/ledger.json` | 0568c08b85 | fd1f279c3ad1bd943e9cd484ea8e1a7ff06f6ca4ae74480386054eabb8d516fd |
| Engineering ledger, `.autonomy/ledger.json` on main | e3683f3b42 | 0392c24bd23af3545e6c6efd5717249ae4872357c668c5d7933b0697946a4ed7 |
| Item tables, `rp-loop-a.tsv` to `rp-loop-y.tsv` beside this page | 0568c08b85 | in Git |

The engineering ledger has 4,160 features: 1,909 pass, 2,240 pending, 8 blocked, 3 in progress.

## Rules, written before the answers were given (2026-12-22 18:31 EST)

The items and their tables were read before this page was written. No answer had been given.

1. **Covered.** Each part of the item's own acceptance is compared with the acceptance text of the id that should cover it.
   - *Close*: every part has a finished id whose text asks for that part, or a finished research page that answers it, and no
     note on that id names a fault or an unmet promise on the same point.
   - *Keep*: at least one part has no finished work. The first missing part is named.
   - *Wrong*: a named id does not ask for the part it was named for. The item stays open and the better id is given if one exists.
   - An item that the owner has parked stays open. Parked is not done.
2. **Duplicate.** The item's parts are compared with the text of the item it repeats.
   - *Close*: the other item is done and its result answers every part.
   - *Keep, can be merged*: the other item is open and its text already asks for every part. Closing it as "superseded" loses
     nothing. This is a choice of the lead and is listed apart.
   - *Keep, a part would be lost*: the other item does not ask for a part. The part is named.
3. **Not worth it.** The work was not done, so the acceptance is not met. Such an item never closes as "done". It can only be
   given up, as "superseded", by the lead or the owner. Each gets one line: is something still useful in it, and where is that kept?
4. A pass of an id is never enough alone. Where a close rests on code or a test, the file is opened again on main at e3683f3b42.
5. **Planted cases for the script that joins ids and states:** an item that names one pending id, an item that names an id that
   does not exist, and an item whose passed id has a fault note. None may come out as "all ids pass".
