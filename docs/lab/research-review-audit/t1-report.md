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
- Paired difference, tools minus direct: **+0.317**, with a 90% paired Newcombe hybrid score interval (method 10) of **(0.208, 0.420)**.
- The interval was computed by research's own script, not by a product binary.

## Secondary outcomes

| Arm | Cells | Accepted | USD | USD per accepted | Requests | Repairs | Tool calls | loop_limit |
|---|---|---|---|---|---|---|---|---|
| claude-tools (limit 6) | 60 | 54 | 21.232164 | 0.393188 | 298 | 1 | 318 | 5 |
| claude-direct-mgl (1 repair) | 60 | 35 | 6.647028 | 0.189915 | 104 | 44 | 0 | 0 |

- **Tools arm failures:** 5 `tool.loop_limit` (1 in seed 2, 4 in seed 3) and 1 `response.tool_input`.
- **Direct arm failures:** all 25 are invalid plans after the one repair. By counts: 20 `mgl.sem.unknown_reference`, 3 `mgl.harm.cadence_mismatch`, 1 `mgl.sem.unknown_param` and 1 `mgl.arr.unknown_instrument`. These are the errors a validator loop can see and fix.

## Decision rules (as frozen)

- **(a) Limit no longer binding** (at most 3 loop_limit cells of 60): 5. **Fails.**
- **(b) Not worse** (point estimate >= 0 and 90% lower bound > -0.10): +0.317, lower bound 0.208. **Holds.**
- **(c) Cost** (tools USD per accepted <= 2 x direct): 0.393188 / 0.189915 = 2.07. **Fails, narrowly.**
- **Frozen verdict:** (a) fails, so the result is **"limit 6 still binding"**.

## Reading (exploratory)

- The validator tool loop accepted clearly more plans than direct generation with one repair: +32 points, with the whole interval above +20 points.
- Its cost per accepted plan was about 2.07 times as high, just over the frozen 2x line.
- 5 of 60 tools cells still stopped at the limit. The frozen rule asks for at most 3, so the limit is still binding.
- None of this is evidence: one exploratory study, one model, one effort level (medium), one corpus of 30 prompts.
- The frozen verdict stands as written. The size of the acceptance gain is reported beside it and does not replace it.
