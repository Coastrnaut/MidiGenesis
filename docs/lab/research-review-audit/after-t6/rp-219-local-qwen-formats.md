# RP-219: Local Qwen and formats (protocol, not run)

Written 2026-12-10 ~20:00 EST by a doc-only research agent, outcome blind (no run exists; no run folder, cells file,
lane-log result field or rulings file read). Spec: `specs/rp-219-local-qwen-formats/`.

- **Source**: steer.md 844e3741f §8 "Research order after T6 ($0)" item 10. Origin rows: N4 (row 35, local Qwen
  matched DEV arm) and rows 60 + 62 (IDEA-23 schema-constrained envelope; MGL vs ABC vs JSON), merged into one design
  with two pre-declared contrasts (`steer12-6-research-input.md` §1; steer.md 3294afcef IDEA-23 and row 62).
- **Status**: protocol, not run. Exploratory, $0.
- **Blockers**: T6; released (bin-root) binaries with a local-provider command that takes a custom prompt; the local
  model running; the 12 DEV prompt ids (or 12 new briefs) filled in before this file is committed.
- **Out of scope**: the row 63 paraphrase LLM arm and the R-12 offline half (later in the steer12-6 §5 item 11 order);
  export formats (E07).

## 1. Rules

- **Local only.** Every call goes to the LM Studio server on the loopback address. No remote provider, no fallback.
  A call that cannot reach it is `not_run (local model unavailable)`. Non-loopback calls: 0. USD: 0.
- **No build.** Released bin-root binaries only; their sha256 is recorded in the Report.
- **Settings** (fixed, recorded per call): model `qwen/qwen3.8-27b` at the quantisation the owner has installed
  (recorded at the first call; a later change stops the run as a deviation); temperature, thinking setting, output-token
  cap and timeout as the released product's local-provider defaults; no retries; 1 call per cell, prompt and seed.
- **Outcomes** (exactly one per call): `admitted`; `rejected (stage)`; `refused`; `truncated`; `timeout`;
  `no_output`. A cell that cannot run is `not_run (reason)`.
- **Log line fields**: binary sha256; model id; server address; settings; cell; prompt id; seed; seed honoured
  (yes / no / unknown); outcome; realised note count; output tokens; wall time; time EST.
- **Storage**: one log per cell, raw outputs and logs under the gitignored `out/` tree; only paths and sha256 values
  are committed. No credential or remote endpoint appears in a log.
- **Version rule**: this file is fixed by the research lead's commit (with the prompt ids filled in); its sha goes in
  the Report before the first call. An edit after that is a new dated version; calls already made stay under the old
  one.
- **Claims allowed**: "under the stated settings, local Qwen output in cell Qn was admitted in k of 24 calls" and the
  declared paired counts. Not allowed: musical quality, other models, significance, pooling with RC1, T1 or paid runs.

## 2. Formats

| Format | Prompt instruction | Admission rule | Released converter or checker |
|---|---|---|---|
| MGL | the product's plan prompt (unchanged) | parses, resolves names, ranges valid, compiles and realises > 0 notes | the released MGL check and realise path |
| ABC | the same brief, asking for ABC notation of the same parts | a native independent converter reads it into notes, > 0 notes | none known in the released binaries: cells `not_run (no released converter)` unless one ships |
| JSON | the same brief, asking for a JSON note list in the schema written below | a native independent converter reads it into notes, > 0 notes | none known: as ABC |

JSON note-list schema (fixed): an object with `tempo_bpm` (number), `meter` (string "n/d") and `tracks` (array of
`{name, channel, notes: [{pitch, start_beat, length_beats, velocity}]}`); pitch 0-127, velocity 1-127, start and
length in beats, length > 0.

## 3. Cells

| Cell | Format | Envelope | Calls |
|---|---|---|---|
| Q1 | MGL | ordinary text (product default; the N4 feasibility cell) | 12 prompts x seeds 11, 12 = 24 |
| Q2 | MGL | schema-constrained structured output: one JSON object whose single string field carries the MGL payload | 24 |
| Q3 | ABC | ordinary text | 24 |
| Q4 | JSON | ordinary text | 24 |

Q2 is `not_run (no structured output)` if the local server does not offer schema-constrained output.

## 4. Prompts and seeds

Seeds: 11 and 12. Prompts: 12 DEV prompt ids from the lead's DEV tuning list, filled in before the commit. If the lead
cannot name 12, research writes 12 new briefs here before the commit. Never: holdout content, E63 held-out phrasings,
the held-out part of the R6-141 set, or the 400 USD study briefs.

| Slot | Prompt id or brief |
|---|---|
| 1 | {id} |
| 2 | {id} |
| 3 | {id} |
| 4 | {id} |
| 5 | {id} |
| 6 | {id} |
| 7 | {id} |
| 8 | {id} |
| 9 | {id} |
| 10 | {id} |
| 11 | {id} |
| 12 | {id} |

## 5. Analysis (declared before the run; descriptive only)

- Per cell: admitted / calls run, with a 95% Wilson interval; the counts of every other outcome; median output tokens
  and wall time.
- **C-ENV** (row 60): Q2 vs Q1 on the same prompt and seed: the number of pairs admitted in Q2 and not Q1, and the
  number admitted in Q1 and not Q2.
- **C-FMT** (row 62): Q3 vs Q1 and Q4 vs Q1, paired the same way, only for formats whose cells ran; a format that did
  not run is named with its reason and no comparison is written for it.
- **N4 vs T1**: no comparison unless the bench options match T1's exactly; then one labelled descriptive side table,
  never pooled.
- No other comparison is reported.

## 6. Report (empty until the run)

- Protocol sha (research lead's commit of this file): {sha}
- Binary sha256: {sha}. Model id and quantisation: {model}. Server address: {loopback}
- Logs: Q1 {path} {sha} · Q2 {path} {sha} · Q3 {path} {sha} · Q4 {path} {sha}
- USD: {n} (must be 0). Non-loopback calls: {n} (must be 0).

| Cell | Calls run | Admitted | Wilson 95% | Rejected | Refused | Truncated | Timeout | No output | not_run reason |
|---|---|---|---|---|---|---|---|---|---|

| Contrast | Pairs | Admitted only in first | Admitted only in second |
|---|---|---|---|

Wording check: {date EST, checker, "every sentence within §1 Claims allowed" / removed sentences}.
