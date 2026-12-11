# b132: owner decision packet for design v6.4 (400 USD study, GEN vs P+)
Doc-only research draft, 2026-12-10 ~17:50 EST. Refreshes `b121-v6.2-owner-packet.md` (not edited) to `b105/part-1-
design-v6.4.md` (§4, §10-§15, §18, §21, §23, §23a), its v6.4 and v6.3 change logs (with b126 corrections M1-M3) and
`b126/st-check-v6.3.md`. Outcome-blind: no run output, RC1 result or rulings file read. Registers, seals, spends nothing.
All numbers recomputed from the design formulas (`python -I` stdlib scratch, exact integers and Fraction, not
committed). Upper bounds on U in micro-USD, rounded down; g_max cut (not rounded) to 2 decimals.

## Plain terms
- **micro-USD**: millionths of a dollar (60,000,000 = 60 USD). **U**: the most one song can cost, set later from the
  dated price list; shown at 1.25 and 1.50 USD.
- **n_G**: number of brief pairs in the main comparison. Your floor: at least 100 pairs, 120 preferred. Below 100 = no-go.
- **X**: money held back only to absorb a proven mistake in the price table. Never used for ordinary work.
- **D (dev pot)**: money for the pipeline check on 8 dev briefs before the study (a "dev round" = 8 briefs x 2 arms = 16
  songs). r = rounds paid for in advance. D = 2 x s x r x U (s = dev briefs per round).
- **E_avail**: money left for the main study = 400 - 40 (pilot) - X - D. n_G = 10 x floor(E_avail / 20U), at most 150.
- **Edge**: the largest U (micro-USD) that still gives 100 pairs. A price that pushes U one micro-USD above it = no-go.
- **g_max**: how many times dearer than the table the true price may be before X runs out. **H1**: the locked decision
  table, hashed before any brief is written; a blank or vague answer blocks it.

**How to answer.** One line per item, in your words, to the PM. The PM records the literal, the date and time (EST),
and what you knew then (RC1 cost facts, price facts, who had access, any sense of which arm it favours; "none known" ok).
Item 1 must be answered before the price receipt (F0b-4); all items before H1. Never chosen from results.

### 1. Money split: X and the dev pot (B1o; §13.1, §13.2, §14, §23 X row)
Q: How much do we hold back for price errors (X), and how many dev rounds do we pay for in advance? The catch: with
2 prepaid rounds (default), U 1.50 no longer reaches 100 pairs. Keeping 1.50 costs X, dev briefs or pilot money.

