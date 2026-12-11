# RP-202: B2 money-safety ST proof (conditional bound of design v6.5 §13)

Role: ST (writer of this proof). The RT section at the end is for a reviewer who wrote neither this proof, MG-1079
FR-002/003 nor MG-1152; the writer records no RT verdict and no fixture PASS.
Inputs (read only): design v6.5 `docs/lab/research-review-audit/agents-1210b/b105/part-1-design-v6.5.md` (f8ed5578f,
cited as v6.5:line); steer.md at 844e3741f §9 (cited as steer §9); b98 part 3 (673d6cf73) relation (c); b113 §6
(0be704f28). Outcome-blind: no run output, cells file, MidiGenesis-out folder, rulings file or RC1 result was read; no
sealed-set path was opened. Date 2026-12-10.

## 1. Scope

Claim: under premises P1-P10, at every atomic transition of the money journal, for every pot p,
kappa(S_p + H_p) + R_p <= Cap_p (as booked), the operating pots sum to <= 400,000,000 - X, and provider usage charges
before tax stay <= 400,000,000 micro-USD, with X absorbing at most one pricing-table error of factor g <= g_max.
Not claimed: that the binary implements the rules (that is the lead's fixture evidence, `fixture-review.md`); tax or
non-usage charges (outside the cap, v6.5:330-331).

## 2. Notation

All amounts are integer micro-USD. kappa is rational >= 1 (v6.5:282). For request r: w_r = w_ue(r), the pre-dispatch
upper bound, rounded up (v6.5:281); B_r = B_ue(r), fees included (v6.5:279). Booked kappa-amounts: k(x) = ceil(kappa x)
(rounding up, steer §9 Arithmetic). Per pot p: S_p = sum of k(B_r) over settled r; H_p = sum of k(w_r) over dispatched,
unsettled r (including held and uncertain r); R_p = unspent reserved capacity of started, not ended blocks
(v6.5:287-288). Phi_p = S_p + H_p + R_p (the booked left side of the invariant). C = per-song allowance (v6.5:280);
U = ceil(kappa C) + rho, rho = 144 at N = 3 and 192 at N = 4 (v6.5:283, steer §9). Pots: pilot 40,000,000 (contains
V = 5,000,000, v6.5:336-337, 372), development D, evaluation E_avail = 400,000,000 - 40,000,000 - X - D (v6.5:336),
X = 60,000,000 (v6.5:337).

## 3. Premises

| P | Statement | Source |
|---|---|---|
| P1 | w_r >= B_r for every admissible request (proven input bound, output at max_tokens, maximum fee) | v6.5:281; MG-1127 |
| P2 | billed(r) <= kappa B_r: kappa covers every priced class the route can trigger; an unknown usage field, tier or fee stops before the next dispatch | v6.5:282, 292, 307-309, 343-349 |
| P3 | Durability and lock: the reservation is flushed before dispatch; a failed open, short write, flush failure or full disk halts the lane; one writer per canonical journal path, lock held across check, append and flush; a dead holder's lock is released by the OS and the next holder replays the journal before any check | steer §9 Lock, Durability; the OS release clause is not stated in v6.5 or steer (handoff) |
| P4 | Billed-check cadence: no dispatch while a billed check is open; a block starts only after the previous block's end check closed PASS; a check open past T_b halts the block | v6.5:309-313 |
| P5 | The cell stop counts held requests at w: "B_ue committed" in C's stop rule (v6.5:280) means settled B_r plus w_r of every unsettled request of the cell | b98 part 3 relation (c); not stated in v6.5 (handoff to RP-190) |
| P6 | A dated price-table hash per reservation; a change stops before send; a change invalidating U or kappa (m17) is a study-level halt, with no restart at a new kappa or U | steer §9 Prices; v6.5:304-306 |
| P7 | Checked integer arithmetic; overflow or a negative entry halts before dispatch | steer §9 Arithmetic |
| P8 | X is never reserved for ordinary work; it is drawn only for a proven pricing-table error, and any draw is a study-level halt | v6.5:340-342, 329 |
| P9 | Settlement is exactly once; unknown usage is held at its worst case; an uncertain request is held and never resent or released | steer §9 Settlement, Crash recovery; v6.5:303 |
| P10 | A partial journal line is quarantined and the lane stays halted until a person reconciles | steer §9 Corruption |

## 4. Lemmas

### L1 Reserve (block start)
Premises: P3, P7. Claim: a reserve of A into pot p leaves Phi_p <= Cap_p. Argument: the start rule admits A only if
kappa(S_p + H_p) + R_p + A <= Cap_p, with "spent" := kappa(S + H) (v6.5:302); under the lock (P3) the check reads the
current journal, and checked arithmetic (P7) rules out a wrapped sum; after the append R_p rises by A, so
Phi'_p = Phi_p + A <= Cap_p. One micro over is refused because the comparison is exact on integers.
Cite: v6.5:289-290, 302; steer §9 Arithmetic, Lock. Fixture class: 2 cap boundaries (block start one micro short
refused; cap refusal).

### L2 Dispatch
Premises: P3, P6, P7. Claim: Delta Phi_p = 0. Argument: dispatch moves k(w_r) from R_block to H_p (v6.5:298-299);
it is admitted only if R_block >= k(w_r), the price hash matches (P6) and the reservation line is flushed (P3) before
the send. S_p + H_p + R_p is unchanged.
Cite: v6.5:298-299; steer §9 Durability, Prices. Fixture class: 2, 4, 8.

### L3 Settle
Premises: P1, P9. Claim: Delta Phi_p = 0 if the return is exact, Delta Phi_p <= 0 if it is rounded down. Argument:
settlement removes k(w_r) from H, adds k(B_r) to S and returns k(w_r) - k(B_r) to R_block (v6.5:299). By P1 and
monotone ceil, k(B_r) <= k(w_r), so the return is >= 0 and the sum is unchanged. Exactly-once settlement (P9) means no
second return. If B_r > w_r (P1 broken) the return would be negative: the journal refuses it (P7) and the lane halts,
leaving Phi unchanged.
Cite: v6.5:286-288, 299; steer §9 Settlement. Fixture class: additional (premium on every request; planted size tier
and fee; unknown usage field stops).

### L4 Hold (uncertain or unknown usage)
Premises: P9. Claim: Delta Phi_p = 0 and the held amount is never freed. Argument: a held request stays in H at k(w_r)
until a person reconciles it; it is never resent or released (v6.5:303), so no capacity it covers is reused.
Cite: v6.5:301, 303; steer §9 Crash recovery. Fixture class: 3 crashes (uncertain dispatch).

### L5 Release (block end)
Premises: P9. Claim: Delta Phi_p = -R_block <= 0. Argument: block end releases R_block; unresolved H stays encumbered
(v6.5:301).
Cite: v6.5:301-302. Fixture class: 2.

### L6 Per-pot invariant
Premises: P1-P3, P6, P7, P9. Claim: Phi_p <= Cap_p after every transition. Argument: induction from the empty journal
(Phi_p = 0 <= Cap_p): L1 keeps the bound by its guard, L2-L5 do not raise Phi_p. Booked Phi_p >= kappa(S + H) + R in
exact terms because every k(.) rounds up, so the exact invariant of v6.5:289-290 holds too.
Cite: v6.5:289-290. Fixture class: 1-4, 8 (the transition fixtures together).

### L7 Per-cell bound and block fundability
Premises: P5, P7. Claim: the booked kappa-amount of one cell never exceeds U, so a started block of n cells reserved at
nU is fundable to completion. Argument: by the cell stop with P5, at every dispatch the cell's settled B plus held w
plus w_next is <= C. Its booked amount is a sum of at most n_d ceilings, n_d <= 144 at N = 3 (192 at N = 4), so it is
<= kappa C + n_d <= ceil(kappa C) + rho = U. Fees are inside C, so rho has no fee term (v6.5:283). An NE6' pair
reserves its 2U inside its block's R through the MG-1079 API (steer §6 NE6'), so pair holds add no new containment
level.
Cite: v6.5:280, 283, 299-301; steer §9 (rho at N = 4). Fixture class: 2 (rounding at the boundary and one micro over).
Gap: without P5 a cell holding uncertain requests could pass its stop on settled B alone and overrun U.

