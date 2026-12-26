# CLI paired rerun: protocol v5 (draft; no runs until the PM's GO)

Status: draft, 2026-12-11. It replaces v1 (paired-rerun-protocol-v1.md, kept for history) and folds in Codex 11.7.69 (review/discovery f53d2b934), which the PM relayed as joint work. The owner's scope is unchanged, quoted verbatim:
- ~17:55 EST: "not just frozen build, from all the previous runs".
- ~18:00 EST: "add the claude code cli to claude api evidence paid runs topic to a discussion for steering, we need to find a syngergistic way to use all those run evidence again".

The protocol sits under cli-backend-amendment-v3.md. The CLI is a separate arm and is never pooled.

## 1. Purpose and status of the evidence

Recorded real API cells are re-run on the Claude Code CLI and compared descriptively. There is no hypothesis test and no pooled effect. Recorded cells and their records are read only.

k = 3 CLI repeats per pair, where used, is a pilot budget. It is not evidence of precision.

## 2. Pairing

A pair matches on:
- brief or prompt text;
- role;
- build (the same binary by sha256, run from a copy);
- the tool contract (the arm's tool subset and its output form);
- every setting both backends can set: turn and request cap, time cap, output form.

Each pair keeps the recorded cell's identity: line, lane, arm, cell id, seed label, attempt.

Sampling controls the CLI does not expose are marked per pair as `not-matched:<control>`. They are temperature, top_p, seed, max_tokens per request, and tool-choice forcing. They are listed, not imitated. The system prompt can be set with `--system-prompt`; each pair gets the API cell's system text (corrected 2026-12-25; no run of this plan was found).

## 3. Same code

- Copies only: binaries go to C:/GIT/MidiGenesis-tmp/paired-bin-<sha>/, and the copy's SHA256SUMS is checked against the original.
- The inventory found 0 binary-unmatched pairs (paired/line-table.md). If one appears later, it is reported apart and never mixed in.

## 4. Samples and order

1. **Uniform sample first:** paired/sample-80-uniform.tsv. It is the primary descriptive set.
2. **Failure-enriched sample:** paired/sample-80-failure.tsv. It runs only after the uniform report, and it is published separately with:
   - each cell's inclusion probability under the 3:1 weighting;
   - brief-clustered uncertainty (cluster bootstrap over briefs);
   - descriptive intervals only.
3. **Exclusions:**
   - the 4 X38-MG286 local Qwen pairs, which are not Claude API cells; they are redrawn from the same line's Claude arms;
   - the X38 MG-375 and MG-642 rows, whose brief is built into the binary;
   - the holdout, H1, sealed entries, mock cells and fixtures.
4. **aisong strata:** in aisong, loop_limit counts role failures inside finished songs. So these strata use uniform allocation in both samples, with no failure weighting. The samples are redrawn under this rule with new seeds (20261214 uniform, 20261215 failure-enriched), recorded in sample-rule.md before the lists exist.

## 5. Comparability of a CLI turn and an API request

Turns and requests are compared only after checking that the units match:
- **CLI side:** `num_turns`, the count of assistant messages, and the count of tool_use blocks, from the stream.
- **API side:** requests and tool calls from the recorded logs.

A short calibration on C1/C2 cells reports how the CLI's turns, messages and tool calls relate. Until that relation is stated, turn counts are shown side by side and never as a difference.

## 6. Loop ablation (its own arm)

- **Caps:** `--max-turns` at 2, 4 and 8, plus a high ceiling of 40.
- **Cells:** a matched subset of recorded successes and failures, at least 6 of each, drawn by seed 20261216 within the uniform sample.
- **Recorded for each cap:**
  - the actual request or turn count and the tool-call count;
  - the stop stage: plan, first commit, validation, export, or the cap;
  - the outcome.
- This answers whether the API's loop budget explains the C1 gap. C1's API comparator failed 9 of 9 at tool.loop_limit after 2 requests.

## 7. Continuation (its own condition)

- A continuation cell starts the CLI from the recorded cell's last validated draft. It is compared against a fresh restart of the same pair.
- It is reported as a rescue condition, never as the pair's CLI result.

## 8. Offline extraction before any run

From the archived records, with no calls, for every sampled cell:
- the last validated draft (MGL or revision);
- the first point where the cell diverged from its brief's plan (first validation error or refused proposal);
- the failure stage.

Written to paired/offline-extract.tsv. It is also the input for the continuation condition.

## 9. Measurements under quarantine

- Truncation-based failure labels are quarantined in all pairs until tcrit/truncation.md is done.
- Pitch-in-scale metrics are quarantined until tcrit/dminor-fsharp.md is done.
- tcrit/quarantine.md lists every affected measurement.

## 10. What is compared, and records

**Compared:**
- finished or not, and the outcome class;
- turns, requests and tool calls (§5);
- stop stage;
- metric deltas on the exported songs, computed offline with the same binary copy;
- MIDI sha256 on both sides;
- the CLI estimate, never booked.

**Records:**
- Song files go in out/claude-code-arm/paired/<line>/.
- Committed: the inventory, the sample rule and lists, the per-pair table and the reports.

**Limits:**
- One cell at a time.
- Before each 20-cell batch, read the weekly usage. Stop if a batch adds more than 5 points or the total reaches 85%.
- No resend; a void cell is reported, not retried.

## 11. Answered and open

- Q-a: answered by Codex 11.7.69. The uses are paired, loop ablation (§6), continuation (§7) and offline extraction (§8).
- Q-b: answered. Uniform first; failure-enriched separately (§4).
- Q-c: moot. There are 0 binary-unmatched pairs.
- Q-d: answered. The loop ablation is its own arm (§6).
- Q-e: open. The metric set and its tolerance rules. Proposed default: the C1/C2 evaluate set, excluding quarantined metrics (§9).
