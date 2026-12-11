# B98: 13.R8 research input (methods and implementation): design draft v5, statistics, money, endpoint, requests, receipts

Doc-only research agent, steering lane, 2026-12-10, written 13:06-13:18 EST (plain `date`). Base: research/paper at
076ed1d28. Nothing was built, run, sent, spent, committed or edited outside the new files `b98-r8-research-input.md` and
`b98/`. No path containing the sealed set's name was opened, listed or searched. **Outcome-blind:** no `result` field,
cells.jsonl `status`, RC1 result file, analysis output or rulings §55 was read. The registered hypotheses H2/H3 and every
approved record are untouched; draft v5 sits beside them and registers, freezes, seals or allocates nothing.

Labels: **V** verified (file:line or commit), **R** research ruling (rulings-2026-12-10.md §) or a reported fact from a
cited note, **I** inference or proposal, **U** unverified. R7 = ChatGPT 13.R7 (`C:/GIT/MidiGenesis-tmp/r6/r7.md`, read in
full, 163 lines); R5 = 13.R5 (`r5.md`); b85r6 = research's 13.R6 parts; v4 = b87; b89 = v4 vs R5/R6 conflicts.

| Part | File | Item |
|---|---|---|
| 1 | [b98/part-1-design-v5.md](b98/part-1-design-v5.md) | 1. design draft v5, 23 headings |
| 2 | [b98/part-2-stats.md](b98/part-2-stats.md), [b98/stats_r8.py](b98/stats_r8.py), [output](b98/stats_r8_output.txt) | 2. statistics |
| 3 | [b98/part-3-money.md](b98/part-3-money.md) | 3. money, pricing template |
| 4 | [b98/part-4-endpoint.md](b98/part-4-endpoint.md) | 4-7. Q9, Q10, Q11, Q1-Q8 |
| 5 | [b98/part-5-requests-receipts.md](b98/part-5-requests-receipts.md) | 8-9. request/repair contract, halt, receipts |

Script: `python -I b98/stats_r8.py 2000`, standard library only, seeds 20261212 (+1, +2), 20261213, 20261214 (reference
draw seed 7); script sha256 f477e20c5e1d3251cde8fdd019403c2dfd33a230169b5dad5c6827bb241b2409, output sha256
917acb04b16f2025fab7b9a8a9cea1f5e5ce780eaced90a2a4ea2c8021d75dd0 (V, `sha256sum` 13:10 EST).

---

## 0. Where research stands on R7 (I)

Research **accepts** R7's frame: F0 split into F0a (design, read-only) and F0b (implementation, after release), GEN
conditionally selected, the 19-row matched-resource contract, n_G from a proven U, fixed core primary, all-attempt pilot,
contingency never completing pairs, Q9 as calibrated scoped guard, Q10 causal lineage, uniform Q11, halt on exhaustion,
MG-1101 blocked until provider-contract proof. Research **concedes** b89 C-10 (v4's per-attempt ceiling and
last-attempt scoring) to R5/R7. Research **adds** three corrections: the Newcombe goldens are Table III, not Table II
(V: b11:54-55); R7's sizing table omits the 90-pair step at U <= 5/3 (V); under v5's zero-token-only retry rule the pilot
should reserve 2.50 per cell, not 2.00 per attempt (I, part 3 §4). Research's own expectation on money is cautious: a
useful GEN path at U <= 1.50 is unlikely at b47 planning prices (I, part 3 §3); F0b-4 decides.

## 1. Design draft v5 (item 1; full text part 1)

v5 = v4 + every R7 decision + the 15 b89 conflicts, under the 23 requested headings. Every b89 row is disposed:

