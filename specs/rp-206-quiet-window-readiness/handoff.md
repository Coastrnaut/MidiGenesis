# RP-206 handoff to the lead (lead-owned wrappers, outside the repository; research edits none)

Written 2026-12-10 ~18:45 EST from `docs/lab/research-review-audit/lanes/quiet-window-readiness.md`.

| Id | Ask | Why |
|---|---|---|
| H1 | Send the lane-to-wrapper list: every driver, chain and helper that may be running, queued or able to start before the quiet window ends, with the lane it belongs to; confirm or correct research's candidate list (§1) | CR-23 acceptance; b148 A2-3; T006 |
| H2 | For each no-check driver (o-run.sh, t1bseg.sh, rr.sh, rr-after-t1b.sh, chain2.sh, chain3.sh, offline-run.sh, offline-run2.sh, offline-run3.sh): confirm it has ended, or that only its `.pause.sh` copy runs, or add a marker check (the offline drivers have no gated copy) | "every driver checks the marker" (steer §2) |
| H3 | chain.sh waits on `chain-PAUSE` without logging; add a "paused" log line or confirm the chain has ended | one cited "paused" line per driver |
| H4 | Unify the pause wording on one family (pause-lib's `PAUSED before row N (marker) <path>` is the CR-23 standard) or confirm the three families in §3 | research accepts only listed wording |
| H5 | State the helpers' window behaviour: lane-watchdog (set `lane-pause` or it alerts), idle-watch, out-autocommit (runs git every 15 min) | "nothing else on the machine" |
| H6 | At window time: create the §3 marker set, report each lane's "paused" line (or ENDED reference) with time; after the window, report end and resume times and the count of builds, gates and token holds in the window from the process log | §4-§5; T008-T010 |
| H7 | rrx.sh checks `$RR/PAUSE`; state its folder (rc1-supp/RRX or RR) so the marker set is exact | §3 marker 7 |
