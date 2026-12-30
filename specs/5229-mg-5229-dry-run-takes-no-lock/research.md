# Research: A dry run takes no run lock and reads no key ring

Read on this branch, cut from check/gate-17-all. All places are in `tests/tools/real_validation.cpp`.

## Where a real dry run touches a live lane

| Place | What it does today |
|---|---|
| `run`, after `resolveShare` | asks for the run lock with a share and without practice answers; a dry run is not left out; exit 3 when it is taken |
| `resolveShare` | needs the folder of the key ring ledger; with a budget profile it reads the profile's ledger and the key ring ledger |
| `dryCaps` | reads the share's spend file, lists and reads the other shares' files, reads the key ring ledger |
| `creditGateRow` | reads the key ring ledger |
| `cmdFullSong`, `cmdProduction`, `limitReport` | read the share's spend file |
| `openSpendRecords` | reads the key ring ledger for the first line of the cost record file |

The money lock is not asked for: `spendLockGate` stops at once when the command line can't lead to a request.

## Decisions

**Read nothing recorded, instead of reading without the lock.** The ledger text says "reads no key ring or budget ledger". A reader can also stand in the way of the lane when it replaces its file, and it may see amounts of a
moment in which the lane is half done. Rejected: reading with the lock tried for a short time; it is still a lock that a paid run can meet.

**Say it in the plan.** The verdict compared the run with the amounts left. Without them "accepted" would promise too much, so the plan names what was not read. Rejected: a third verdict; readers of the plan file know two.

**Practice dry runs stay.** They read the file on their own command line. MG-1127 FR-005 and MG-5239 FR-028 are proven with them.

**No paths at all.** The share of a real dry run has no path to a record. So a later reader can't open one by accident: the empty path holds nothing. The places that would show an amount look at the mark instead of showing 0.

**Tests don't take the real lock.** The tool already has a seam that makes the lock impossible to make; the answer to the dry run would be the same as for a taken lock. A count shows that no lock was asked for.

## What the lead should know

- MG-1127 (passed) and MG-5239 describe the comparison of a dry run with the recorded amounts. For real dry runs with a share it ends here. Both need a line in their ledger notes.
- A person who wants the amounts asks `spend-total`; it takes no lock.
