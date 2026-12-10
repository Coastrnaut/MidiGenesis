# b85r6 parts 7-8: X8 money and independent statistics for the 400 USD study (13.R6 input)

Date: 2026-12-10 (EST). Doc-only research agent, outcome-blind. Inputs read: 13.R5 (`MidiGenesis-tmp/r6/r5.md`, whole,
§6 in detail), b75 §§2.3, 3, 4.5-4.7, 6.1-6.7, 7; b82 §§1-3 (goldens, simulation, M4-M6, M9); b47 rev 2 §3.6;
rulings-2026-12-10 §36, §60-§62. Code read only through `git show/git grep 3190b5597 -- src` (no build, no binary, no
token, no paid call, no run output, no result file). Nothing existing was edited. Every number below is either code fact,
arithmetic on stated planning values, or a simulation on assumed parameters; none is a measured F16 cost or outcome.

Labels: **V** verified here (code at 3190b5597 or recomputed arithmetic); **R** reported by another document (cited);
**I** inference or proposal; **U** unknown.

Script: `agents-1210b/b85r6/stats_r6.py`, `python -I`, standard library only. Seeds: **20261210** (interval grid,
5,000 replicates per cell), **20261211** (money simulation, 4,000 replicates per cell). Full output:
`agents-1210b/b85r6/stats_r6_output.txt`.

---

## Part 7. X8 money

### 7.1 Three money quantities, defined against the code (V unless marked)

| Quantity | Definition | Where it lives at 3190b5597 |
|---|---|---|
| **Billed USD** | What the provider actually charges the key (console/invoice). Ground truth for money; known only after reconciliation. The route never sees it. | Not in code. §62 (R) shows it differs from booked: 4.204130 USD of zero-token key-2 credit refusals booked in the reserve share but not billed, and about 6.40 USD still unreconciled ("under review", never zero). |
| **Booked USD (code)** | Per request, the key-ring charge: `estimateCost(actual usage)` at the configured user prices, **including cache-write and cache-read rates** when usage reports them; the full preflight worst case when usage is not reported; 0 when the failure is classed unbilled. | `src/ai/key_ring.cpp:576-585` (`settle`), `:631-648` (decorator); `src/ai/budget.cpp:41-72` (`estimateCost`), `:470-490` (attempt ledger: not sent = 0; HTTP >= 400 without usage = "assumed not billed" 0; otherwise worst case). |
| **Booked uncached-equivalent allowance (design)** | b47 §3.6 / b75 §3.1: every token, cache reads and writes included, priced at the uncached input rate, plus output. The quantity C and E are stated in. | **Not in code**: `git grep -i "uncached\|booked"` over src, tools and tests returns nothing (V). It is a design counter the route must add [engineering confirms]. |
| **Worst-case reservation (per request)** | Before dispatch: input upper bound `ceil(chars/2) + 16 x (turns + 1)` tokens (system, turns, tool calls, tool results, tool definitions and output schema all counted) priced at the **uncached** input rate, plus `maxTokens` output. Reserved on the key, released and replaced by the charge on settle; **kept reserved, never resent** on an uncertain failure (timeout, network, cancelled, server error, malformed response). | `src/ai/budget.cpp:79-102` (`estimateInputTokensUpperBound`, `preflightEstimate`); `src/ai/key_ring.cpp:523-556` (`preflight` adds `worst` to `reservedMicros`), `:373-398` (`decideRollover`: stop when spent + reserved + worst > combined cap), `:401-406` (uncertain/unbilled classes). |
| **Per-session cost limit (song ceiling as implemented)** | Before each request: refuse (over-cap, needs explicit approval) when `knownCost + worst > maxCost`. `knownCost` is booked at user prices (cache rates included), not uncached-equivalent. | `src/ai/budget.cpp:378-425` (V). |

Consequences (I):

1. **The implemented song stop is "reservation before request", not "booked crossing".** A song stops once
   booked + next worst case > C, so the usable allowance is C minus one request reservation. b82 M5 is confirmed in code;
   b75 §3.2's "exact" ceiling-curve claim must re-score with the same reservation rule on the per-request log.
