# Converge: MG-5223, a factory job looks at the stop again after the usage reading, before a paid song starts

**Who:** an outside reader who did not build this feature. Read only: I built nothing, ran nothing and ticked nothing.
**Read at:** main 06b817af03 (code 69ac74aed6; the spec folder is the same).
**Fault evidence:**
- `closeout/judge-faults-34a.md` (F34, run on 69ac74aed6): 5223-A, C, D and E were caught.
- `closeout/judge-faults-18.md` (F18, run on bbeace9d79, after the join with MG-4562): 5223-B, F and G were caught.
- My own earlier readings: `judge-5223.md` (b2a6e95dc7) and `judge-5223-join.md` (651a69266c).

**Code:** src/ai/factory/factory_run.cpp. The places named below:

| Name | Line | What it is |
|---|---|---|
| `look()` | ~:1309-1357 | every stop, then kClosing |
| `readUsage()` | ~:1358-1384 | the usage reading |
| `gate()` | ~:1386-1392 | look, read, look again; the hold is reset |
| the wait | :1441-1452 | waits while a song is being closed; the 60 s line at :1479-1480 |
| `closing` | :1191-1197, insert :1534-1535, erase :2016-2017 | the songs being closed |
| `lastLook` | :1304-1307, :1335 | MG-4562's look before the program starts |

Line numbers move a little between 651a69266c and 69ac74aed6; the order is unchanged.

**Tests:**
- core.factory_run (tests/core_standalone/factory_run_check.cpp): `noStop` :558-658, `stopFromAnotherReply` :297-465, `stopDuringReading` :466-556.
- cli.factory_stop_during_usage (new).
- cli.factory_auto_usage and cli.factory_unsaved_two_jobs (counts adjusted; SC-005 explains why).

All of them pass in gate 10 (MG-1807 run 20261227T200616Z, 5175 passed, none failed).

## Verdict

**Converged in code and tests.** No money gap: a song is never booked after a stop that was seen, every case of MG-4562's dropped checks is covered, nothing is sent twice and no booking is lost. The reasons are in `judge-5223-join.md`, part 1.

These findings are open (none of them is in the code):

- **C-1 (wording).** spec.md :179, the FR-005 row, still says the existing cases of cli.factory_auto_usage and cli.factory_unsaved_two_jobs "stay unchanged". SC-005 (:201-215) explains the two changed counts; the row should say so too.
- **C-2 (wording).** The README sentence quoted in the Assumptions ("Page:") differs from docs/cli/README.md:784-785. The README is right: the closing wait holds "on every route" (FR-009). Bring the quote in line.
- **C-3 (low).** The song cap (`factory.cap`, in the Stops table) has no case of its own. In behaviour it is safe: `res.sends` only grows at the booking, under the start lock, and `look()` checks the cap before every booking. A song being closed can't change it. Name this in the table's test column, or add a case.
- **C-4 (records).**
  - The faults B, F and G were run on bbeace9d79, not on main. Since then factory_run.cpp gained 87 lines (MG-4848, MG-4852, MG-4810), none of them in `gate()`, `look()`, `closing` or the 60 s line. The join-faults copies of A, B, E, F and G apply to 69ac74aed6.
  - The join-faults copies of C and D don't apply to 69ac74aed6 (factory_run.cpp :2021 and :1441). F34 ran C and D on main, so it used newer copies. Name those files in the T016 line.
- **Words for the owner:** the 60 s line (FR-010) and the README sentence are still without the owner's yes (`owner-texts-joint.md`, no. 38).
- **Still open in tasks.md:** T016 (the faults run with the owner's yes: F34 + F18 can be named), T017 (gate 10's product guards; the generated lists commit), T018 (this file).

## Requirements