| b89 | Topic | v5 disposition (I) | Where |
|---|---|---|---|
| C-01 | Tool-set names | names only: GEN (study), RDR only as a separate owner-accepted study; no letters | §2, §5 |
| C-02 | Q9 | renamed "scoped reference overlap or injection"; 9a-9d; exact spec; R7's 10 plants; 9c fallback | §8; part 4 §1 |
| C-03 | Q10 | five origins + unattributed status; sidecar; NE5' multiset; 20 fixtures | §7; part 4 §2 |
| C-04 | Q11 | R7 route-appropriate Q11, uniform Q1-Q11 (A); B prospective only | §6; part 4 §3 |
| C-05 | n_G vs n_E | n_G from U only; n_E scenario only; extension option A | §14-15 |
| C-06 | contingency, start rule | E - spent - held >= 2U; contingency allow-list of three items | §13; part 3 §5 |
| C-07 | pilot | all attempts, 10 status kinds, C_p 2.50/cell (r = 0) preferred, band 2..14, censoring no-go | §12; part 3 §4 |
| C-08 | money quantities | billed, booked, C, w, U, W defined; uncached counter is an engineering prerequisite | §13; part 3 §1 |
| C-09 | ceiling curve | exact for the recorded path only if prefix-equivalence mocks pass; else "trajectory sensitivity" | §18 |
| C-10 | retry | **research concedes**: no cap reset; one registered zero-token no-send retry only | §11 |
| C-11 | repairs | answer defects consume repairs symmetrically; stops do not; full issue text | §10 |
| C-12 | byte equality | fixed portions byte-equal; state-dependent portions equal in definition, hashed | §9 row 3 |
| C-13 | floor | n_G >= 100; 60-90 only on explicit owner acceptance (research would hold the money) | §14 |
| C-14 | 0 USD feasibility | F0a/F0b with exit receipts; F0 PASS = eligible to request a pilot, not authorisation | §21 |
| C-15 | result language | numbers first; categories after; "within +-0.10" only if the whole CI is inside and pre-specified | §16 |

R7 decisions folded in beyond b89 (I): one fresh brief per pair (§3); strip native chords/motifs/notes, brief-derived
metadata declared (§4); GEN caps counted on the serialized request incl. optional/union parameters and transitive
handlers (§5); no extra facts for one arm outside treatment (§2); halt (§10); provider 400/latency never "definitive
no-send" (§11); prior lane key-switch rules do not carry over (§11); MG-1096 pop milestone before any paid pilot (§20);
SysEx excluded and 8-bar onset rule only if declared (§4); listening appendix limits (§19); MCP wording rule (§1).

## 2. Statistics (item 2; part 2)

- **Goldens (V):** Newcombe 1998 Table III, 18 rows: method 8 18/18, method 10 17/18 (the miss is the known print slip
  (1, 97, 1, 1), where methods 8 and 10 must coincide). First golden (20, 12, 2, 16): m10 0.056156 to 0.329207, m8
  0.061805 to 0.324162 (equal to b85r6 and rulings §36 from independent code). Exact McNemar added.
- **Coverage (I):** method 10 covers 0.936-0.971 across the symmetric grid (D 0.10-0.50, Delta < D, n 60-150, 2,000
  reps); method 8 slightly anticonservative at small D. D = 0.50 widens the interval by about 0.03 over D = 0.30.
- **Edge cases (V/I):** with no discordant pairs method 10 gives a non-degenerate interval (e.g. (30, 0, 0, 30):
  +-0.0317) while method 8 gives 0 to 0; one-sided discordance (Delta = D) under-covers (0.93; 0.88 at D = 0.02, n 100).
  Asymmetric concordance barely matters (half-width +-0.002, coverage 0.936-0.960 at n 100).
- **Extension A/B/C (I):** under cost/outcome correlation (25 scenarios, incl. arm-opposite links and correlations up to
  0.55 between core outcomes and extension size), pooled option B keeps bias < 0.005 and coverage 0.931-0.958 and gains
  0.02-0.04 of half-width. Not the verification R7 requires; **option A stays recommended**.
- **Grid (I):** at D 0.30, P(interval excludes 0) for Delta 0.15 is 0.59 (n 60), 0.79 (100), 0.87 (120), 0.94 (150); at
  D 0.50: 0.39, 0.59, 0.68, 0.74. Smallest Delta with 80% planning probability at n 100: 0.15 (D .3), 0.18 (D .4), 0.20
  (D .5).
- **Pilot band (I):** direction-neutral (arm swap leaves P(pass) unchanged); rejects pooled rates <= 0.02 or >= 0.98 with
  about 0.96 probability but passes 0.10/0.90 about half the time: a useful saturation screen, not a guarantee.
