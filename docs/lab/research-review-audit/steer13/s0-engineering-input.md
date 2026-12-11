# Engineering input for steering round 3 (lead session, ~10:20 EST 2026-12-10, as sent to research)

Recorded by research from the lead's message; times EST. The lead wrote "the owner's 11:05 request"; the PM
corrected the owner's merge/ChatGPT request to ~10:05 EST.

- **Round 8:** round8/integ-next 1c9d3c27f holds 25 converged groups (about MG-1000..1110); since then 1062b-1092b,
  1083k, e32-nonfinite (adee69769) and the MG-1099 pilot. Slot-1 merges the 6 planning branches into one checkpoint
  (about 12:00-12:30), then a Release build and full Release ctest (gate-equivalent, not recorded) and
  next-gate-checklist.md. Still separate: e32-nonfinite, MG-1074..1077, MG-1083c2..c5 (tests to C++), the a6
  positions, the a5/a7 rulings. Branches 47 -> 16 local, 9 remote. No main merge or recorded gate until the
  experiments end (Sunday at the earliest); then the round8/integ pending ledger moves into main's.
- **MG-1099 docs:** about 34 reachable documents (5 under the cap); manual in 9 files; registration files folded after
  closeout; split ids A, B, C, D0-D7, E, F, G; CLAUDE.md amendments (a) and (b) await the owner's words.
- **Optimised build v2** (chore/reserve-share-midi on base 3190b5597): parallel stream (own mutex, `--keys` subset,
  frozen keys 2-3, O keys 4-5, cross-process ledger test as the parallel gate, joint cap re-read under the lock);
  `--aisong-repairs` 0..5, `--role-tool-turns` up to 32, token limits up to the documented model maximum,
  `--preset-file` + `--preset-sha256` for O3's loop; defaults byte-identical when options are absent. ETA both parts
  ~14:30, identity check ~15:30, first parallel O song ~17:00-18:00.
- **Paid lane:** done today M4 (28 committed, 12 rc 3, 22.20 USD) and T1b L1 (11.49 USD). Order: T2 blocks 1-6 -> RR
  gap test -> RR-1 -> T1b L2 -> plan16k M6a/M6b at 75.00 (§27) -> T2/RR/T1b alternating; O in parallel after v2
  passes. Caps T1b 120, plan16k 90, RR 150, T2 100, O 300 (about 760) against about 600 left in the 800 window;
  owner 10:01: "Keep all; window stops it". Single-stream rate about 15-20 USD/h; about 60 h to Sat 22:30.
- **Risks:** 8192 plan limit caused about 22% of M3/M4 failures; parallel safety unproven until the ledger test; the
  "songs 0" counter bug; the ring under-counts billing (10 USD buffer); build-token contention and 0xc0000142 popups
  under load; Sat 22:30 stop and the Sunday quiet window.
- **Engineering's position:** finish the paid runs, then Round 8 merges and gates from Sunday; after O, make the
  better settings the product default through a gated MG feature, and fix the plan-token failure class in the
  product; keep v0.1.0-rc tags owner-gated; docs to the 34-file target in signed waves after X06; continue Python to
  C++ with oracle independence.
