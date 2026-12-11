# RP-222 deviation 002: check fixes, before any leg ran

Date: 2026-12-10 (EST). Status: dated deviation note, written before any leg ran and before any receipt was filled.
Doc-only research record.

- Applies to: `after-t6/rp-222-reproduction-tracks.md` at e5f633a17 (blob sha256
  b5c46ad928b0124987436780b37113b5e52cd9cc7c51c54194e08c87a5a8f60e) and its deviation 001 (commit 848405f37, blob
  sha256 903f17b7a318d8d604ba846ee1788ef35f5f09d3f4c9533eadb84cdcc889de2a).
- Findings from: `after-t6/check-rp208-222-deviations.md` (non-writer check, commit 90689f6ae, blob sha256
  c3d67b8504c1280277ee806b78f7d8aad9788b5185ed39975f1630e22bbe28f9), §3 and §4 (K-6).
- Precedence: where this note differs from deviation 001 or the protocol, this note governs. Neither is edited. Under
  deviation 001's X-1 rule this note's commit and blob sha256 go in each receipt header.
- Written by a research writer agent who wrote neither the protocol, deviation 001 nor the check. Outcome-blind: no
  rulings file, cells file, MidiGenesis-out content, lane log, reproduction output, run folder or result file was
  opened, and no held-out path was opened, listed or searched. Nothing was built, run or sent. 0 USD.

## 1. Fixes

### K-6 (minor): stalled means a silent log and no live process

Replaces deviation 001's 222-5 stall rule ("no new line in the leg's log for 2 hours means stalled").

- A leg is **stalled** only when both hold: no new line in the leg's log for 2 hours, **and** no live process of the
  leg. A process of the leg is one the leg's driver started and recorded by its process id; liveness is checked on
  those recorded ids only, never by matching command lines (the project's own heartbeat rule).
- A leg whose log is silent for 2 hours while a recorded process is alive is not stalled. The silence is noted in the
  receipt with its times, and the leg's time bound (24 h or 72 h, unchanged) still applies.
- A stalled leg is stopped and labelled `unavailable (stopped: stall)`, as before. The receipt lists the last log line
  time and the process check (ids and time).
- Reason: a single long step that writes no log line (a build or a long test) would otherwise be stopped while healthy.

## 2. Deadlines

| Item | Deadline |
|---|---|
| K-6 stall rule | in force now; before the first leg |

## 3. Disposition table

| Check item | Severity | Disposition | Where fixed |
|---|---|---|---|
| K-6 | minor | fixed: stalled = no new log line for 2 h and no live recorded process; time bounds unchanged | §1, K-6 |

Counts: 1 item; 1 fixed; 0 deferred; 0 rejected. The check found no other item for RP-222.
