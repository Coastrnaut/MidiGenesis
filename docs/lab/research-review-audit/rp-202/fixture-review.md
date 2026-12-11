# RP-202: B2 fixture review table (steer §9 classes, design v6.5 §21 item 3)

Reviewer for every row: a non-writer of MG-1079 FR-002/003 and of the fixture. Row evidence: the lead's exact-binary
Windows fixture log, committed, with path, commit and sha256; sends must be 0; amounts integer micro-USD; the
expected behaviour named in the row. A row is PASS only with all of these and a non-writer verdict; otherwise OPEN.
Written 2026-12-10 by the ST writer: no log existed in the inputs, so every row is OPEN "log absent".

| # | Class (steer §9) | §21 item 3 fixtures mapped (v6.5:525-538) | Evidence required | Lemma | Log (path, commit, sha256) | Sends | Integer amounts | Reviewer | Verdict | Missing piece |
|---|---|---|---|---|---|---|---|---|---|---|
| 1 | Competing processes | concurrent/restart (concurrent part) | two writers on one journal path; one reserve passes, the other refuses on the remaining headroom | L11, L6 | | | | | OPEN | log absent |
| 2 | Cap boundaries | rounding at the boundary and one micro over; cap refusal; block start one micro short refused; V cap one micro over refused; transfer out of V refused; block start after an X draw refused | exact-boundary admit, one-micro-over refuse in pot, block and V journal | L1, L7, L8 | | | | | OPEN | log absent |
| 3 | Crashes | concurrent/restart (restart part); uncertain dispatch | crash at each of the four points; request held, never resent or released | L13, L4 | | | | | OPEN | log absent |
| 4 | Partial writes | partial dispatch | short write halts the lane before send | L11 | | | | | OPEN | log absent |
| 5 | Disk full | none named in §21 item 3 | full disk halts the lane before send | L11 | | | | | OPEN | log absent; no fixture named in v6.5 (handoff) |
| 6 | Corrupt journal | none named in §21 item 3 | partial line quarantined, lane halted until a person reconciles | L11 | | | | | OPEN | log absent; no fixture named in v6.5 (handoff) |
| 7 | Killed child | none named in §21 item 3 | child killed mid-request; its requests held; lock passes only after replay | L11, L4 | | | | | OPEN | log absent; no fixture named in v6.5 (handoff) |
| 8 | Price change | planted price rise stops; m17 rise halts the study, no later block | price-hash change stops before send; m17 study-level halt | L2, L11 | | | | | OPEN | log absent |
| 9 | Overflow | none named in §21 item 3 | checked arithmetic overflow or negative entry halts before dispatch | L1, L11 | | | | | OPEN | log absent; no fixture named in v6.5 (handoff) |
| 10 | Refusal vs 429 | 429 booked song-level provider-side, pacing waits without a send; content-refusal signal vs refusal-like text | 429 never a spend refusal, no key switch, no resend | L12 | | | | | OPEN | log absent |

## Additional §21 item 3 fixtures (not one of the ten classes)

| # | Class | §21 item 3 fixtures mapped | Evidence required | Lemma | Log (path, commit, sha256) | Sends | Integer amounts | Reviewer | Verdict | Missing piece |
|---|---|---|---|---|---|---|---|---|---|---|
| A1 | Pricing coverage (P2) | premium on every request; planted size tier and fee; unknown usage field stops | billed <= kappa B_ue on each; unknown field stops before next dispatch | L3, L9 | | | | | OPEN | log absent |
| A2 | Billed-check cadence (P4) | dispatch while a billed check is open refused; block start before the previous end check closes PASS refused; check open past T_b halts the block; a late charge keeps the check open; a report not covering t_last + L_bill cannot close PASS; a held request keeps its check open; a pause past T_pause halts | one unchecked block at most | L10 | | | | | OPEN | log absent |
| A3 | Time leakage (D1, D2) | grep of serialized requests and harness rules for elapsed/remaining time or allowance = 0; planted in-flight-at-deadline request booked as deadline | not a money lemma; listed for completeness | none | | | | | OPEN | log absent |
| A4 | Stop accounting | F2 timeout counted in t_a; outage counter at k = 3 | not a money lemma | none | | | | | OPEN | log absent |
| A5 | Other F0b fixtures | onset boundary - 1 tick and velocity-1; reconciler input has no arm or Q field; dev pass rule (arms passing in different rounds, halted round = not PASS) | not money lemmas | none | | | | | OPEN | log absent |
| A6 | ST proof | ST's written proof (numbered lemmas, §25) | `st-money-proof.md` plus a non-writer RT | all | | | | | OPEN | RT verdicts absent |

Counts: PASS 0 / FAIL 0 / OPEN 10 of 10 (additional rows: OPEN 6 of 6).
