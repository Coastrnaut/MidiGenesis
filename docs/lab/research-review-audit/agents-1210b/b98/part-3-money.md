# b98 part 3: money for v5 (13.R8 item 3)

Doc-only, outcome-blind, 2026-12-10. No balance, key, invoice, run cost record or provider was read or called. Prices
are planning values from b47 §3.6 (R: 4 USD per million input tokens, 20 USD per million output tokens); the current
price of the chosen model is **U** until F0b-4 records a dated published price. Code facts are at `3190b5597` as read
in b85r6 parts 7-9 (V there; not re-read here).

## 1. Definitions (I; the five quantities)

| Symbol | Definition | Who sets it | Used for |
|---|---|---|---|
| **billed** | What the provider charges the key, known after reconciliation (console or invoice). Ground truth for money. | provider | reconciliation, contingency items |
| **booked** | The key ring's charge per request at configured prices **including cache-write and cache-read rates**; the full preflight worst case when usage is not reported; 0 for classes the code treats as unbilled (V: b85r6 7.1, `key_ring.cpp:576-585`, `budget.cpp:470-490`) | code | operator spend, cost tables |
| **C** | Per-song **experimental allowance in booked uncached-equivalent USD** (every input, cache-read and cache-write token at the uncached input rate, plus output). Equal in both arms. The song stops when committed + w(next request) > C. Not in code at 3190b5597 (V: b85r6 7.1). | owner, after F0 | equal resources (matched row 13), ceiling stops |
| **w** | Per-request worst-case reservation before dispatch: (input upper bound + overhead) x max(input, cache-write rate) + max_tokens x output rate; held, never resent, on an uncertain failure (V: wire guard formula, b85r6 9.1 fact 2) | code | reservation |
| **U** | Proven per-song upper bound on **total evaluation-pot liability** (billed-risk, including outstanding holds, cache-write premiums, estimator overhead and rounding). | F0b-3/4 proof, research reviews arithmetic | **n_G only** |
| **W** | Structural worst case of the route per song: every allowed request (16 windows x 3 attempts x N = 144) at its maximum size. Reported to show which ceilings can bind; never reserved or funded. | F0b-4 | disclosure |

Relations (I):

