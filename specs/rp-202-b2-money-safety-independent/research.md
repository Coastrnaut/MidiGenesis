# Research: RP-202 decisions

## R1 Proof structure
- Decision: potential-function induction. Phi_p = kappa(S_p + H_p) + R_p, with kappa products rounded up (ceil) on
  dispatch and returns rounded down on settle. Show every transition leaves Phi_p <= Cap_p (reserve by its guard; the
  others do not raise Phi_p). Global sum by pot construction. Then billed <= Phi (premises on w_ue and kappa), then the
  table-error extension with X.
- Rationale: matches §13's "invariant at every atomic transition" (v6.5:289) and lets each failure class map to one
  transition or to "halt before dispatch".
- Alternatives: per-request accounting proof (longer, same premises).

## R2 Premises
- P1 w_ue(r) >= B_ue(r) for every request (proven bound, MG-1127; v6.5:281, 303).
- P2 kappa covers every priced class the route can trigger, or a class is excluded by proof; an unknown usage field stops
  before the next dispatch (v6.5:282, 307-309, 343-348).
- P3 journal durability and one-writer lock: reservation flushed before dispatch; any failed open, short write, flush
  failure or full disk halts the lane; lock held across check, append and flush (steer §9 journal table).
- P4 billed-check cadence: no dispatch while any billed check is open; next block only after the previous end check
  closed PASS (v6.5:310-311).
- P5 cell stop counts held requests at w_ue: "B_ue committed" in C's stop rule (v6.5:280) must mean S_cell + H_cell.
  Not stated explicitly in v6.5 (b98 part 3 relation (c) states it for U = C); handoff to RP-190.
- P6 price-table hash per reservation; a change stops before send (steer §9; v6.5:304-305 m17).
- P7 checked integer arithmetic; overflow or negative entry halts before dispatch (steer §9 "checked arithmetic").
- P8 X drawn only for a proven table error; any draw is a study-level halt (v6.5:340-342).

## R3 Fixture mapping
- Decision: ten steer §9 classes as rows; every §21 item 3 fixture (v6.5:525-538) assigned to one class or to an
  "additional" row (billed-check, D1/D2, V pot, refusal signal, onset, reconciler, dev pass rule).

## R4 Containment level
- Decision: block only (v6.5:295-302, steer §9 "Containment: At the block"); NE6' pairs reserve blocks through the
  MG-1079 API (steer §6), so the pair's 2U (F0 row 7) is a sub-ledger of the block's R.
- P9 settlement exactly once; unknown usage held at worst case; uncertain requests never resent or released (steer §9
  Settlement, Crash recovery; v6.5:303). Added at implement (T014).
- P10 a partial journal line is quarantined and the lane stays halted until a person reconciles (steer §9 Corruption).
  Added at implement (T014).
- P3 note: the release of a killed holder's lock and a replay before the next check are not stated in v6.5 or steer
  (handoff to the lead and RP-190).