2. **"Billed is never higher than booked uncached-equivalent" (b47 §3.6) is not guaranteed.** Cache writes are priced
   above the uncached input rate in the provider's published price structure (not re-checked in this pass, U for the
   exact multiplier). At 3190b5597 `src` sets no `cache_control` (V: `git grep cache_control` is empty), so explicit
   cache writes should not occur on the current route; whether the provider caches anything without it is U. The study
   should log cache-write tokens per request and treat any as a reconciliation item.
3. **Booked can be below billed** on the classes the code books at 0: unbilled failure kinds and HTTP >= 400 without
   usage. If the provider bills any of these, booked under-counts. This is one candidate explanation for part of §62's
   6.40 USD residue; it is a hypothesis (I), not a finding.
4. **The per-request reservation is roughly twice the real input.** `chars/2` against a typical 3.5-4 chars per
   token (I) makes the input part of the reservation about 2x actual. It protects money but shortens the usable song
   allowance by up to one inflated reservation.

**Stated per-request reservation used below (I).** b47 §3.6 planning prices 4 / 20 USD per million input / output
tokens (R), `--max-tokens 3000` (b47 §2, b75 §2.3 row 8, R): output part 3000 x 20e-6 = 0.0600. A late T request at
9,200 real input tokens (b47's T third call, R) reserves about 18,400 x 4e-6 = 0.0736. **w = 0.134, rounded up to
w = 0.15 USD per request.** A structural song maximum is 16 windows x 3 attempts (1 + 2 repairs) x N = 3 requests = 144
requests, so **W_song ~ 144 x 0.15 = 21.6 USD** at that context size, more with context growth (I). For scale, the lane O
worst case was 48.65 USD per song (§61, R).

### 7.2 n by guarantee versus n by expectation

- **Guaranteed n** (13.R5 form): n_G = min(150, 10 x floor(300 / (20 x C))). It is guaranteed only if C is an
  enforced upper bound on each song's booked allowance **including the in-flight reservation and held uncertain
  reservations**, and every pair reserves 2C before it starts. Then any outcome path completes n_G pairs from E = 300
  alone. Thresholds (V): n_G = 150 at C <= 1.00; 120 at C <= 1.25; 100 at C <= 1.50; 70 at C <= 2.14; 60 at C <= 2.50;
  below 60 (no-go) at C > 2.50.
- **Expected n** (b75 §4.5): n_E = min(150, 10 x floor(300 / (10 x (u_P+ + u_T)))). A target, not a funded count.
- **Stop-short risk** is the probability that the whole-pair start rule (start pair k only if E - spent - held >= 2C)
  ends the block before the target. It is 0 at n_G by construction. At n_E it depends on the cost spread and on C.

Simulation (seed 20261211, 4,000 reps; song cost lognormal with the stated mean and CV, censored at C; contingency not
used): see table 7.2. Columns: guaranteed n; share of songs stopped by C per arm; n_E at the true means; probability the
block completes n_E; n95 = the largest multiple of 10 completed with probability >= 0.95.

| Scenario (mean P+ / T) | CV | C | n_G | T capped | P+ capped | n_E | P(complete n_E) | n95 |
|---|---|---|---|---|---|---|---|---|
| b47 low (0.795 / 1.480) | 0.5 | 1.25 | 120 | 0.550 | 0.116 | 130 | 1.000 | 150 |
| b47 low (0.795 / 1.480) | 0.5 | 1.5 | 100 | 0.395 | 0.057 | 130 | 1.000 | 140 |
| b47 low (0.795 / 1.480) | 0.5 | 2.5 | 60 | 0.090 | 0.004 | 130 | 0.883 | 120 |
| b47 low (0.795 / 1.480) | 0.5 | 5.0 | 30 | 0.002 | 0.000 | 130 | 0.370 | 120 |
| b47 low (0.795 / 1.480) | 0.5 | 10.0 | 10 | 0.000 | 0.000 | 130 | 0.077 | 110 |
| b47 low (0.795 / 1.480) | 1.0 | 1.25 | 120 | 0.416 | 0.169 | 130 | 1.000 | 150 |
| b47 low (0.795 / 1.480) | 1.0 | 1.5 | 100 | 0.333 | 0.119 | 130 | 1.000 | 150 |
| b47 low (0.795 / 1.480) | 1.0 | 2.5 | 60 | 0.148 | 0.037 | 130 | 1.000 | 140 |
| b47 low (0.795 / 1.480) | 1.0 | 5.0 | 30 | 0.030 | 0.004 | 130 | 0.658 | 120 |
| b47 low (0.795 / 1.480) | 1.0 | 10.0 | 10 | 0.003 | 0.000 | 130 | 0.263 | 110 |
| b47 mid (1.325 / 2.466) | 0.5 | 1.25 | 120 | 0.885 | 0.455 | 70 | 1.000 | 130 |
| b47 mid (1.325 / 2.466) | 0.5 | 1.5 | 100 | 0.793 | 0.309 | 70 | 1.000 | 110 |
| b47 mid (1.325 / 2.466) | 0.5 | 2.5 | 60 | 0.396 | 0.057 | 70 | 1.000 | 80 |
| b47 mid (1.325 / 2.466) | 0.5 | 5.0 | 30 | 0.042 | 0.001 | 70 | 0.999 | 70 |
| b47 mid (1.325 / 2.466) | 0.5 | 10.0 | 10 | 0.001 | 0.000 | 70 | 0.943 | 60 |
| b47 mid (1.325 / 2.466) | 1.0 | 1.25 | 120 | 0.655 | 0.364 | 70 | 1.000 | 140 |
| b47 mid (1.325 / 2.466) | 1.0 | 1.5 | 100 | 0.571 | 0.286 | 70 | 1.000 | 130 |
| b47 mid (1.325 / 2.466) | 1.0 | 2.5 | 60 | 0.332 | 0.120 | 70 | 1.000 | 90 |
| b47 mid (1.325 / 2.466) | 1.0 | 5.0 | 30 | 0.103 | 0.023 | 70 | 1.000 | 70 |
| b47 mid (1.325 / 2.466) | 1.0 | 10.0 | 10 | 0.018 | 0.002 | 70 | 0.892 | 60 |
| aisong-like (0.56 / 0.81) | 0.5 | 1.25 | 120 | 0.125 | 0.026 | 150 | 1.000 | 150 |
| aisong-like (0.56 / 0.81) | 0.5 | 1.5 | 100 | 0.063 | 0.010 | 150 | 1.000 | 150 |
| aisong-like (0.56 / 0.81) | 0.5 | 2.5 | 60 | 0.004 | 0.000 | 150 | 1.000 | 150 |
| aisong-like (0.56 / 0.81) | 0.5 | 5.0 | 30 | 0.000 | 0.000 | 150 | 1.000 | 150 |
| aisong-like (0.56 / 0.81) | 0.5 | 10.0 | 10 | 0.000 | 0.000 | 150 | 1.000 | 150 |
| aisong-like (0.56 / 0.81) | 1.0 | 1.25 | 120 | 0.175 | 0.083 | 150 | 1.000 | 150 |
| aisong-like (0.56 / 0.81) | 1.0 | 1.5 | 100 | 0.124 | 0.055 | 150 | 1.000 | 150 |
| aisong-like (0.56 / 0.81) | 1.0 | 2.5 | 60 | 0.038 | 0.013 | 150 | 1.000 | 150 |
| aisong-like (0.56 / 0.81) | 1.0 | 5.0 | 30 | 0.005 | 0.001 | 150 | 1.000 | 150 |
| aisong-like (0.56 / 0.81) | 1.0 | 10.0 | 10 | 0.000 | 0.000 | 150 | 1.000 | 150 |

b47 high (pair 7.582): n_E = 30, no-go at every C; full rows in the output file.

Reading (I):

- At b47's mid window-route prices (pair 3.791) **no C gives a guaranteed n >= 60 without stopping a large share of T
  songs on C**: n_G = 60 needs C <= 2.50, where 33-40% of T songs (and 6-12% of P+ songs) stop on the ceiling; n_G = 100
  (C = 1.50) stops 57-79% of T songs. Those stops are Q = 0 by design (b75 §3.2), so the guarantee would be bought by
  making the ceiling, not the tools, decide the primary. With a C that rarely binds (5-10), n_G is 10-30: no-go. The
  expected rule gives 70 and completes it with probability 0.89-1.00, because 300 / 3.791 = 79 leaves slack. 13.R5's "do
  not promise 70-130 funded pairs" is right; at mid prices the honest guaranteed figure is below 60.
- At b47 low prices, stop-short risk is real when n_E fills E tightly: n_E = 130 completes with probability 0.88 at C = 2.5
  (CV 0.5) and only 0.37 at C = 5, because the whole-pair rule needs 2C of headroom at the end.
- At aisong-like costs (0.56 / 0.81, a different route, R4, R) the guaranteed rule reaches 100-120 at C = 1.25-1.50 with
  6-18% of T songs capped. **100-120 guaranteed pairs with rare ceiling stops need an F16 route at roughly one third of
  b47's mid window prices or less.** Actual F16 cost is U.
- n95 is inflated at low C because capped songs are cheap failures; it must be read beside the capped shares. It is a
  legitimate cost-only target only if registered with C fixed first; the guaranteed core plus cost-only extension below
  removes the stop-short risk instead.
- Model limits (I): lognormal costs, independent songs, arms equal in CV, no reruns, no held reservations; the
  reservation-before-request stop is approximated as booked = min(cost, C).

**Research view on sizing (I):**

1. Register **n_G** as the funded core (whole n reserved at the common C), as 13.R5 prefers. Not-run pairs are then
   exceptional (keys, driver).
2. Optional **cost-only extension in blocks of 10** up to 150: after the core, a script that sees no Q value starts the
   next block of 10 pairs only if E - spent - held >= 10 x 2C. Pair order is the sealed salt order, so extension depends
   on money only, not on outcomes. The primary is computed once, over core plus completed blocks. Registered before
   the pilot or not at all.
3. **Unfundable next pair**: if E - spent - held < 2C before any pair (core or block), the block ends; every remaining
   intended pair is "not run (budget)", administrative missing, inside the 6.3 bounds. The contingency is never used to
   start or finish a pair. This replaces b75 §4.7 (b) "plus the unused contingency".
4. If n_G < 60 at the C the pilot requires, the study is **no-go as written** (13.R5); return to the 0 USD feasibility
   work, not to a smaller primary or a larger contingency.

### 7.3 Pilot: count every initiated attempt; can 8 statuses per arm fit 40 USD?

**Corrected rule (I, replaces b75 §7.2's "completed songs only" and its factor-2 fallback):**

- An **initiated attempt** is any pilot attempt with at least one request that passed preflight (a reservation was
  made): first attempts, attempt-2 reruns, capped, failed, partial, halted and model-refused attempts. Its cost is booked
  charge plus any reservation still held (uncertain) at its worst case. A zero-token spend refusal is an initiated
  attempt with 0 booked and is counted operationally.
- Per-arm all-attempt cost = sum over every initiated attempt of the arm / 8 pilot cells; the tail statistic is the
  largest single attempt. A capped attempt enters as ">= C_p" (right-censored), never as its completed-song cost.
- **Accounted status** per cell (13.R5): qualified-or-not is not shown; the status is one of complete, capped,
  model-side stop, provider-side halt, not run. Eight accounted statuses per arm are required, with no unresolved
  `uncertain` reservation and the route and guard fields present.
- Any unstarted pilot cell, or any unresolved reservation, is **no-go** (fresh owner decision), not a fallback.
- **Censoring no-go:** if 2 or more of 8 songs in either arm stop on C_p, the pilot cannot support a main C above C_p;
  report pooled cap counts and stop (no-go or fresh owner decision).

**Arithmetic under enforced reservations.** The pot must hold every initiated attempt at its ceiling:
(16 + r) x C_p <= 40, with r the most reruns allowed inside the pot. With the per-attempt reservation equal to the song
ceiling C_p (whole-attempt reservation, single worker, sequential):

| Pilot reruns inside the 40 (r) | Largest C_p | Requests that fit one attempt at w = 0.15 |
|---|---|---|
| 0 (reruns from contingency) | 40 / 16 = **2.50** | 16 |
| 4 (2 per arm, the 7.3 technical limit) | 40 / 20 = **2.00** | 13 |

- So **yes, 8 statuses per arm fit 40 USD only with a per-attempt pilot ceiling of 2.00-2.50 USD.** A 16-window song
  needs at least 16 requests (one per window, no revision or repair), so at w = 0.15 a 2.00 ceiling cannot even reserve
  one request per window at the same time; it works only because reservations are released request by request (the
  song's booked charge, not 16 simultaneous reservations, must stay under C_p). The usable allowance is C_p - w.
- b75 §7.2's pilot ceiling **W per song (~21.6 USD at the stated w, I) cannot be reserved**: one pair needs 2W ~ 43 > 40.
  13.R5's pilot defect is confirmed.
- At b47 mid prices the T mean (2.466) is at or above both feasible C_p, so a third to more than half of T pilot songs would stop on C_p (see table
  7.2's capped shares at C = 2.0-2.5). The pilot would then fund and still fail the censoring no-go. **The pilot is
  informative only if the F16 route costs well under about 2 USD per song**, which no measured number shows yet (U).

### 7.4 The 60 USD contingency: rules (I)

Allowed, each draw logged with cell, reason, amount and time:

1. One same-cell provider-side or driver-fault rerun per cell (b75 §6.7), at its own ceiling C, booked to the
   contingency. Capacity: floor(60 / C) reruns (24 at C = 2.50, 40 at C = 1.50).
2. Reservations held on `uncertain` requests until reconciled (the cell's song ceiling still contains them; the
   contingency covers only the evaluation pot's shortfall while they are held).
3. Reconciliation residue: billed above booked (cache writes, booked-zero classes billed), each item named.
4. Pilot reruns if the owner chose the r = 0 row of 7.3.

Never: a new pair or block, raising C or any ceiling, covering a routine shortfall of E, an outcome-driven rerun, a
second rerun of a cell, extending the pilot, or any draw that would let a request run without its reservation.

If the contingency cannot cover a rerun at C, the rerun is not done; that cell is "not run (contingency)", missing,
inside the 6.3 bounds. Unused contingency stays unspent. Every contingency draw is a disclosure line.

---

## Part 8. Independent statistics

### 8.1 Goldens (V, reproduced by `stats_r6.py`)

| Row (e, f, g, h), z | Method 10 | Method 8 |
|---|---|---|
| (20, 12, 2, 16), 1.959964 | 0.056156 to 0.329207 | 0.061805 to 0.324162 |
| (35, 14, 0, 1), 1.959964 | 0.146074 to 0.417462 | 0.157320 to 0.414872 |
| (1, 98, 0, 1), 1.959964 | 0.917087 to 0.991643 | 0.917406 to 0.991584 |
| (27, 0, 0, 27), 1.959964 | -0.035070 to 0.035070 | 0.000000 to 0.000000 |
| (54, 0, 0, 0), 1.959964 | -0.066414 to 0.066414 | -0.066414 to 0.066414 |
| (0, 30, 0, 0), 1.959964 | 0.839468 to 1.000000 | 0.839468 to 1.000000 |
| (2, 97, 1, 0), 1.959964 | 0.872116 to 0.985366 | 0.872116 to 0.985366 |
| (20, 12, 2, 16), 1.644854 | 0.079009 to 0.310462 | 0.083761 to 0.306145 |

All rows equal b82 §1.1 and rulings §36 to six decimals. The first golden (20, 12, 2, 16) gives **0.056156 to 0.329207**
(method 10) and 0.061805 to 0.324162 (method 8). The implementation is the §36 text: Wilson without continuity correction,
phi numerator max(eh - fg - n/2, 0) when eh > fg, else eh - fg, phi = 0 when the margin product is 0, z = 1.959964.

### 8.2 Grid: expected half-width and P(interval excludes 0)

Model (b75 §6.5, b82 §1.2): per pair both = neither = (1 - D)/2, T-only = (D + Delta)/2, P+-only = (D - Delta)/2.
One `random.Random(20261210)` stream, `choices` with cumulative weights, 5,000 replicates per cell. "Excl. 0" is
P(L > 0); P(U < 0) is in the output file (at most 0.007 in every Delta > 0 cell). The normal column is
1.96 x sqrt((D - Delta^2)/n).

Each cell: method-10 mean half-width / P(L > 0), then method 8 in brackets (half-width / P), then the normal half-width.

| D | Delta | n 60 | n 90 | n 100 | n 120 | n 150 |
|---|---|---|---|---|---|---|
| 0.10 | 0.00 | 0.082 / 0.016 [0.076 / 0.035] 0.080 | 0.067 / 0.021 [0.063 / 0.024] 0.065 | 0.063 / 0.025 [0.060 / 0.029] 0.062 | 0.057 / 0.023 [0.055 / 0.027] 0.057 | 0.051 / 0.023 [0.049 / 0.027] 0.051 |
| 0.10 | 0.05 | 0.081 / 0.172 [0.075 / 0.260] 0.079 | 0.066 / 0.297 [0.062 / 0.317] 0.065 | 0.062 / 0.331 [0.059 / 0.354] 0.061 | 0.057 / 0.400 [0.054 / 0.431] 0.056 | 0.051 / 0.489 [0.049 / 0.523] 0.050 |
| 0.10 | 0.10 | 0.079 / 0.735 [0.072 / 0.864] 0.076 | 0.064 / 0.948 [0.060 / 0.982] 0.062 | 0.060 / 0.981 [0.057 / 0.995] 0.059 | 0.055 / 0.995 [0.052 / 0.999] 0.054 | 0.049 / 0.999 [0.047 / 1.000] 0.048 |
| 0.20 | 0.00 | 0.113 / 0.021 [0.108 / 0.030] 0.113 | 0.092 / 0.026 [0.090 / 0.029] 0.092 | 0.087 / 0.024 [0.085 / 0.027] 0.088 | 0.080 / 0.022 [0.078 / 0.028] 0.080 | 0.071 / 0.026 [0.070 / 0.029] 0.072 |
| 0.20 | 0.05 | 0.112 / 0.122 [0.107 / 0.160] 0.112 | 0.091 / 0.183 [0.089 / 0.189] 0.092 | 0.087 / 0.183 [0.085 / 0.198] 0.087 | 0.079 / 0.223 [0.078 / 0.242] 0.080 | 0.071 / 0.274 [0.070 / 0.283] 0.071 |
| 0.20 | 0.10 | 0.110 / 0.393 [0.106 / 0.461] 0.110 | 0.090 / 0.580 [0.087 / 0.593] 0.090 | 0.085 / 0.609 [0.083 / 0.632] 0.085 | 0.078 / 0.711 [0.076 / 0.737] 0.078 | 0.070 / 0.801 [0.069 / 0.816] 0.070 |
| 0.20 | 0.15 | 0.107 / 0.779 [0.102 / 0.833] 0.107 | 0.087 / 0.940 [0.084 / 0.947] 0.087 | 0.083 / 0.955 [0.080 / 0.961] 0.083 | 0.075 / 0.978 [0.074 / 0.982] 0.075 | 0.067 / 0.995 [0.066 / 0.996] 0.067 |
| 0.20 | 0.20 | 0.102 / 0.996 [0.097 / 0.999] 0.101 | 0.083 / 1.000 [0.080 / 1.000] 0.083 | 0.079 / 1.000 [0.076 / 1.000] 0.078 | 0.072 / 1.000 [0.070 / 1.000] 0.072 | 0.064 / 1.000 [0.063 / 1.000] 0.064 |
| 0.30 | 0.00 | 0.137 / 0.025 [0.133 / 0.028] 0.139 | 0.112 / 0.027 [0.110 / 0.028] 0.113 | 0.106 / 0.027 [0.105 / 0.028] 0.107 | 0.097 / 0.025 [0.096 / 0.026] 0.098 | 0.087 / 0.028 [0.086 / 0.030] 0.088 |
| 0.30 | 0.05 | 0.136 / 0.109 [0.132 / 0.112] 0.138 | 0.111 / 0.145 [0.109 / 0.147] 0.113 | 0.106 / 0.144 [0.104 / 0.147] 0.107 | 0.097 / 0.167 [0.095 / 0.176] 0.098 | 0.087 / 0.194 [0.086 / 0.207] 0.087 |
| 0.30 | 0.10 | 0.134 / 0.295 [0.131 / 0.306] 0.136 | 0.110 / 0.423 [0.108 / 0.426] 0.111 | 0.104 / 0.446 [0.103 / 0.455] 0.106 | 0.096 / 0.512 [0.094 / 0.524] 0.096 | 0.086 / 0.611 [0.085 / 0.627] 0.086 |
| 0.30 | 0.15 | 0.132 / 0.581 [0.128 / 0.593] 0.133 | 0.108 / 0.776 [0.106 / 0.779] 0.109 | 0.102 / 0.818 [0.101 / 0.823] 0.103 | 0.094 / 0.874 [0.092 / 0.881] 0.094 | 0.084 / 0.933 [0.083 / 0.940] 0.084 |
| 0.30 | 0.20 | 0.128 / 0.859 [0.124 / 0.871] 0.129 | 0.105 / 0.966 [0.102 / 0.967] 0.105 | 0.099 / 0.973 [0.097 / 0.975] 0.100 | 0.091 / 0.991 [0.089 / 0.992] 0.091 | 0.081 / 0.997 [0.080 / 0.998] 0.082 |
| 0.40 | 0.00 | 0.156 / 0.026 [0.153 / 0.026] 0.160 | 0.129 / 0.027 [0.127 / 0.028] 0.131 | 0.122 / 0.021 [0.121 / 0.023] 0.124 | 0.112 / 0.027 [0.111 / 0.029] 0.113 | 0.100 / 0.022 [0.100 / 0.023] 0.101 |
| 0.40 | 0.05 | 0.156 / 0.096 [0.153 / 0.097] 0.160 | 0.128 / 0.111 [0.127 / 0.117] 0.130 | 0.122 / 0.117 [0.121 / 0.126] 0.124 | 0.112 / 0.135 [0.110 / 0.143] 0.113 | 0.100 / 0.159 [0.099 / 0.164] 0.101 |
| 0.40 | 0.10 | 0.155 / 0.246 [0.151 / 0.247] 0.158 | 0.127 / 0.326 [0.126 / 0.339] 0.129 | 0.121 / 0.363 [0.119 / 0.375] 0.122 | 0.111 / 0.403 [0.109 / 0.421] 0.112 | 0.099 / 0.499 [0.098 / 0.509] 0.100 |
| 0.40 | 0.15 | 0.153 / 0.476 [0.149 / 0.477] 0.155 | 0.125 / 0.621 [0.123 / 0.631] 0.127 | 0.119 / 0.663 [0.118 / 0.676] 0.120 | 0.109 / 0.758 [0.108 / 0.773] 0.110 | 0.098 / 0.829 [0.097 / 0.837] 0.098 |
| 0.40 | 0.20 | 0.149 / 0.729 [0.146 / 0.729] 0.152 | 0.122 / 0.877 [0.121 / 0.882] 0.124 | 0.116 / 0.910 [0.115 / 0.916] 0.118 | 0.106 / 0.955 [0.105 / 0.959] 0.107 | 0.095 / 0.981 [0.094 / 0.983] 0.096 |

Reading (I):

- Half-widths depend mainly on D, then n. At D = 0.30 they run from about 0.13 (n 60) to 0.085 (n 150); at D = 0.40
  from about 0.155 to 0.10. Method 8 is about 0.003-0.007 narrower, and excludes 0 slightly more often; method 10 is
  the registered primary (§36).
- The normal approximation tracks the method-10 mean half-width to within about 0.004 in every cell, so 13.R5's quick
  checks (.133 / .109 / .094 / .084 at D .30, Delta .15) are confirmed; simulated .132 / .108 / .094 / .084.
- 13.R5's reported probabilities (b70, R) check out: Delta .15, n 90 gives P(L > 0) 0.94 (D .20) and 0.78 (D .30), R5
  quoted .93 / .78; Delta .10, n 90 gives 0.58 / 0.42 (R5 .59 / .42); D .40, n 60, Delta .20 gives 0.73 (R5 .72);
  Delta .10, D .30, n 150 gives 0.61 (R5 .63).
- P(excl. 0) at Delta = 0.15, D = 0.30: 0.58 at n 60, 0.78 at n 90, 0.82 at n 100, 0.87 at n 120, 0.93 at n 150. At
  Delta = 0.10 it reaches 0.80 only at D = 0.20, n = 150 (and at D = 0.10). At Delta = 0.05 it stays under 0.3 for
  D >= 0.20.
- Under Delta = 0 (extra rows, not requested), method 10's P(L > 0) is 0.016-0.028 per cell, near the nominal 0.025.
  Method 8 reaches 0.035 at D = 0.10, n = 60: plain phi is slightly anticonservative when discordant pairs are few,
  which supports keeping method 10 primary.
- Sample sizes 13.R5 quotes check out (V): 80% power at Delta 0.10, D 0.30 needs n = 233
  ([1.96 sqrt(0.30) + 0.8416 sqrt(0.29)]^2 / 0.01 = 233.1); half-width 0.10 at D 0.30 near 0 needs 116; 0.08 needs 181.

### 8.3 Research view of "120+ preferred, 100 acceptable, 60-90 coarse" (I)

- **Agree with the ordering, with one correction of emphasis.** Going from 100 to 120 buys about 0.01 of half-width
  and +0.05-0.08 on P(excl. 0) at Delta 0.15. Going from 60 to 100 buys about 0.03 of half-width and +0.15-0.25. The big
  step is 60 -> 100; 100 -> 120 is modest. "100 acceptable" is the right floor for a confirmatory-sounding estimate;
  "120+ preferred" is a nice-to-have, not worth weaker safeguards (13.R5 agrees).
- **60-90 is coarse, not useless:** half-width 0.09-0.14 at D 0.20-0.30. It shows a 0.20 difference at D <= 0.30 with
  probability >= 0.86 and a 0.15 difference with about 0.58-0.94. It cannot distinguish 0 from 0.10.
- **D decides more than n.** b82 M9 is right that D near 2p(1 - p) is likely when one stochastic run decides a 16-window
  all-or-nothing endpoint: D 0.32-0.50 for p 0.2-0.5. At D 0.40 even n 150 shows Delta 0.10 with only about 0.5.
  The owner should read the D = 0.30-0.40 rows, not the D = 0.20 rows, as the planning case.
- An interval inside +/-0.10 around a near-zero estimate needs a half-width well under 0.10: that is plausible only at
  D <= 0.20 with n >= 100 (half-width 0.087 at n 100, 0.080 at n 120). At D >= 0.30 the expected half-width is 0.087 even
  at n 150, so "within +/-delta" stays unlikely (b75 §6.5's table agrees).

### 8.4 Is 400 USD worth it, or must a 0 USD feasibility phase come first? (I)

**A 0 USD feasibility phase must come first; the 400 USD is worth spending only if it passes.** Reasons:

1. **b82 X1 (floor/ceiling of Q) is unguarded.** If the pooled qualification rate is near 0 or 1, the main block buys a
   table near (0, 0, 0, n) and a narrow interval that reads "within +/-delta". Nothing in v3 checks this before money.
   A 0 USD run of both arms on the study route with local Qwen and the mock, through the independent oracle, shows
   whether Q = 1 is reachable at all and whether the oracle fails closed only where it should. It cannot measure the
   paid model's rate, so the paid pilot still needs b82's sign-free pooled band (for example 2-14 of 16).
2. **Money (Part 7).** The F16 cost is U. At b47 mid prices the guaranteed rule gives no fundable C and the pilot cannot
   be both funded and informative. The 0 USD phase gives token counts per request and per song on the real route,
   which, priced, give F, w and a credible W_song. Without them neither n_G nor C_p can be set honestly.
3. **Value if it passes.** At n 100-120 and D 0.30, a 0.15 difference is shown with about 0.8-0.9 probability and a
   null leaves a half-width near 0.10. That is a worthwhile first controlled estimate, as 13.R5 says. At n 60 it is a
   large-effect probe only.

**Go condition for spending (I):** after the 0 USD phase, (a) priced pre-pilot costs give n_G >= 100 at a C that the
pre-pilot songs rarely reach, (b) both arms reach Q = 1 on development briefs, (c) the reservation-before-request stop,
uncached-equivalent counter and held-reservation accounting are implemented and tested on planted logs. If (a) gives only
60-90, the owner decides explicitly whether a coarse large-effect estimate is worth 400 USD; research's recommendation
would then be to hold the money (13.R5 §6 last paragraph).

---

## Summary for 13.R6 (I)

- Billed, booked (code, cache rates, reservation-replaced) and booked uncached-equivalent (design only, not in code) are
  three different numbers; the route enforces "reservation before request" at user prices.
- Guaranteed n needs C <= 1.50 for 100 pairs and C <= 1.25 for 120; at b47 mid prices that caps most T songs, so 100-120
  pairs fit only at roughly one third of those prices.
- Pilot: 8 accounted statuses per arm fit 40 USD only at C_p 2.00-2.50 per attempt; W-per-song is unfundable.
- Statistics: goldens reproduced; normal approximation within 0.004 of method 10; 60 -> 100 is the big gain; plan on
  D 0.30-0.40.
- 0 USD feasibility first, then the paid pilot with a pooled-Q band, then 400 USD only at n_G >= 100 or an explicit owner
  choice.