### L8 Global sum
Premises: L6. Claim: sum over pots of Phi_p <= 400,000,000 - X. Argument: Cap_pilot + Cap_D + Cap_E =
40,000,000 + D + (400,000,000 - 40,000,000 - X - D) = 400,000,000 - X; V sits inside the pilot pot and a transfer out
of V is refused (v6.5:336-337, §21 item 3 F3 fixtures), so V changes no other pot.
Cite: v6.5:290, 336-337, 372. Fixture class: 2 (V journal: transfer out of V refused, V cap one micro over refused).

### L9 Billed is bounded by booked
Premises: P1, P2, P9. Claim: provider usage charges billed so far <= sum over pots of Phi_p. Argument: for a settled r,
billed(r) <= kappa B_r <= k(B_r) (P2); for a dispatched, unsettled or held r, billed(r) <= kappa B_r <= kappa w_r <=
k(w_r) (P1, P2); a request never dispatched is never billed. Summing, billed <= sum of S_p + H_p <= sum of Phi_p.
Cite: v6.5:291-292. Fixture class: additional (premium, size tier, fee, unknown usage field).

### L10 Table error and X
Premises: P4, P8. Claim: if kappa is understated by a factor g <= g_max for some class, billed charges stay <=
400,000,000. Argument: the error is found by the billed check of the block in which it occurs; by P4 no dispatch
happens while a check is open and no block starts before the previous end check closed PASS, so at most one block's
spend is unchecked (v6.5:310, 320). That block's spend is at most max(20U, 2sU_dev, 16U_pilot, V), so the excess is
<= (g - 1) max(...) <= (g_max - 1) max(...) = X by the definition of g_max (v6.5:322). The draw is a study-level halt
(P8), so X absorbs one error only and g_max is never restated on a partly drawn X (v6.5:329). Total billed <=
(400,000,000 - X) + X = 400,000,000.
Cite: v6.5:310-313, 320-329, 340-342. Fixture class: additional (dispatch while a billed check is open refused; block
start before the previous end check closes PASS refused; check open past T_b halts; late charge, report coverage and
held-request checks; block start after an X draw refused).