- **Margin (I):** "whole CI inside +-0.10" is near-unreachable at D >= 0.30, n <= 120 (P <= 0.07 under Delta = 0); the
  decision-relevant difference the funded core can resolve is **0.15-0.20**; 0.10 stays a discussion threshold.

## 3. Money (item 3; part 3)

- **Definitions:** billed (provider truth); booked (code, cache-priced); **C** = equal per-song uncached-equivalent
  allowance with reserve-before-request stop; **w** = per-request worst-case reservation; **U** = proven per-song bound on
  total evaluation-pot liability incl. holds and cache-write premium; **W** = structural route worst case (disclosure
  only). **n_G uses U only**; U >= C unless w is priced at max(input, cache-write) and proven safe.
- **R7 table (V):** correct as printed; the 90-pair step (U <= 1.6667) is missing; quote U to four decimals.
- **Pilot (I):** 10 status kinds; (a) 16 x 2.50 per cell vs (b) 20 x 2.00 per attempt. **Use (a)**: the only eligible
  retry (zero-token no-send) books 0, so it costs the cell's reservation nothing, and (a) leaves a higher C_p.
- **Contingency allow-list (I):** reconciliation (billed above booked), uncertain holds until reconciled, one registered
  zero-token same-cell retry; nothing else (full never-list in part 3 §5).
- **Pricing template:** part 3 §6, cells blank for the lead's token bounds (expected ~14:15 EST).
- **GEN at U <= 1.50 (I):** usable allowance about 1.35; a minimum useful GEN path (tool call + terminal per window, about
  32 requests) is about 1.3-2.9 USD at b47 planning prices; plausible only with compact schemas and results, outputs well
  under 3000 tokens, tools in a minority of windows and a tighter safe input bound. Expect 100 pairs to be hard; 60 at
  U <= 2.50 more plausible but coarse.

## 4. Q9 (item 4; part 4 §1)

Exact candidate spec: per-track onset-group events (sorted distinct pitch set; integer sixteenth quantisation
q = floor((8t + PPQ)/(2 PPQ)), halves up, any PPQ); exact (absolute pitch set + IOI) and near (transposition-invariant top
interval + chord intervals + IOI) views; maximal runs at any offset of any listed R track; **sliding mismatch rule**: every
12 consecutive events of a near run hold at most one mismatch; triviality filter before thresholds; fail at exact >= 16,
near >= 24, or union coverage >= 50% of the track's events by filtered runs >= 8; short tracks (< 8 events) cannot fail;
drums descriptive; reference identity by content hash from a frozen list. 9a/9b injection guard includes trivial-only
listed blocks. 9d arm-neutral screen over defaults, boundary values and a seeded grid. R7's 10 planted cases tabled.
Fallback: 9c descriptive, 9a/9b kept in Q, decided prospectively before registration.

## 5. Q10 (item 5; part 4 §2)

Five origins (`model_direct`, `model_selected_tool`, `deterministic_expansion`, `native_autonomous` incl. announced
fallback, `silent_fallback`) plus the separate **unattributed** checker status; first three qualify (expansion only from a
qualifying root). Sidecar keyed by stable note id (answer and tool-result ids and hashes, delivery order, source
multiplicity, parent and transform chain, supersession, export mapping), outside the Note type. NE5' rebuilds the
expected multiset with multiplicity independently and compares with the parsed SMF; the sidecar is checked, not trusted.
R7's 7 fixtures added to b85r6's 13.

## 6. Q11 verdict (item 6; part 4 §3)

**A: uniform Q1-Q11**, with R7's route-appropriate Q11 (accepted answer per required window linked to a successful,
non-truncated wire result; no offline fill; recovered truncation not a failure). Reasons: one endpoint per cell; the only
check at the wire layer where the §70 defect class shows; low floor risk because it mostly co-fails with Q1/Q10; b85r6's
"descriptive" view concerned b81's Coordinator form, which this route lacks. **B** (Q11 descriptive) only if the wire
schema cannot be qualified at F0 exit, fixed for every cell before registration.

## 7. Q1-Q8 edge rules (item 7; part 4 §4)

