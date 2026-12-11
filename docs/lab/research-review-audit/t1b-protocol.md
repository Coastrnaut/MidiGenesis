# T1b protocol: bench tool-iteration limit 6 vs 12 on the frozen build (exploratory, not evidence)

Frozen by research on 2026-12-10, before any send.

- **Owner's words** (relayed verbatim by the PM, PM session, Thu Dec 10): "Yes, run T1b", with the cap "$120" (engineering share, inside the 800).
- **Basis:**
  - design: t1-report.md, Follow-up (2d3384181);
  - design check: rulings-2026-12-10.md §4b (886e186f3);
  - backlog item: chore/r8-living-backlog 3401c7d67.
- **Label:** "MIDI lane exploratory study T1b, engineering share; not evidence".

## 1. Question

Does raising the bench's validator tool loop from 6 to 12 iterations remove the binding limit seen in T1 (5 of 60 cells at `tool.loop_limit`) without lowering acceptance or raising the cost per accepted plan by more than a quarter?

## 2. Binary, wrapper and share

- **Binary.** The frozen 3190b5597 bin-root (manifest cddd8b152), re-hashed 46/46 before each line.
- **Wrapper.** mw5.2, sha256 recorded below before the first send. It accepts:
  - `--arms claude-tools` only;
  - `--tool-iterations` exactly 6 or 12;
  - `--seeds` exactly 4 or 5;
  - `--effort` exactly medium, or high on lines L5-L6 only;
  - `--repairs` exactly 1, `--prompts` exactly 30, `--a4` exactly no;
  - `--share` exactly engineering.

  It refuses anything else with exit 97.
- **Bench default.** `--tool-iterations` defaults to 6 (real_validation.cpp:2262), and the valid range is 1..32 (comparative_benchmark.cpp:421).

## 3. Lines, in this order

Every line: `bench --provider claude --model claude-opus-5-5 --share engineering --cap C --timeout 600 --repo W --arms claude-tools --prompts 30 --repairs 1 --a4 no --effort E --seeds s --tool-iterations k --checkpoint <fresh> --keep-copy <T1b>/songs --out <T1b>/L<n>`

| Line | Effort | Seed | Iterations |
|---|---|---|---|
| L1 | medium | 4 | 6 |
| L2 | medium | 4 | 12 |
| L3 | medium | 5 | 12 |
| L4 | medium | 5 | 6 |
| L5 | high | 4 | 6 |
| L6 | high | 4 | 12 |

- The order is fixed and alternates by seed half, so neither limit always runs first.
- Cell order within a line is the binary's own.
- Frozen MIDI batches may run between lines, never inside a line. One paid run at a time.

## 4. Spending

- **Study cap: 120.00 USD** charged to the engineering share over L1-L6, measured from the share's spent value before L1.
- **Per-line cap.** C = S + min(W, 120.00 - study spend so far), where S is the share's spent value read just before the line and W is that line's `--dry-run yes` worst case. Both are logged.
- **Stopping at the cap.** A line stopped by its cap ends the study: the remaining lines are not run, and the cut is reported.
- **Other rules.** The standing per-line credit gate and the automatic key-switch rule apply as on every paid line. The 6.00 USD per-cell tail alarm stays.

## 5. Unit, outcome and estimand

