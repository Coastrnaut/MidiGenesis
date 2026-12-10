# b27: T2 analysis script (pre-specified, tested on synthetic fixtures only)

MIDI lane exploratory study T2, not evidence. Written 2026-12-10 before any T2 outcome was read: no T2 result.json,
wire log or run log was opened. Field layout was taken from the source at 8555d5e46
(tests/tools/real_validation.cpp `cmdAiSong` from :2880, `wireLogTotals` :585-640, wire dispatch/result lines :470-545;
src/orchestration/coordinator.cpp :458-480, role.cpp :345-346).

## Files

- `t2_analysis.py`: the analysis (Python standard library, `python -I`).
- `make_fixtures.py`: writes a synthetic T2 tree (fake result.json and wire.jsonl, same field layout) with planted values.
- `test_t2_analysis.py`: builds the synthetic tree in a temp folder and checks the script against the planted answers.

sha256 after the section 41 update: t2_analysis.py 6dcd91c6270417581baf8424fbaa3984c51b82241e0e443529977cf536f4092a;
make_fixtures.py 0b9933afc212e9718cc2a13a1c6cd023e75e4d00f6e2c28c3ff36c4ef70647ee;
test_t2_analysis.py be91bcfb12c9f8401f885f441f8ec5b1bbafecb9acea58fafd6ef0775eced230.
(First version, before section 41: t2_analysis.py 04e62c9c…b866, make_fixtures.py cfae7fb3…7fc7, test 371bb581…cb6f.)

## What the script does (the rule and its source)

- Rows from t2-order.txt (logs sha256 as read and LF-normalised; the committed value is 7438a6cc…6fe7). Song folder
  `<brief>_s<seed>_t<tokens>_k<turns>`, attempt n >= 2 in `<folder>-a<n>` (SUF, §32).
- Row outcome = its **last attempt that reached the model** (wire_log_totals input + output tokens > 0) (G2, T2-7).
  Earlier attempts are listed; their 0-token dispatch worst cases are "booked not billed" (§31(c), G5).
- A row is missing (and its block incomplete) when: no folder; no attempt reached the model; its configuration
  (role_max_tokens, role_tool_turns, session_output_tokens 32768, seed, brief.id) differs from the order row; a cap
  refusal (`refused_by_cap` > 0) or a billing refusal after tokens inside the song (G4). Complete block = all 4 rows
  analysable (T2-2). Incomplete blocks are listed in T2-T4.