- **U >= C in general.** C is priced at the uncached input rate; billed can exceed that when cache writes occur (priced
  above the input rate in the provider's published structure; exact multiplier U) or when a class booked at 0 is billed
  (b85r6 7.1 consequence 3, a candidate reading of part of the 6.40 USD residue, I). U = C holds only if (a) every w is
  priced at max(input, cache-write) and is a proven upper bound (safe tokenizer bound, output <= max_tokens, capped final
  turn), (b) the song stop uses the same w, and (c) held uncertain reservations stay inside the song's C. Otherwise
  U = C + the largest premium term, stated per request class.
- n_G uses U only (R7 §4, r7.md:74). Using C in the formula needs a written proof that U <= C.
- W is not U: W (b85r6 estimate about 21.6 USD at w = 0.15, I) is the cost of the structural maximum; the enforced C cuts
  any song off long before W, so U is set by C plus premiums, not by W.

## 2. Check of R7's table (V: `stats_r8.py` section 7)

R7's rows (r7.md:76-84) are correct for the U values printed: 1.00 -> 150, 1.25 -> 120, 1.50 -> 100, 1.67 -> 80, 2.00 -> 70,
2.50 -> 60, 5.00 -> 30; half-widths 1.96 sqrt(D/n) at D .30/.40/.50 match to three decimals (e.g. 1.50: .107/.124/.139).
Two notes:

1. The 90-pair step is missing: **U <= 5/3 = 1.6667 gives 90**; "1.67" gives 80 (300 / 33.4 = 8.98). Quote U to four
   decimals in the protocol. Full thresholds: 150 <= 1.0000; 120 <= 1.2500; 100 <= 1.5000; 90 <= 1.6667; 80 <= 1.8750;
   70 <= 2.1428; 60 <= 2.5000; 50 above 2.5000.
2. The normal half-width equals the method-10 mean half-width within 0.006 at Delta = 0 (part 2 §2), so the table is a
   fair planning summary; actual intervals use method 10.

## 3. Does a useful GEN path plausibly fit U <= 1.50? (I, reasoned from code facts; not measured)

Code facts (V at 3190b5597, b85r6 7.1, 9.1): reservation-before-request on every layer; input upper bound
ceil(chars/2) + 16 x (turns + 1) tokens, about twice real input; max_tokens 3000 on the study route (R: b47); tool
definitions, tool results and schemas count as input; no budget-dependent trimming. Planning w = 0.134, rounded 0.15 (b85r6
7.1, I). So the usable allowance at C = 1.50 is about C - w = 1.35 (the last request must still fit its reservation).

| Path (16 windows, I) | Requests | Real cost per request (planning, I) | Song cost |
|---|---|---|---|
| P+ minimum (one accepted draft per window) | 16 | 0.03-0.08 (4,000-9,200 input, 800-2,000 output tokens) | 0.5-1.3 |
| GEN minimum useful (one tool call + terminal answer per window) | 32 | 0.04-0.09 (tool definitions and results add input) | 1.3-2.9 |
| GEN with a tool in half the windows | 24 | as above | 1.0-2.2 |
| b47 window-route planning means (R) | - | - | P+ 1.325, T 2.466 (mid) |

Reading (I):

- **Not plausible at b47 mid prices**: the GEN minimum useful path (about 32 requests) alone is about 1.3-2.9 USD, at or
  above the usable 1.35. At C = 1.50 most GEN songs that use tools in most windows would stop on C (b85r6 table 7.2: 57-79%
  of T songs capped at mid prices). That is the case R7 forbids: a C that routinely stops the treatment's intended
  workflow (r7.md:38).
- **Plausible only if** (all three): per-request real cost about 0.04 or less (compact GEN schemas, small tool results,
  output well under 3000 tokens), tools used in a minority of windows or one tool call per window with short results, and
  a safer but tighter input estimator than chars/2 (which wastes about half the reservation). b85's aisong-like means
  (0.56 / 0.81, a different route, R) would fit; F16's GEN route is unmeasured (U).
- So research's expectation: **100 pairs at U <= 1.50 is unlikely for a useful GEN path at planning prices; 60 pairs at
  U <= 2.50 is more plausible but coarse** (half-width about 0.16-0.18 at D 0.4-0.5). F0b-4 decides; if neither
  qualifies, keep the money (R7 §2).

## 4. Pilot accounting: 2.50 per cell vs 2.00 per attempt (I)

Ten status kinds for every initiated attempt (I, consolidated from R7 §4 pilot and §5 points 8, 10; each in cost and
status): (1) complete; (2) capped at C_p (ceiling stop); (3) answer defects exhausted (repairs used up); (4) valid model
content refusal; (5) truncated with no recovery; (6) deadline or cancel; (7) provider error after send, charged or
partial; (8) uncertain dispatch, reservation held; (9) definitive zero-token no-send refusal; (10) not started (no
request passed preflight; not an attempt, but a cell status that blocks GO).

| | (a) per cell, r = 0 | (b) per attempt, r = 4 |
|---|---|---|
| Reservation | 16 cells x 2.50 = 40.00 | 20 attempts x 2.00 = 40.00 (16 first + 4 reserved retries) |
| Usable per song | 2.50 - w = 2.35 | 2.00 - w = 1.85 |
| Retry | inside the cell's 2.50; only kind (9) is eligible, which booked 0, so the retry gets the whole 2.50 | own 2.00 reservation from the 4 extra; at most one per cell |
| Censoring | capped attempts enter as ">= 2.50" | ">= 2.00" |
| Per-assigned-cell mean | arm total (all attempts, booked + held) / 8 | same |
| Per-attempt mean | arm total / initiated attempts of the arm | same |
| GO needs | 16 cells with an accounted status, no unresolved (8), no (10), required logs present | same |

**Verdict (I): use (a).** Under v5 the only eligible retry is kind (9), a zero-token no-send, which consumes nothing from
the cell's reservation, so (a) funds the retry at no cost to the per-song ceiling and keeps C_p higher (2.50 vs 2.00).
(b) only helps if charged retries were allowed, which v5 forbids. A kind (8) hold stays inside its cell's reservation
until reconciled; kinds (7) and (8) are never retried.

## 5. Contingency (60 USD): exact allow-list (I, from R7 §4 and b85r6 7.4, R7 overriding b85r6 item 1)

Allowed, each draw logged with cell, kind, amount, time and authority:

1. **Reconciliation:** billed above booked for a named request (cache-write premium, a class booked at 0 but billed),
   inside the total hard cap.
2. **Uncertain holds:** the evaluation pot's shortfall while a kind (8) reservation is held, released on reconciliation.
3. **Registered same-cell retry after a definitive zero-token no-send**, only under the frozen retry policy, at most one
   per cell, never resetting the song's C.

Never: a new pair, block or arm; raising any ceiling; an ordinary evaluation shortfall; completing or rescuing a started
song that reached C; resending an uncertain request; an outcome-driven rerun; a second retry; extending the pilot;
calling an overrun a "billing adjustment". On an unknown charge or discrepancy: stop and keep the liability. If the
contingency is exhausted: refuse further draws and report original status and missingness. Unused contingency stays
unspent. (b85r6 7.4 item 1, "one provider-side or driver-fault rerun per cell", is withdrawn: R7 point 8.)

## 6. Pricing template for the engineering token bounds (cells blank; to be filled from the lead's bounds ~14:15)

Price inputs (dated published price, source, date; no live call): input ____ USD/Mtok; output ____; cache write ____;
cache read ____; overhead tokens per request ____ (code: 400 + 16 x (turns + 1)); rounding: micro-USD up.

| Request class | Arm | Max input tokens (safe bound) | Of which tool definitions | Of which tool results | max_tokens | Cache write possible? | w (USD) |
|---|---|---|---|---|---|---|---|
| First draft request | P+ | | 0 | 0 | | | |
| Revision after validation feedback | P+ | | 0 | 0 | | | |
| Tool-call request | GEN | | | | | | |
| Request after tool result | GEN | | | | | | |
| Terminal request (MG-1101) | GEN | | | | | | |
| Repair request | both | | | | | | |

| Song path (16 windows) | Arm | Requests | Sum of w (upper) | Planning real cost | Fits C - w? |
|---|---|---|---|---|---|
| Minimum (1 request per window) | P+ | 16 | | | |
| Ordinary (checks, some revisions) | P+ | | | | |
| Minimum useful (tool + terminal per window) | GEN | 32 | | | |
| Ordinary GEN | GEN | | | | |
| Adversarial (all repairs, max context growth) | both | 144 | | | |

Derived: U = ____ (proof: ____); n_G = min(150, 10 floor(300 / (20 U))) = ____; C = ____; W = ____; share of synthetic
ordinary paths that reach C: P+ ____, GEN ____; precision at n_G (part 2 grid): ____.