- **Pair.** (prompt, seed, effort) with a cell in both the @6 line and the @12 line: 60 medium pairs (L1-L4) and 30 high pairs (L5-L6).
- **Accepted** means the bench cell's `status == "ok"` (A1 of midi-lane-studies-protocol.md). The integer `accepted` field is a refinement count and is not used.
- **Primary estimand (medium).** The paired difference in acceptance, @12 minus @6, over complete medium pairs, with a 90% two-sided paired Newcombe hybrid score interval (Newcombe 1998, method 10).
- **High replicate.** The same estimand over the 30 high pairs. It is reported beside the primary one and is not a decision rule (see 6).
- **Secondary outcomes:**
  - `tool.loop_limit` cells per line;
  - requests, repairs and tool calls per cell;
  - USD per accepted cell per limit (charged USD of the limit's lines / its accepted cells);
  - the failure codes of failed cells, by count.

## 6. Decision rules (medium pairs; frozen)

- **(a) Limit no longer binding:** at most 3 of the 60 medium @12 cells end in `tool.loop_limit`. If fewer than 60 ran, the threshold is 5% of those run.
- **(b) Not worse:** the @12 minus @6 point estimate is >= 0 and the 90% lower bound is > -0.05.
- **(c) Cost:** USD per accepted plan at 12 is <= 1.25 x that at 6, over the medium lines.
- **All three hold:** "12 supports a default change". If the high replicate's point estimate is < 0, the report adds: "not supported at high effort", and the default stays 6.
- **(a) fails:** "12 still binding".
- **(a) holds and (b) or (c) fails:** "no gain per USD shown at 12".
- **The 9 rule.** 9 is not run in T1b. If 12 fails only (c), the report says "12 not cost-effective; 9 untested". A default of 9 would need its own frozen study.

## 7. Exclusions and stops

- **Provider-refused cells.** Pairs with a provider-refused cell are excluded from the primary analysis and listed. A sensitivity analysis counts the refused cell as not accepted.
- **Return codes.** Any rc other than 0 stops the study, except a pre-ruled key-switch cause or a cap stop under 4. Nothing is resent. A resume on the same checkpoint follows the standing key rule.
- **Cut study.** If the study is cut, the complete pairs are analysed and the cut is reported with the number of pairs per effort.
- **Time stop.** Sat 2026-12-12 22:30 EST: no line starts after it.

## 8. Records and analysis

- **Kept outputs.** cells.jsonl, result.json, checkpoint and kept plans per line in MidiGenesis-out under midi/T1b/, with sha256.
- **Analysis.** Research analyses process fields only: arm, prompt, seed, status, error, repairs, requests, tool_calls and usd. The interval is computed by research's script, as in T1.

## 9. Before the first send

- mw5.2 sha256: (filled in by research from the lead's message, by amendment below).
- The lead's deviation entry with the owner's words.
- The dry-run W of L1, logged.

## 10. Amendments

**B1 (2026-12-10, research, before any T1b send): wrapper pinned.**

- **mw5.2.sh** sha256 fa944a6c8f01447047db954daed743351083b6c2f6e8706c728be8c7d9f7ce09 (C:/GIT/MidiGenesis-tmp).
- **Research read its T1b path:**
  - arms exactly claude-tools; repairs 1; prompts 30; a4 no; engineering share only;
  - the line key (iterations:seed:effort) must be one of the six lines of section 3. This also enforces high only on L5-L6;
  - the order is enforced through t1b-state.txt, and repeating the current line is allowed only as a resume;
  - every `--cap` <= S0 + 120.00, where S0 is the engineering spent at the first T1b send. This is the study cap of section 4, bounded inside v5's min(S + W, 400).
- **No-send tests.** 12 refusal cases, all rc 97 (mw5.2-tests.txt sha256 98f710f8608597f72e86f5a1bbf7d7efc6eae71eb188ed0303845684cac59ef2).
- **High replicate on seed 4**, as in section 3.

**B2 (2026-12-10, research, before any T1b send): tail alarms.**

- **Wording corrected.** Section 4's "6.00 USD per-cell tail alarm" was imprecise. T1 used a 1.00 USD per-cell watcher that only logs. 6.00 is the MIDI per-song alarm.
- **Rule for T1b:**
  - (1) T1's 1.00 USD per-cell watcher stays, log only, listed in the line summary.
  - (2) A cell charged above 6.00 USD does not stop its line, so nothing is cut mid-line. It does pause the study after that line: the next line starts only after research reviews the alarm cell's process fields and writes GO. This is an added pause between lines, ruled before any send. It is not a stop: the line's cells count as run.
- **Driver t1brun.sh e1d632de…7111.** Its cap rule, cap stop, other-rc stop and 22:30 stop match sections 4 and 7. Before L1 it needs two fixes:
  - the line label must read "T1b", not "T1";
  - the header must cite this protocol (amendment B2), not T1's A2 seed-half wording.