- Per song (§35 + update): loops = `generation.tool_loops`; failed = entries of `generation.tool_loop_failures`
  ("role: code") with code response.tool_input, response.truncated, tool.loop_limit or budget.tokens; reduced caps =
  wire.jsonl dispatch lines with `max_tokens` < the cell's role cap that are **not a full-session value** (rulings
  §41), excluding the plan call (the leading dispatches at the first dispatch's limit, at most 2 = plan + one repair);
  f = min(1, (failed + reduced) / loops), undefined when
  loops = 0 (T2-1); sensitivity f without reduced caps; h = tool.loop_limit entries; approved =
  `generation.proposals.approved`; completed = `final.committed` is true; USD = `wire_log_totals.charged_usd`.
- Estimands over complete blocks (protocol §3): tokens = mean over blocks of [mean f(400,·) - mean f(1500,·)] (blocks
  with an undefined f left out, T2-1); turns h = mean[mean h(·,4) - mean h(·,8)]; turns approvals = mean[mean a(·,8) -
  mean a(·,4)].
- Bootstrap (T2-6): one `random.Random(20261209)`, 10,000 resamples, each `choices(complete blocks, k=n)`, the three
  estimands on the same resample in the order tokens, h, approvals (tokens over the drawn blocks whose f is defined),
  nearest-rank 5th and 95th percentiles.
- Decision rules exactly as §3: tokens positive = mean f at 1500 <= 0.30 and tokens lower bound > 0 and completed 1500
  >= completed 400 - floor(2n/24) (T2-5) and mean billed USD 1500 <= 2 x 400; turns positive = both turns lower bounds
  > 0 (so [0, 0] does not exclude 0); k* = 8 if turns positive, else 4. Nothing estimable gives "no" and k* = 4.
- Output: the b4 Part 2 shells T2-T1..T2-T5 filled (markdown) and a JSON with every row, block contrast and number.
  Output is deterministic (no timestamps, sorted keys, root folder by basename only).

## Run on the real folder later (only after T2's last song has ended; no interim look)

```
python -I -B t2_analysis.py --root <MidiGenesis-out T2 folder> --order ../../t2-order.txt --md t2-analysis.md --json t2-analysis.json
```

Check first that the printed order sha256 (LF-normalised) is 7438a6cc8cdb2e293355d937fff78be914dda3b68165ba90aa46314733d46fe7,
and run `python -I -B test_t2_analysis.py` again on the same machine. T2-T5's preceding MIDI batch and key columns come
from T2-run.log, which the script does not parse.

## Rulings §41: full-session request limits (resolved before any T2 row is read)

The first version counted every dispatch below the role cap (§35 as written). At 8555d5e46 the fixed role requests
stay below 1500 by design, so §41 counts a dispatch as a reduced cap only when its `max_tokens` is not one of: the plan
limit (the song's first dispatch), the cell's `role_max_tokens`, the run's `max_tokens` (result.json), and each role
literal through `min(literal, max(maxOutputTokens, roleMaxTokens))` (role.cpp:346). Literals, read from
`git show 8555d5e46:...` and hard-coded in t2_analysis.py with their source lines (also printed in the output):

| Role request | Source at 8555d5e46 | Literal |
|---|---|---|
| lead composer, `ctx.budget.maxOutputTokens` | src/orchestration/lead_composer.cpp:542 (default `ProviderBudget::maxOutputTokens` = 1024, include/midigenesis/orchestration/role.h:47) | 1024 |
| independent critic, `criticDiffRequest(..., 800)` | src/orchestration/independent_critic.cpp:189 | 800 |
| melody hooks, `roleRequestMaxTokens(budget, 600)` | src/orchestration/melody_specialist.cpp:221 | 600 |
| specialist commentary, `roleRequestMaxTokens(budget, 400)` | src/orchestration/specialist_util.cpp:144 | 400 |
| theorist, `roleRequestMaxTokens(budget, 400)` | src/orchestration/theorist.cpp:443 | 400 |

These five are every `askProvider(` caller in src/ at 8555d5e46. `roleRequestMaxTokens` (role.h:66-69) returns the role
cap when it is above the literal, otherwise the literal, so with a full session the 400 cells carry {400, 600, 800,
1024} plus the plan and run limits, and the 1500 cells add 1500. The coordinator lowers `maxOutputTokens`,
`roleMaxTokens` (coordinator.cpp:478-479) and the tool-loop allowance (role.cpp:57, coordinator.cpp:515) only when the
session's remaining output tokens are smaller, so any other value below the role cap is a session clamp and is counted.
The A4 condition "below the cell's role cap" is kept (§35 stands otherwise); the output lists, per cell, the full-session
values, the below-cap dispatches not counted and the reduced values counted.

## Test output (synthetic data only), `python -I -B test_t2_analysis.py`, 2026-12-10, after §41

Fixture plan (make_fixtures.py docstring): 4 base cells with planted f .4/.3/.2/.1; the (400,4) and (1500,4) songs
also send the literal requests 1024/800/600/400 and the (1500,8) songs 1024/800 (not counted), the (1500,4) songs a
session clamp at 377 (counted); rows 3-24 attempt 1 a 0-token credit refusal with decoy values and the real song in
`-a2`; row 76 configuration mismatch, row 80 cap stop, row 83 f capped at 1, row 88 plan refused (0 loops), row 92
only a 0-token refusal, row 96 no folder.

```
PASS complete blocks = 20 (1-18, 21, 22)
PASS incomplete blocks = 19, 20, 23, 24
PASS tokens estimand over 19 blocks (22 has an undefined f)
PASS tokens effect = (18 x 0.2 - 0.2) / 19
PASS turns effect on h = (19 x 1 + 0.5) / 20
PASS turns effect on approvals = planted mean
PASS sensitivity without reduced caps = (18 x 0.25 - 0.2) / 19
PASS (400,4): provider.max_tokens not counted, f = 0.4
PASS (400,8): budget.tokens counted (A4)
PASS (1500,4): session clamp 377 counted (20 complete-block songs; all rows 23 x 377 + row 83's 700)
PASS (1500,4): literal requests 1024/800/600/400 below the cap not counted (section 41)
PASS (1500,8): literal 1024/800 requests and the 1000 plan call give 0 reduced caps
PASS full-session values: 400 cell {400, 600, 800, 1024, 8192}, 1500 cell adds 1500
PASS role literals listed with source lines
PASS unit: 377 is never a full-session value; 1024 and 800 always are
PASS row 83: f capped at 1, sensitivity 2/2
PASS mean f at 1500 = (18 x 0.3 + 1.1) / 38
PASS completed 40 vs 39, tolerance floor(40/24) = 1
PASS USD means 1.65 vs planted 400 mean
PASS decision: tokens positive, turns positive, k* = 8
PASS rows 1-2 read from attempt 1
PASS rows 3-24 read from -a2
PASS decoy attempt-1 values never read
PASS booked not billed = 23 x 0.191
PASS row 96 missing: no folder
PASS row 92 missing: only a 0-token refusal
PASS row 80 missing: cap stop
PASS row 76 missing: configuration mismatch
PASS no incomplete block in the contrasts
PASS row 88: 0 loops, f undefined
PASS block 22 out of tokens, in both turns estimands
PASS bootstrap tokens matches the independent re-implementation
PASS bootstrap turns_h matches the independent re-implementation
PASS bootstrap turns_approved matches the independent re-implementation
PASS empty root: 0 blocks, not estimable, k* = 4
PASS two runs byte-identical (markdown and JSON)
36/36 checks passed
```
