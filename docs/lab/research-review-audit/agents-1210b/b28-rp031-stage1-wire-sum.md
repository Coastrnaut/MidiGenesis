# b28: RP-031 stage 1 wire-log sum for XC-02 / XC-08 (2026-12-10)

Status: draft for the research lead. Read-only. Process fields only: wire-log dispatch and result lines (`charged_usd`,
`ok`, `stop_reason`, `usage_reported`, ids, times), `result.json` `wire` and `wire_log_totals` counters, spend-total
text files, `attempts.md` and `04-c-room.log`. No MGL, prompt, song or outcome value was read. Times are US Eastern
(wire UTC minus 5 h). `OUT` = `C:/GIT/MidiGenesis-out`.

Fills the open item in agents-1210b/b21-t6-paperwork.md section 1: "RP-031 stage 1 ____ (... delta 9.235848; wire sum
not in A2)".

## 1. Result

The stage 1 wire sum is **9.235848 USD**. It equals the research-share spend change (59.320934 -> 68.556782) exactly,
difference 0.000000. It also equals the ring spend change (59.097536 -> 68.333384), so the share-vs-ring gap stayed at
0.223398 for all of stage 1. No §20 explanation is needed: there is no gap.

## 2. Sources

- Wire logs: `OUT/rp031/stage1/{02-ab,03-d,04-c-P001..P006}/wire.jsonl`. These are the only `wire.jsonl` files under
  `OUT/rp031/stage1`.
- Counters: the same folders' `result.json` (`wire.charged_usd_this_run`, `wire_log_totals`).
- Spend: `00-spend-total.txt` (16:27:57), `05-spend-total-window.txt`, `02-spend-before.txt`, `02-spend-after.txt`,
  `03-spend-after.txt`, `04-c-P00N-spend-before/after.txt`, `04-c-P001-attempt1-spend-after.txt`.
- Attempt record: `attempts.md`, `04-c-room.log`.

## 3. Per run folder

| Folder | Wire span (EST 12-09) | Dispatch | Result | ok | No result | Wire charged | Share before -> after | Delta | Delta - wire |
|---|---|---|---|---|---|---|---|---|---|
| 02-ab | 17:34:37-17:39:52 | 23 | 23 | 23 | 0 | 1.334348 | 59.320934 -> 60.655282 | 1.334348 | 0.000000 |
| 03-d | 17:40:25-18:01:46 | 60 | 60 | 60 | 0 | 4.153880 | 60.655282 -> 64.809162 | 4.153880 | 0.000000 |
| 04-c-P001 | 18:03:48-18:05:52 | 24 | 24 | 24 | 0 | 0.636644 | 64.809162 -> 65.445806 | 0.636644 | 0.000000 |
| 04-c-P002 | 18:06:16-18:07:44 | 25 | 25 | 25 | 0 | 0.633508 | 65.445806 -> 66.079314 | 0.633508 | 0.000000 |
| 04-c-P003 | 18:08:07-18:10:08 | 25 | 25 | 25 | 0 | 0.769500 | 66.079314 -> 66.848814 | 0.769500 | 0.000000 |
| 04-c-P004 | 18:10:09-18:11:45 | 24 | 24 | 24 | 0 | 0.599992 | 66.848814 -> 67.448806 | 0.599992 | 0.000000 |
| 04-c-P005 | 18:11:46-18:13:24 | 23 | 23 | 23 | 0 | 0.549544 | 67.448806 -> 67.998350 | 0.549544 | 0.000000 |
| 04-c-P006 | 18:13:26-18:14:50 | 24 | 24 | 24 | 0 | 0.558432 | 67.998350 -> 68.556782 | 0.558432 | 0.000000 |
| **Stage 1** | 17:34:37-18:14:50 | **228** | **228** | **228** | **0** | **9.235848** | 59.320934 -> 68.556782 | **9.235848** | **0.000000** |

03-d has no own spend-before file; its before value is `02-spend-after.txt` (17:39:55). The chain has no other gap:
each `spend-before` equals the previous `spend-after`.

`result.json` `wire_log_totals` agrees in every folder: same charged_usd (to float rounding, e.g. P003
0.7695000000000002), dispatched = results = results_ok, `dispatched_without_result` 0, `uncertain_not_resent` 0,
`refused_by_cap` 0, `replay_refused` 0, `halted` false.

## 4. Runs with no wire log

- `00-preflight`: `wire_log_totals` all 0 (no dispatch).
- `01-connect` (~17:32, attempt 1): rc 3, `keyfile.path_empty`, Claude requests 0. Its one transport attempt was the
  loopback LM Studio probe (127.0.0.1:1234, no server), not a paid call. Share spent 59.320934 before and after
  (`05-spend-total-window.txt` 17:32:31, `02-spend-before.txt` 17:34:29).
- `04-c-P001` attempt 1 (18:02:07, attempt 4): rc 2 before dispatch, nothing sent (`04-c-room.log` 18:02:41). Share
  spent 64.809162 before and after (`04-c-P001-attempt1-spend-after.txt` 18:02:16). The P001 wire log is the retry's
  (attempt 5, first dispatch 18:03:48).

## 5. §20 checks

- Truncated answers (§20.5, `limit_exceeded`, ok false): none. Every result is ok. 17 results carry stop_reason
  `max_tokens` (C lines: P001 2, P002 1, P003 2, P004 4, P005 5, P006 3), all ok true with usage reported, charged at
  reported usage and booked by the ring (the ring delta equals the share delta). They are not in the §20.5 class.
- Worst-case holds (failed after send): none. No result is missing and none failed.
- Booked-not-billed / share-vs-ring gap: 0.223398 at 16:27:57 and 0.223398 at 18:14:51; growth 0.000000. This
  matches A2's gap path, which starts its growth at stage 2.
- Reserved: ring 0.130600 in every stage 1 snapshot, unchanged. This is the pre-stage-1 hold of §20.4 and §24. The text
  spend-totals do not print share reserved (b21 note), so the share's 0.137250 is not visible here.
- Key ring: active key-1 throughout, 5 live keys, no switch.

## 6. Lines to paste into b21 section 1

XC-08 snapshot, replacing the stage 1 blanks:

```
wire-log charged_usd per evidence line: RP-031 stage 1 9.235848 (spent 59.320934 -> 68.556782, delta 9.235848 = wire 9.235848; 228 dispatched, 228 results, 228 ok, 0 without result, 0 uncertain not resent; b28) | ... | equal to spend-total: yes (stage 1: yes, delta minus wire 0.000000 in all 8 run folders, gap 0.223398 unchanged)
```

Optional XC-02 stage 1 line, in the XC-02a format, if research adds one above stage 2:

```
Stage 1 | PASS | 02-ab 17:34:37 -> 04-c-P006 18:14:50 EST 12-09, 8 run folders, key-1 only | 01-connect rc 3 (keyfile.path_empty, 0 Claude requests) and P001 attempt 1 rc 2 (nothing sent), both 0 USD | spent 59.320934 -> 68.556782, delta 9.235848 = wire 9.235848 (228 dispatched, 228 results, 228 ok, 0 without result, 0 uncertain not resent) | ring 59.097536 -> 68.333384, gap 0.223398 unchanged | reserved: pre-stage-1 holds only (ring 0.130600 unchanged; §20.4, §24) | research 2026-12-__ __:__ EST
```

T6 item 3 no longer needs to name stage 1 as open.