| Option | X (USD) | s, r | D at 1.25 / 1.50 | n_G at 1.25 / 1.50 | Edge 100 / 120 (micro-USD) | g_max at 1.50 (1.25) |
|---|---|---|---|---|---|---|
| **(d) default** | 60 | 8, 2 | 40 / 48 | 100 / **80 no-go** | 1,293,103 / 1,102,941 | 3.32 at edge (3.40) |
| (d) with X 40 | 40 | 8, 2 | 40 / 48 | 110 / 90 no-go | 1,379,310 / 1,176,470 | 2.45 at edge (2.60) |
| (d) with X 80 | 80 | 8, 2 | 40 / 48 | 90 no-go / 70 no-go | 1,206,896 / 1,029,411 | 4.31 at edge (4.20) |
| (a) | 36 | 8, 1 | 20 / 24 | 120 / 100 | 1,500,000 / 1,265,625 | 2.20 (2.44) |
| (b) | 48 | 4, 1 | 10 / 12 | 120 / 100 | 1,500,000 / 1,258,064 | 2.60 (2.92) |
| (c) pilot pot = 16U | 52 | 8, 1 | 20 / 24 | 120 / 100 | 1,500,000 / 1,279,411 | 2.73 (3.08) |
| (a') | 25.2 | 8, 1 | 20 / 24 | 120 / 100 | 1,550,000 / 1,307,812 | 1.84 (2.00) |
| (b') | 37.6 | 4, 1 | 10 / 12 | 120 / 100 | 1,550,000 / 1,300,000 | 2.25 (2.50) |
| (c') pilot pot = 16U | 40.4 | 8, 1 | 20 / 24 | 120 / 100 | 1,550,000 / 1,322,058 | 2.34 (2.61) |

What each means:
- **(d)**: 60 USD safety, two paid dev rounds; 1.25 gives 100 pairs (120 needs U <= 1,102,941). Above 1,293,103 the
  rule picks a smaller song allowance C (more songs cut off).
- **(a)** cuts X to 36. **(b)** cuts the dev check to 4 briefs (pass = 1 of 4 per arm), X 48. **(c)** shrinks the pilot
  pot from 40 to 16U (20 USD at 1.25, 24 at 1.50); E_avail becomes 400 - 16U - X - D. **Zero margin**: edge exactly
  1,500,000, so any price rise at U 1.50 halts the study.
- **(a')-(c')** add a 3.33% margin (edge 1,550,000) for 10.8 / 10.4 / 11.6 USD less X; g_max drops 0.35-0.39.
- **With r = 1 (all of (a)-(c'))** a second dev round can start only if round 1 cost nothing. In practice you get
  one dev round, whatever K is (see item 4). Under (d) a third round starts only if rounds 1-2 cost at most half
  their worst case.
- Worst-case dev spend: (d) 32U (<= 41,379,296 at the edge); (a), (c) 16U = 24 USD at 1.50; (b) 8U = 12 USD.
- X 40 under (d): 1.50 still fails (90); edge only 1,379,310. X 80 under (d): 1.25 fails (90). Neither advised.
  Unspent X, D or pilot money is kept, never moved to other pots.

**Research recommendation: (d) with X = 60 USD.** Reason: two real chances to pass the dev check, and enough X
to absorb a price table error of about 3.3x. Cost: U must come in at or under 1,293,103 micro-USD.
If you value keeping 1.50 over the second dev round: each primed variant over its plain one (same pairs, a margin);
no preference among (a'), (b'), (c'). H1 literals (two lines):
`X = 60000000 micro-USD; set <YYYY-MM-DD HH:MM EST>; before F0b-4 price receipt: yes`
`Dev pot = F8, s = 8, r = 2 (option d); recorded <YYYY-MM-DD HH:MM EST>`
Other options (replace both lines; X line as above with the new X): `Dev pot = F8, s = 8, r = 1 (option a); X = 36000000` / `(option a', edge 1550000); X = 25200000` /
`s = 4, r = 1, dev pass >= 1 of 4 (option b); X = 48000000` / `(option b', edge 1550000); X = 37600000` /
`s = 8, r = 1, pilot pot = 16U, E_avail = 400000000 - 16U - X - D (option c); X = 52000000` / `(option c', edge
1550000); X = 40400000`.

### 2. What you knew when setting X (N12; §13.1)
Q: When you set X, which price facts did you already know? A statement, not a choice.
- Answer yes/no, then list any: list prices, cache or tier rates, RC1 cost facts. "Yes" is fine; a blank blocks H1.
H1 literal: `X exposure: <yes|no>; facts: <list|none>; recorded <YYYY-MM-DD HH:MM EST>`.

### 3. Content refusal (B2o; §10)
Q: If the model refuses on content grounds (a valid refusal, not an error), how is that song scored?
- **A (recommended): the song fails in its arm (Q = 0), no repair.** Every started song stays counted, so an arm that
  refuses more cannot look better. No extra money; no effect on n_G, g_max, X or D.
- B: a fixable answer defect, repaired within N requests (uses money; mixes refusals and bugs). C: drop it as missing
  (can favour the arm that refuses more; only worst/best bounds remain).
H1 literal: `Content refusal = assigned-policy failure, Q = 0, no repair; recorded <YYYY-MM-DD HH:MM EST>`.

### 4. Dev fix-round cap K (B3o; §21 item 2, §13.2)
Q: How many fix rounds may the dev check take before the design is declared no-go? Same K for both arms.
- Rounds are paid from D. Only r rounds (item 1) are paid in advance; the rest run only if money is left in D.
- **A (recommended): K = 3.** Under (d): rounds 1-2 guaranteed, round 3 only if rounds 1-2 cost <= 16U_dev. No change to
  n_G, X or g_max. Under (a)-(c'): in practice one round (see item 1).
- B: K = 2. Same money and n_G under (d); no third chance; more risk of a no-go (money kept).
- C: K = 5. Rounds 3-5 on leftover D only; more arm-specific fixing risk, longer schedule.
- Paying all 3 in advance (r = 3, X 60): n_G 90 / 70 at 1.25 / 1.50 (no-go); edge 1,209,677. r <= K, so K = 1 rules out (d).
H1 literal: `K = 3 (both arms); recorded <YYYY-MM-DD HH:MM EST>`.

### 5. Clustering (B2o; §18)
Q: In one side analysis, should briefs from the same grammar family be treated as related?
- **A (recommended): No.** Each brief is new, with its own seed, and paired with itself across arms. No family is
  defined. The main methods keep their independent-pairs assumption. No money, n_G or schedule effect.
- B: Yes, family = a named field of the frozen grammar. A clustered method and its source must be named before H1.
H1 literal: `Clustering = no; recorded <YYYY-MM-DD HH:MM EST>` (or `Clustering = yes; family = <grammar field>; method = <name, source>`).

### 6. 8-bar onset rule (B2o; §4)
Q: To count as qualified, must each 8-bar quarter of the song (bars 1-8, 9-16, 17-24, 25-32) start at least one note?
- **A (recommended): Yes.** One sentence in both arms' fixed text; the oracle checks it. A note held over from an earlier
  span does not count. Stops a song with silent stretches from counting as qualified. No money or n_G effect.
- B: No. Silent stretches allowed, reported only; slightly easier Q in both arms.
H1 literal: `Onset rule = yes (§4: each aligned 8-bar span 1-8, 9-16, 17-24, 25-32 has >= 1 note-on, velocity > 0; held notes do not count); recorded <YYYY-MM-DD HH:MM EST>`.

### 7. Treatment = GEN (B2o confirmation; §23 V3-2)
Q: Confirm the tested treatment is the curated GEN tool set, if the GEN tool census passes?
- **A (recommended): Confirm.** The design assumes it; if the census fails, no study, money kept. B: change it (new
  design v7, new red-team round, days of delay).
H1 literal: `V3-2 = GEN, conditional on F0a-1/F0b census; confirmed <YYYY-MM-DD HH:MM EST>`.

### 8. Extension (B2o confirmation; §15)
Q: After the main pairs, may leftover money run more pairs, and how are they reported?
- **A (recommended): Yes, description only.** Main pairs stay the only main result; extra 10-pair blocks run in sealed
  order by a script that sees no results; never promoted. Uses leftover E_avail.
- B: extra pairs strengthen the claim (only with independent coverage checks). C: none; money kept.
H1 literal: `Extension = option A (descriptive, never promoted); confirmed <YYYY-MM-DD HH:MM EST>`.

### 9. No re-runs; a spend refusal is a stop (B2o confirmation; §11 SR, §23a Retry)
Q: Confirm that no study song is ever re-run, and that a spend or key refusal simply stops the block?
- **A (recommended): Yes.** In the study lane (pilot, dev, main, extension) a spend or key refusal ends the block. Songs
  not started are counted as missing (with worst/best bounds). Nothing is re-run on any key. The per-lane rule's
  same-song re-run (12-10 14:58 EST) applies only to the exploratory lanes. Simplest money bounds.
- B: one re-run for a refusal that provably never reached the model (new written rule and extra reserve; not in v6.4).
H1 literal: `Retry = none, pilot and main; spend or key refusal = stop, no key-switch rerun; confirmed <YYYY-MM-DD HH:MM EST>`.

### 10. The 100-pair floor: what you knew at 14:58 EST (RT-21; §14, §23 V4-4)
The floor itself is decided (n_G >= 100, 120 preferred; no waiver after prices are known; below 100 = no-go, money
kept). Only a statement is owed: when you set it at 14:58 EST, which RC1 cost facts did you know?
- Answer yes/no, then which (RC1 spend per song, key-lane spend, list prices). Disclosed either way; a blank blocks H1.
  In item 1 terms the floor needs U <= 1,293,103 (d), 1,500,000 (a)-(c), 1,550,000 (a')-(c').
H1 literal: `Floor 2026-12-10 14:58 EST; RC1 cost exposure: <yes|no>; facts: <list|none>; stated <YYYY-MM-DD HH:MM EST>`.

### 11. Requests per window N (V4-2; owner cell)
Q: Keep N = 3 requests per window attempt in both arms?
- **A (recommended): N = 3.** All fixtures, costs and the title assume it.
- B: N = 4 (only before H1). 192 requests per song; cost per song rises by more than 4/3, so U rises and every edge
  in item 1 is likely crossed (no-go risk); fixtures redone.
H1 literal: `N = 3 (both arms); confirmed <YYYY-MM-DD HH:MM EST>`.

## Number check against the design files (this packet's scratch recomputation)
- Matches (all): n_G, D and E_avail rows of §14 (r 0-3, X 40/60/80); edges 1,500,000 / 1,388,888 / 1,293,103 /
  1,209,677 / 1,379,310 / 1,206,896; options (a)-(c) and (a')-(c') n_G 100 / 120, X, edges and g_max 2.20 / 2.60 /
  2.73 / 1.84 / 2.25 / 2.34; X cost 10.8 / 10.4 / 11.6 USD; g_max 3.00, 3.32, 3.48, 2.45, 4.31; 3.90 at U 1,000,000;
  0.8 x 1,293,103 = 1,034,482; 120-pair bound 1,102,941 (b126 M1, corrected); worst-case dev 41,379,296.
- New here (not in the design): the 120-pair edges (table) and g_max at 1.25.
- Mismatch 1 (wording): g_max's "16U_dev" and §11's "dev round 16" assume s = 8; under (b)/(b') a round is 8 cells
  (8U_dev). Values unchanged (20U dominates); the H1 F6 text should read 2sU_dev.
- Mismatch 2 (consequence not stated): §13.2 says rounds r+1..K run "on realized headroom". With r = 1, D = 16U_dev,
  so round 2 needs round 1 to have cost exactly 0: options (a)-(c') give one dev round in practice. The design
  presents (b) as "weakens the dev check" but does not say this of (a), (c) or the primes.
- Mismatch 3 (minor): (b') "-0.35" and (c') "-0.39" are differences of cut values (exact 0.3466..., 0.3866...).
- b121's item 1 figures ("100 at 1.50, 120 at 1.25" for X 60) assumed D = 0 and are superseded by item 1 above.