### L11 Failure classes that halt before dispatch
Premises: P3, P6, P7, P10. Claim: competing processes, partial writes, full disk, corrupt journal, killed child, price
change and overflow leave Phi_p unchanged or lower and never let a send happen without a flushed reservation.
Argument: competing processes: the lock serializes check, append and flush (P3), so two writers cannot both pass L1 on
the same headroom. Partial write, flush failure, full disk: the lane halts before the send (P3); a reservation whose
flush failed was never dispatched, so nothing billed is missing from H. Corrupt journal: a partial line is quarantined
and the lane stays halted (P10). Killed child: its unsettled requests are in H at k(w) from their flushed reservations
and are held on recovery (L4); the lock passes to the next holder only with a full replay (P3, OS-release clause not
stated in sources). Price change: stops before send; m17 is a study-level halt (P6). Overflow: halts before dispatch
(P7).
Cite: steer §9 Lock, Durability, Crash recovery, Corruption, Prices, Arithmetic; v6.5:304-306. Fixture class: 1, 4,
5, 6, 7, 8, 9.

### L12 Refusal vs 429
Premises: P9. Claim: neither a spend refusal nor a 429 raises Phi or causes a resend. Argument: a 429 is never a spend
refusal (steer §9), is booked song-level provider-side with Q = 0 if initiated and no resend (v6.5:199, 644), and its
request settles on reported usage or is held (L3, L4); a spend refusal is a zero-token refusal and settles at its
reported usage. Neither switches a key (CLAUDE.md per-lane key rule) or releases a hold.
Cite: v6.5:199, 535, 644; steer §9 429. Fixture class: 10.

