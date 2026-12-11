# T1 report: bench tool budget at limit 6 on the frozen build (exploratory, not evidence)

Label: "MIDI lane exploratory study T1, engineering share; not evidence".

Protocol: midi-lane-studies-protocol.md section 2, with amendments A1 (accepted means `status == "ok"`) and A2 (two seed halves).

Inputs: MidiGenesis-out commit be05296f.
- midi/T1-s2/cells.jsonl, sha256 be05a8fc6ab3f0189e7cbcec5039cff1340a26be081e69071d3e5b51fc17a83b
- midi/T1-s3/cells.jsonl, sha256 5b92aa7e98d5b40f936aaaefbab045a82953efe777ad9fd8d46f47a177f17406

Only process fields were read: arm, prompt, seed, status, error, repairs, requests, tool_calls and usd.

## Run

- Both halves completed: 120 cells, 60 complete (prompt, seed) pairs.
- No provider-refused cell, so no pair is excluded and the sensitivity analysis equals the primary one.
- Charged total: 27.879192 USD. This matches the lead's 27.8792, and the lead reported 0 tail alarms.

## Primary outcome (accepted = status ok)

| | Tools ok | Tools failed | Total |
|---|---|---|---|
| Direct ok | 34 | 1 | 35 |
| Direct failed | 20 | 5 | 25 |
| Total | 54 | 6 | 60 |

- Tools accepted 54/60 (0.900); direct accepted 35/60 (0.583).
- Paired difference, tools minus direct: **+0.317**, with a 90% paired Newcombe hybrid score interval (method 10, continuity-corrected phi) of **(0.203, 0.423)**. Method 8 (plain phi), shown as a sensitivity row: (0.207, 0.420).
- The interval was computed by research's own script, not by a product binary.
- **Correction (2026-12-10, rulings §36):** the first version of this report gave "(0.208, 0.420)" as method 10.
  That was method 8 (plain phi, 0.207473 to 0.419933; 0.208 came from rounding twice). Method 10 uses a
  continuity-corrected phi (Newcombe 1998, Stat Med 17:2635-2650, p. 2639): phi 0.225374, interval 0.203371 to
  0.422641. The verdicts do not change. This is a disclosure item.

## Secondary outcomes

| Arm | Cells | Accepted | USD | USD per accepted | Requests | Repairs | Tool calls | loop_limit |
|---|---|---|---|---|---|---|---|---|
| claude-tools (limit 6) | 60 | 54 | 21.232164 | 0.393188 | 298 | 1 | 318 | 5 |
| claude-direct-mgl (1 repair) | 60 | 35 | 6.647028 | 0.189915 | 104 | 44 | 0 | 0 |

- **Tools arm failures:** 5 `tool.loop_limit` (1 in seed 2, 4 in seed 3) and 1 `response.tool_input`.
- **Direct arm failures:** all 25 are invalid plans after the one repair. By counts: 20 `mgl.sem.unknown_reference`, 3 `mgl.harm.cadence_mismatch`, 1 `mgl.sem.unknown_param` and 1 `mgl.arr.unknown_instrument`. These are the errors a validator loop can see and fix.

## Decision rules (as frozen)

- **(a) Limit no longer binding** (at most 3 loop_limit cells of 60): 5. **Fails.**
- **(b) Not worse** (point estimate >= 0 and 90% lower bound > -0.10): +0.317, lower bound 0.203 (method 10; 0.207 by method 8). **Holds.**
- **(c) Cost** (tools USD per accepted <= 2 x direct): 0.393188 / 0.189915 = 2.07. **Fails, narrowly.**
- **Frozen verdict:** (a) fails, so the result is **"limit 6 still binding"**.

## Reading (exploratory)

- The validator tool loop accepted clearly more plans than direct generation with one repair: +32 points, with the whole interval above +20 points.
- Its cost per accepted plan was about 2.07 times as high, just over the frozen 2x line.
- 5 of 60 tools cells still stopped at the limit. The frozen rule asks for at most 3, so the limit is still binding.
- None of this is evidence: one exploratory study, one model, one effort level (medium), one corpus of 30 prompts.
- The frozen verdict stands as written. The size of the acceptance gain is reported beside it and does not replace it.

## Follow-up: backlog item for a configurable tool-iteration limit (owner "Yes, add it", relayed by the PM 2026-12-10)

- **What exists at 3190b5597.** The bench already accepts `--tool-iterations`: default 6 (tests/tools/real_validation.cpp:2262), any value 1..32 (src/evolution/comparative_benchmark.cpp:421). The backlog item therefore does two things:
  1. It narrows the bench and lab surface to a pre-set value set.
  2. It names that setting in the run record (`tool_iterations` is already written at :2307 and :2434).

  It does not change the in-app role loops. Those have their own turn limit (default 4, range 2..8), which T2 studies.
- **Value set: {6, 9, 12}.**
  - 6 is the default and the T1 value.
  - 9 and 12 are 1.5x and 2x. 12 also stays well inside the current 1..32 validation.
  - The dry-run worst case grows linearly, as requests = (1 + repairs) x iterations (:2285). At 12 the tools arm's W is about twice that at 6. Actual cost grows only for cells that would otherwise hit the limit.
- **Study that could justify a default change (T1b):**
  - **Design:** the frozen T1 design, paired tools@6 vs tools@12 on the same 30 prompts, with new seeds (4 and 5) so T1's seeds are not reused.
  - **Effort:** medium, plus a high-effort replicate of at least 30 pairs, because T1 covered medium only.
  - **Change the default to 12 only if all three hold:**
    - (a) loop_limit at 12 is at most 3 of 60;
    - (b) acceptance at 12 minus at 6 has a point estimate >= 0 and a 90% paired Newcombe lower bound > -0.05;
    - (c) USD per accepted plan at 12 is <= 1.25 x that at 6.
  - **9** is chosen only if 12 fails (c) and 9 meets (a)-(c).
  - The study needs an owner cap. As an exploratory study it informs a default; it is not evidence for the paper.