| Req | Code | Test | Status |
|---|---|---|---|
| FR-001: look at every stop after the reading, right before the booking | `gate()`: `look()` again after `readUsage()`; the booking follows under the same lock | core.factory_run `stopDuringReading` (STOP, PAUSE, Offline, Local only, consent removed or another plan, another login, taken over, QUIET); money-cap; cli.factory_stop_during_usage | met. Fault A (F34) and B (F18) are red |
| FR-002: no start while another song is being closed | `closing` is filled right after the send returns; the wait at the loop top; `look()` returns kClosing | `stopFromAnotherReply`: 15 reply kinds, 2 unsaved files, record, unsettled, repeated-error, model-changed, ends-during-reading | met. C (F34) and D (F34) are red |
| FR-003: after the wait, from the first look; usage read again | `kClosing` returns to the loop top; `gate()` runs anew | `noStop` good-2-jobs and good-3-jobs (:569 "its usage was read again") | met |
| FR-004: a booked song is not cut | the booking is under the start lock; `lastLook` refuses only stops, never "being closed" (:1302 comment) | `stopFromAnotherReply` :439, :461: "song 2 was booked before and is stored" | met |
| FR-005: no other text, code, exit code, event kind or record field changes | only the FR-010 line is new; codes and texts as before | existing cases; two counts changed (SC-005) | met; wording C-1 |
| FR-006: the wait always ends; no job waits for itself | the erase is the last step of the loop body, with no return between insert and erase; `notify_all`; the waiter only waits for others | good-1-job (:581: never waits for itself); E (F34) is red only through the test's 120 s limit | met |
| FR-007: without a stop every song is sent once, also with the wait for a reset | as FR-003 | good-1/2/3-jobs (4 sends each); reset (:593) | met |
| FR-008: a song kept from starting has no attempt | nothing is written before the booking | every case checks that no attempt folder exists for the kept-back song (`c.ends(..., sends)`) | met |
| FR-009: FR-001/2/4 on every route, also without a reading | without a reading `gate()` is a single `look()`; `closing` applies to every route | no-reading-record, no-reading-weekly (:443-461), line-no-reading (:637-649) | met |
| FR-010: one line after 60 s, per route | :1474-1481 | line (:624, once), line-no-reading (:649, "record", not "usage"); :558: 60000 by default | met. G (F18) is red. Words wait for the owner |
| FR-011: a hold found by the first reading doesn't count after a wait | `gateHold.reset()` when `gate()` doesn't return kGo | hold-gone (:604) | met. F (F18) is red |

## Success criteria

| SC | Evidence | Status |
|---|---|---|
| SC-001: 0 paid songs after each kind of stop | core.factory_run: each kind ends with its code and its count of sends; red5223-ctest.log (red before the repair), gate 10 green | met |
| SC-002: STOP during the first reading: 0 songs sent | cli.factory_stop_during_usage :153-154; core stop-file | met |
| SC-003: 4 songs without a stop with 1, 2 and 3 jobs, each sent once | good-1/2/3-jobs | met |
| SC-004: each fault A-G red, the program green before and after | F34 (A, C, D, E) on 69ac74aed6; F18 (B, F, G) on bbeace9d79; both runs green at start and end | met (see C-4) |
| SC-005: no changed text, code or event kind; two counts follow the rule | auto_usage :174 (6-9: one extra reading per reply at most; each record still has a before and an after reading); unsaved_two_jobs :194-204 (order checks; the exact count is held by core.factory_run :1711) | met |

## Scenarios

| Scenario | Test | Status |
|---|---|---|
| US1-1: unsaved reply, song 2 not started, exit 5 | `stopFromAnotherReply` stream.jsonl and reply.txt | met |
| US1-2: weekly limit, credit, login | kinds weekly, credit, login | met |
| US1-3: each other kind | 12 further kinds, plus record, unsettled, repeated-error, model-changed, money-cap | met (song cap: C-3) |
| US1-4: song 2 ends during the reading after song 1; song 3 not started, song 2 stored | ends-during-reading (:425-439) | met |
| US2-1: STOP during the reading | cli.factory_stop_during_usage; core stop-file | met |
| US2-2: PAUSE | core pause-file | met |
| US2-3: STOP after the start; between booking and start MG-4562 FR-009 | MG-4562's cases (core.factory_run, core.factory_model_alias, cli.factory_hold_before_start), all green in gate 10 | met |
| US3-1: a good reply; the other job goes on | good-2-jobs, good-3-jobs | met |
| US3-2: wait for a reset | reset (:593) | met |
| US3-3: the line after 60 s, once | line (:624) | met |
| US3-4: the hold is gone at the next reading | hold-gone (:604) | met |
| User path 1 (command, KILL, NOT) | cli.factory_stop_during_usage :144-177 (before, during, NOT, KILL with and without STOP) | met |
| User path 2 (core) | core.factory_run, as above | met |
| Edge cases | three jobs (good-3-jobs), stop-while-waiting (:536-552), the last song (no case; nothing to wait for), interleaved arms (no new case; one job per arm) | met; the two without a case follow from the code |

## Tasks

T001-T015 are ticked with sources. Open: T016, T017 and T018 (this file). See C-4.

Recorder's note (not part of the outside reading): C-1 and C-2 were already repaired by 0a5b8c36ec, before this reading was copied: spec.md:179 (the FR-005 row names the two counts explained under SC-005) and spec.md:222-224 (the quote matches docs/cli/README.md:784-785 word for word).
