# CLI paired rerun: protocol v1 (superseded by paired-rerun-protocol-v5.md)

Status: draft, 2026-12-11. Owner (relayed verbatim by the PM, ~17:55 EST), answering "can we use all the evidence from the frozen build as side by side data for comparison with claude code cli?": "not just frozen build, from all the previous runs". The protocol sits under cli-backend-amendment-v3.md, which makes the CLI a separate arm that is never pooled. Runs start only after Codex has answered the T-CLI steering questions (review/discovery §11.7) and the PM gives the GO. Owner (~18:00 EST, relayed verbatim): "add the claude code cli to claude api evidence paid runs topic to a discussion for steering, we need to find a syngergistic way to use all those run evidence again".

## 1. Purpose

Use every previous real API run as the recorded API side of a paired, descriptive comparison with the Claude Code CLI. Nothing here tests a hypothesis, estimates a pooled effect, or changes any recorded run or record.

## 2. Pairing unit

- The unit is one recorded API cell: line, lane, arm, role, prompt or brief, seed label and settings, as recorded in its cells.jsonl or index.csv.
- The CLI cell reruns it with:
  - the same user prompt text, from the P-id in tuning.json or the brief id in briefs.json;
  - the same tool subset as the arm. claude-tools gets the role's MidiGenesis tools. claude-direct-mgl gets MGL validation tools only, and the model must return an MGL plan, which the harness compiles.
  - the same turn and time caps where the line set them, otherwise the C1 defaults (40 turns, 30 minutes).
- Seeds: the CLI has no seed control, so the recorded seed label is kept for pairing only.

## 3. Same code

- Each CLI cell runs on a copy of the exact binary its API cell used (bin-root frozen build, reserve build or the lane's build), identified by sha256.
- The frozen bin-root, freeze worktree, reserve-build folders and run folders are never run in place. They are copied to C:/GIT/MidiGenesis-tmp/paired-bin-<sha>/ first, and the copy's SHA256SUMS is checked against the original.
- Where the original binary cannot be located by sha, the pair is marked `binary-unmatched`. It runs on the lead's 69bdf1c16 copy and is reported in a separate table.

## 4. What is compared per pair (descriptive)

- finished or not, and the outcome class (C1 classes plus the API cell's recorded status and error);
- turns or requests, tool calls, tool errors and loop limits, stop reasons, output length;
- metric deltas on the exported songs, computed offline with the same binary copy;
- MIDI sha256 on both sides;
- CLI usage tokens and the cost estimate, which is never booked.

The recorded API cells, their logs and the MidiGenesis-out records are read only.

## 5. Run-to-run noise

- C2 (3 prompts x 3 CLI repeats) gives the first estimate of CLI spread.
- In the paired sample, 10 pairs chosen by the seeded rule get 2 extra CLI repeats.
- Where the recorded API line already has several seeds per prompt, their spread is the API-side noise.
- A backend difference is described as larger than noise only when it exceeds both spreads. No significance test is run.

## 6. Exclusions

- The holdout, never: no holdout path is opened, listed, copied or hashed.
- H1, sealed entries, mock or synthetic cells, and fixtures.
- Cells whose prompt text cannot be found are listed and skipped.

## 7. Sampling and limits

- Two first samples are proposed, and one is chosen at review. Both are written down in paired/sample-rule.md before the lists exist:
  - uniform (sample-80-uniform.tsv): 80 pairs, stratified by line x arm, square-root allocation, at least 1 per line, `random.Random(20261212)` after sorting by cell key;
  - failure-weighted (sample-80-failure.tsv): the same strata, with failed, loop-limit or max_tokens cells weighted 3:1 against finished cells, `random.Random(20261213)`, weighted without replacement. This uses the recorded failures as a difficulty index (T-CLI use 2).
- The per-line inventory (cells, binary sha, whether a copy is findable, failure, loop-limit and truncation counts) is in paired/line-table.md.
- After the first sample is reported, the study expands line by line, each by a new seeded rule written down before running.
- Weekly stop, read with get_usage before each batch of 20 cells: stop when a batch has added more than 5 points, or weekly use reaches 85%. Every reading is logged.
- One cell at a time. No resend of a CLI cell; a void or cli_error cell is reported, not retried, unless the protocol amendment for that line says otherwise.

## 8. Records

- Song files stay in out/claude-code-arm/paired/<line>/.
- Committed: paired/cell-inventory.tsv, sample-rule.md, sample-80-uniform.tsv and sample-80-failure.tsv, the per-pair results table (hashes, counts, metric deltas), and a report.
- Every cell records the backend, host, auth mode, CLI version, isolation flags and binary sha (run_cell.py).

## 9. Slots for the T-CLI steering answers

Each item below stays open until Codex's answer is recorded here with its §11.7 citation:
- Q-a: which T-CLI uses (paired, failure-targeted, `--max-turns` ablation 2/4/8/40, continuation from recorded drafts, wire files as replay fixtures for MG-1207/1217/1218, metric sensitivity) join this protocol, and which get their own.
- Q-b: the choice between the uniform and failure-weighted first samples.
- Q-c: how binary-unmatched pairs are treated (run on 69bdf1c16 and report apart, or skip).
- Q-d: whether a `--max-turns` arm runs inside the paired sample, and on which subset.
- Q-e: which metric set is used for the deltas, and its tolerance rules.