### L13 Crash recovery points
Premises: P3, P9. Claim: a crash at any of the four points leaves billed <= Phi. Argument: (a) before the reservation
flush: no dispatch happened; (b) after the flush, before the send: the request is in H and held (conservative);
(c) after the send, before the response: held at k(w); (d) after the response, before the settle flush: held at k(w)
until reconciled, settled exactly once (P9). In every case L9 holds.
Cite: steer §9 Crash recovery; v6.5:303. Fixture class: 3 (concurrent/restart, uncertain dispatch).

## 5. Theorem

Under P1-P10: for every pot and at every atomic transition, kappa(S_p + H_p) + R_p <= Cap_p (L1-L6); a started block
is fundable to completion (L7); the operating pots sum to <= 400,000,000 - X (L8); provider usage charges before tax
are <= 400,000,000 - X with a correct table (L9) and <= 400,000,000 with one table error of factor g <= g_max (L10);
the ten steer §9 failure classes keep these bounds (L11-L13).

## 6. Failure-class map (steer §9)

| # | Class | Lemma | Premise |
|---|---|---|---|
| 1 | Competing processes | L11, L6 | P3 |
| 2 | Cap boundaries | L1, L7, L8 | P7 |
| 3 | Crashes | L13, L4 | P3, P9 |
| 4 | Partial writes | L11 | P3 |
| 5 | Disk full | L11 | P3 |
| 6 | Corrupt journal | L11 | P10 |
| 7 | Killed child | L11, L4 | P3, P9 |
| 8 | Price change | L2, L11 | P6 |
| 9 | Overflow | L1, L11 | P7 |
| 10 | Refusal vs 429 | L12 | P9 |

## 7. Numbers (integer micro-USD)

- U = ceil(kappa C) + 144 at N = 3; + 192 at N = 4 (v6.5:283, steer §9).
- Operating pots: 400,000,000 - 60,000,000 = 340,000,000 (v6.5:290, 337).
- g_max = 1 + X / max(20U, 2sU_dev, 16U_pilot, V) (v6.5:322): 3.32 at U = U_dev = 1,293,103 (20U = 25,862,060); 3.90
  at the edge U_k <= 1,034,482 where 16U_dev = 20,689,648 dominates (v6.5:324-325). Re-computed here with `python -I`:
  1 + 60,000,000 / 25,862,060 = 3.32000; 1 + 60,000,000 / 20,689,648 = 3.90000 (truncated); V = 5,000,000 does not
  dominate at U >= 250,000.
- V = 20 x 250,000 = 5,000,000 (v6.5:372).

## 8. Open premises (not stated in v6.5; handed on)

- P5 (cell stop counts held requests at w): to RP-190 for the design text (`specs/rp-202-b2-money-safety-independent/handoff-rp190.md`).
- P3's OS lock-release and replay-before-check clause: to the lead (MG-1079 FR-002) and RP-190.
- §21 item 3 has no named fixture for four steer §9 classes (5 disk full, 6 corrupt journal, 7 killed child, 9
  overflow): to the lead (`handoff-engineering.md`) and RP-190.

## 9. RT section (to be done by a non-writer reviewer)

| Lemma | Cite checked | RT verdict | RT cite | Reviewer |
|---|---|---|---|---|
| L1 | | to be done by a non-writer reviewer | | |
| L2 | | to be done by a non-writer reviewer | | |
| L3 | | to be done by a non-writer reviewer | | |
| L4 | | to be done by a non-writer reviewer | | |
| L5 | | to be done by a non-writer reviewer | | |
| L6 | | to be done by a non-writer reviewer | | |
| L7 | | to be done by a non-writer reviewer | | |
| L8 | | to be done by a non-writer reviewer | | |
| L9 | | to be done by a non-writer reviewer | | |
| L10 | | to be done by a non-writer reviewer | | |
| L11 | | to be done by a non-writer reviewer | | |
| L12 | | to be done by a non-writer reviewer | | |
| L13 | | to be done by a non-writer reviewer | | |

EL re-run per lemma against its named fixture (v6.5 §25 Money): to be done by a non-writer EL once the lead's fixture
logs exist; recorded in `fixture-review.md`.