Table of 14 rows: format 1, any PPQ, SMPTE fails; velocity-0 = off; one EOT per track, no musical event after it; same-tick
off/on ordering; tempo +-1 us, conflicting or later tempo fails; 4/4 at tick 0; span E with tail inside E allowed;
manifest role map, drums channel 10, conductor content; sections from the brief; overlap, zero-length, ranges; SysEx
excluded; started-missing = 0, unstarted = administrative missing.

## 8. Request and repair (item 8; part 5 §1-2)

All 14 points reconciled with R7's amendments (accept 1-7, 9-11, 13-14; point 8 withdrawn in R7's favour; point 12 =
halt). Answer defects consume repairs symmetrically; transport, budget, cancel, deadline and unknown dispatch are stops.
N = 3 counts every dispatch; no N+1. Extra no-send fixtures listed. **Halt verdict: halt the song** once a required window
exhausts its repairs or meets a stop: Q is already 0, money and context are spared, the rule is equal in both arms.
MG-1101 terminal-history conformance: BLOCKED pending documented provider contract and offline payload proof (U).

## 9. Receipts R-1..R-4 (item 9; part 5 §3)

| Receipt | State |
|---|---|
| R-1 | Stage 1 done: b96 (623483ccc), 82 process rows; offline at most 15/40 final at 12:57-12:59; stage 2 after T6 |
| R-2 | b97 landed (076ed1d28): 2 blockers (MCP wording D-01, RR pooling D-02), 11 majors, 29 minors; dispositions pending |
| R-3 | open: bin-root, manifests (paid half 1,541/1,541 done), secret sweep, W/WSL/macOS legs, §70 bounds, 6.40 USD residue |
| R-4 | open: named SHA, X06 signature, E1-E16, owner packet; after R-1..R-3 |

## 10. Blockers and unknowns for R8/R9 (I/U)

1. MG-1101 provider contract (U; BLOCKED).
2. F16 GEN cost per request and per song (U; F0b-4); whether n_G >= 100 is reachable without crippling GEN.
3. Q9 detector qualification on synthetic calibration (U; fallback ready).
4. Wire-result schema on the candidate build for Q11 (U; else variant B by prospective choice).
5. Engineering prerequisites list (part 1 §20) has no recorded pass yet; MG-1096 pop milestone before any paid pilot.
6. Extension option B needs an independent coverage check under the exact registered rule if the owner wants it.

---

```
SUMMARY (b98, 13.R8 research input, 2026-12-10 ~13:18 EST; doc-only, outcome-blind, nothing registered or spent)
1. Design v5 drafted beside H2/H3 (part 1, 23 headings): GEN vs strong P+, F16 form, all 15 b89 conflicts disposed; C-10 conceded to R7.
2. Stats (stats_r8.py, seeds 20261212-14): Newcombe Table III (not Table II) goldens m8 18/18, m10 17/18 (known print slip); m10 coverage 0.936-0.971 to D .50.
3. Extension: pooled option B coverage 0.931-0.958 under cost/outcome links in 25 scenarios, still recommend A (fixed core primary).
4. Pilot band 2..14/16 is direction-neutral and a useful saturation screen only; decision-relevant margin 0.15-0.20, 0.10 discussion only.
5. Money: billed/booked/C/w/U/W defined, n_G from U only; R7 table right but misses 90 pairs at U <= 1.6667; pilot 16 x 2.50 per cell preferred.
6. GEN at U <= 1.50 unlikely at b47 planning prices (min useful path ~1.3-2.9 USD vs ~1.35 usable); F0b-4 decides; pricing template blank for ~14:15 bounds.
7. Q9 exact spec (onset-group events, integer quantisation, sliding 1-in-12 mismatch, union coverage) + R7's 10 plants; fallback 9c descriptive, 9a/9b kept.
8. Q10 five origins + unattributed status, sidecar, NE5' multiset, +7 fixtures; Q11 verdict A (uniform Q1-Q11); Q1-Q8 edge table (SysEx excluded).
9. Requests: 14 points reconciled, halt the song on exhaustion, MG-1101 BLOCKED; receipts: R-1 stage 1 done (b96), R-2 packet landed (b97), R-3/R-4 open.
```
