# REV-16: pipeline diagram with units at each boundary, and the acceptance flow table

Research, 2026-12-09 (EST). Closes the last REV-16 items in [rev18-reconciliation.md](rev18-reconciliation.md):
row REV-16 (architecture figure and flow table) and row 5.3-a (one pipeline diagram with units per boundary).
The request is [../research-review.md](../research-review.md) Section 5.3: one diagram from brief to final state, and
at each boundary the accepted input, the output, the error semantics, and whether the result holds by construction,
was measured, or is a hypothesis.

This file edits nothing else. `manuscript.md` is not changed; the proposed insertion is in section 5. Nothing was
built, run or committed. Code was read with `git show` and `git grep` only.

## 1. What already exists and what this adds

- Manuscript Figure 1 (end of Section 3.1) maps product stages to the experiments that touch them. It names
  no units.
- Manuscript Table 2 (Section 3.9, before Table 3) follows one proposed edit from brief to committed revision. It
  stops at the commit; export and metrics are out of its scope.
- Both came from [rev16-new-text.md](rev16-new-text.md) blocks (b) and (c), placed by
  [rev16-finish-log.md](rev16-finish-log.md).

What was still open is the view asked for in 5.3: the whole chain to the evidence record, with the unit that crosses
each boundary. Sections 2 and 3 give it. Section 4 lists the open points.

**Code pin.** Every `file:line` below is at the pinned commit `f30c9b8d` (the build the manuscript describes,
Section 3), read with `git show f30c9b8d:<path>`. Many of these files changed later on main (for example
`src/mgl/compiler.cpp`, `src/midi/smf.cpp`, `src/workspace/*`), so line numbers at HEAD differ. Harness lines
are at the version that ran (corrected 2026-12-09, section 6): `x8_run.py` at `f35e7e9c5`, the version whose CRLF
sha256 equals the manifest hash `d666df97...` (`docs/lab/paper/exp/x8-results.json:2930`); later commits
(`1dd8a5a2c`, `d2ffc2471`, `4fdf5fee3`, `7dbbb02ed`) changed the prompts path, song keeping and log renaming, not the
measures as far as read. `x567_run.py` is at `5a8cd45f0` (its LF sha256 equals the `artifact-manifest.json` line 26
hash; `4278ffabe` later added song keeping). `x4_run.py` and `common.py` have one commit each, so any revision gives
the same lines.

**Two kinds of unit.** A *data unit* is what crosses a boundary (a brief, MGL text, a composition in ticks, SMF
bytes). A *counting unit* is what a statistic counts (a brief, an X8 cell, an X4 case). Manuscript Section 4.4 sets
the brief as the unit, with seeds nested within it. Seeds, repair turns, notes and tracks are not independent samples.

## 2. Pipeline diagram

```mermaid
flowchart TD
    B["1. Brief / prompt<br/>PlanBrief + PlanDraft<br/>plan_editing.h:45-69"]
    B -- "offline only: prompt string" --> O["Rule parser<br/>planWithFallback(nullptr) main.cpp:93<br/>-> compilePrompt -> ConstraintSet<br/>ai.cpp:287, 299-356; ai.h:84-97"]
    O -- "ConstraintSet; genre default progressive_trance<br/>ai.cpp:361" --> OP["Offline SongPlan<br/>planFromConstraints ai.cpp:360"]
    B -- "StructuredRequest: system text + one user turn<br/>planBriefText (tempo and metre always sent);<br/>maxTokens = caller's limit (studio: the provider's<br/>derived output limit, ai_connection.cpp:350-352);<br/>4096 only when none is given<br/>llm_song_plan.cpp:155-168; llm_song_plan.h:50" --> P["2. Provider<br/>ModelProvider::send<br/>provider.h:122-130"]
    P -- "StructuredResponse: text, stopReason,<br/>token usage, failure<br/>provider.h:104-117" --> X["3. Plan or MGL<br/>extractMgl, at most 64 KiB<br/>llm_song_plan.cpp:186-230"]
    P -- "failure or refusal or truncation<br/>llm_song_plan.cpp:344-356" --> F["provider_failed<br/>never repaired or resent"]
    X -- "MGL text (UTF-8)" --> V{"4. Validation<br/>checkPlan: load + preview<br/>editor.h:77-85; llm_song_plan.cpp:231-264"}
    V -- "reasons: code + line:col<br/>turn 1 only" --> R["Repair turn<br/>kMaxLlmPlanRepairTurns = 1<br/>llm_song_plan.cpp:363-375"]
    R --> P
    V -- "rejected after repair" --> RF["refused<br/>llm_song_plan.cpp:376-380"]
    V -- "accepted: mgl::Document + PlanDraft<br/>ast.h:238-254" --> E["5. Engines<br/>mgl::compile(doc, seed)<br/>compiler.h:30-63"]
    OP --> E
    E -- "compile errors: exit 4/5/6<br/>exit_codes.cpp:8-16" --> CE["compile error"]
    E -- "Composition: tracks of notes<br/>start, duration in ticks (480 PPQ),<br/>pitch 0..127, velocity 1..127" --> S["6. Score<br/>Composition score.h:18-131<br/>workspace commit service.h:75-104, 217-221"]
    S -- "commit refused:<br/>ws.service.stale / locked<br/>exit 7 ws_cli.cpp:34, 976" --> WR["refused commit"]
    S -- "Composition" --> M["7. MIDI export<br/>compositionToSmf + writeSmf<br/>smf.h:27-60; mgl_cli.cpp:289"]
    M -- "SMF bytes, format 1,<br/>division 480 PPQ" --> A["8. Metrics<br/>computeMetrics / analyze<br/>analysis.h:29-39; main.cpp:185-200"]
    S -- "Composition (.mgproj)" --> A
    S -. "decompile -> MGL text<br/>same-pitch overlaps dropped<br/>decompiler.cpp:44, 382" .-> X
    A -- "per metric: value 0..1,<br/>confidence, unknown flag" --> ER["9. Evidence record<br/>jsonl rows + sha256 manifest<br/>x8_run.py at f35e7e9c5: 83-113, 166-170;<br/>artifact-manifest.json"]
    M -- "sha256 of .mid" --> ER
    X -- "sha256 of plan" --> ER
```

Plain reading: a brief becomes one request; the provider answers with text; the MGL plan is cut from the text and
validated; one repair turn, then refusal; the accepted plan and a seed compile to a composition in ticks; the
composition is committed (studio) or written straight to a file (command line); MIDI export writes SMF bytes; the
analyzer reads the project and writes metric values; the harness records hashes and rows in the evidence record. The
offline path (left) skips the provider and the validator. The dotted edge is the X5 and X8 roundtrip.

## 3. Acceptance flow table

Status: **construction** (holds by the code's design; a repository test may exist), **measured** (an experiment
counted it), **hypothesis** (not tested). Evidence paths under `out/` are gitignored and are cited only by their hash
in a committed manifest; this file does not open them.

| # | Stage (code) | Input unit | Output unit | Failure classes | Counting unit in the evidence | Status | Evidence file |
|---|---|---|---|---|---|---|---|
| 1 | Brief. Studio: `PlanBrief`, `PlanDraft` (`include/midigenesis/orchestration/plan_editing.h:45-69`), rendered by `planBriefText` (`src/orchestration/plan_editing.cpp:427`). Offline CLI: `ai::planWithFallback` with no provider (`src/cli/main.cpp:93`), which parses with `compilePrompt` (`src/ai/ai.cpp:287, 299-356`) | Prose prompt; optional fields: genre, mood, key (text, at most 64 bytes, `plan_editing.h:35`), target seconds, instruments, constraints, sections (`plan_editing.h:45-54`); always sent: tempo in integer BPM (default 120) and metre as numerator/denominator (default 4/4) (`plan_editing.h:48-49`; `planBriefText` writes both lines every time, `plan_editing.cpp:438-439`), so a brief with no stated tempo still sends "Tempo: 120 BPM" and "Metre: 4/4" | Studio: one request text. Offline: `ConstraintSet` with optional genre, tempo, key, metre, duration (`include/midigenesis/ai/ai.h:84-97`) | Unrecognised genre: default preset `progressive_trance`, no notice (`ai.cpp:361`). Tempo conflicts kept as flags, not refused (`ai.cpp:347-354`) | Brief (24 briefs x seeds 1-3 in X2) | measured (X2, offline parser only); prose fidelity of the studio path is a hypothesis | `docs/lab/paper/artifact-manifest.json` line 56 (`x12_results.json` sha256); X2 in `docs/lab/paper/experiments.md` line 303 |
| 2 | Provider. `llmPlanRequest` (`src/orchestration/llm_song_plan.cpp:155-168`); write-ahead request event before any send (`llm_song_plan.cpp:280-317`); `ModelProvider::send` (`include/midigenesis/ai/provider.h:122-130`) | `StructuredRequest`: model id, system text, user turns, max tokens (`provider.h:58-65`; default 4096 when the caller passes 0, `llm_song_plan.h:50`, `llm_song_plan.cpp:159`; the studio passes the provider's derived output limit, `src/gui/ai_connection.cpp:350-352`) | `StructuredResponse`: text, stop reason, token usage with a `reported` flag, provider identity, failure (`provider.h:72-81, 104-117`) | 21 failure kinds, among them offline, consent required, spend limit, rate limited, timeout, malformed response, refusal, context exhausted (`provider.h:83-88`). Refusal and truncation (max tokens, pause, context) end as `provider_failed`; none is repaired or resent (`llm_song_plan.cpp:344-356`) | Request (SHA-256 digest of the canonical request, `llm_song_plan.cpp:170-184`) | construction (tested-repo); no experiment here calls a model (manuscript Section 1) | None for X1-X8. The X8 per-cell raw record is lost (deviation 23; manuscript Section 5.8); RC1: [../round6/experiments-r6.md](../round6/experiments-r6.md), read only |
| 3 | Plan or MGL. `extractMgl` (`llm_song_plan.cpp:186-213`) inside `checkLlmPlanReply` (`llm_song_plan.cpp:215-265`) | Reply text (bytes, at most 64 KiB, `llm_song_plan.h:46`; `llm_song_plan.cpp:217-220`) | MGL text: first fenced block that starts with `MGL`, else from the first `MGL ` line (`llm_song_plan.cpp:186-213`) | `plan.llm.too_large`, `plan.llm.empty`, `plan.llm.no_mgl` (`llm_song_plan.cpp:217-229`) | Plan (one per X8 cell; 229 cells, 183 with a plan) | construction | `docs/lab/paper/exp/x8-results.json` (plan sha256 per cell, e.g. lines 2767-2901); `x8_run.py:89-95` (at `f35e7e9c5`) checks each plan's sha256 against the recorded one |
| 4 | Validation. `mgl::checkPlan` = load + preview compile (`include/midigenesis/mgl/editor.h:77-85`); then `validatePlanDraft` (`llm_song_plan.cpp:246-261`); one repair turn (`llm_song_plan.cpp:363-375`; `kMaxLlmPlanRepairTurns = 1`, `llm_song_plan.h:49`) | MGL text | Accepted: `mgl::Document` (`include/midigenesis/mgl/ast.h:238-254`) and a `PlanDraft`. Rejected: up to 20 reasons, each a code, a `line:col` or field, and a message of at most 300 bytes (`llm_song_plan.h:47-48, 63-68`; `llm_song_plan.cpp:232-236`) | Diagnostic classes by code prefix: parse (`mgl.lex`, `mgl.parse`, `mgl.schema`, `mgl.migrate`, `mgl.tx.schema`, `mgl.decompile.midi`) exit 4 (`exit_codes.cpp:10-11`); generation (`mgl.compile.engine_failed`, `mgl.compile.invalid_score`, `mgl.compile.too_large`) exit 6, which can arrive here through the preview compile and trigger the repair turn (`checkPlan` = load + preview compile, `llm_song_plan.cpp:231`); validation (all other codes, e.g. unknown names, ranges) exit 5 (`src/mgl/exit_codes.cpp:8-16`; `include/midigenesis/mgl/exit_codes.h:12`). Fallback reason `mgl.invalid` when the check fails with no error diagnostic (`llm_song_plan.cpp:237-240`). `plan.llm.no_sections` (`llm_song_plan.cpp:242-245`). After the repair turn: `refused` (`llm_song_plan.cpp:376-380`). The repair request carries codes and locations, not the rejected plan (`llm_song_plan.cpp:161-165`). An accepted plan's TEMPO and METER replace the brief's (`llm_song_plan.cpp:249-256`) | X8 cell (arm x prompt x seed) | construction for the checks; the X8 acceptance counts are measured on an earlier harness that allowed two repair turns (manuscript Section 5.8) | `docs/lab/paper/exp/x8-results.json`; `x8_run.py:96` at `f35e7e9c5` (re-validation at the pin) |
| 5 | Engines. `mgl::compile(doc, options)` (`include/midigenesis/mgl/compiler.h:55-63`), seed in `CompileOptions` (`compiler.h:30-35`); CLI `mgl compile` (`src/cli/mgl_cli.cpp:267-288`) | `mgl::Document` plus a 64-bit seed (`compiler.h:31`; CLI range 0..2^64-1, `mgl_cli.cpp:271-274`); optional base composition whose locks are kept (`compiler.h:33`) | `CompileResult`: composition (set only when no error), all diagnostics, a source map from note ids to plan paths (`compiler.h:40-61`) | Generation class, exit 6: `mgl.compile.engine_failed`, `mgl.compile.invalid_score`, `mgl.compile.too_large` (more than 1,000,000 notes, `compiler.h:26-28`) (`exit_codes.cpp:13-14`). Constructs that validate but change no notes are not an error | Compile run (X1: 72 generation and 60 MGL repeat pairs; X8: 183 plans, two runs each) | measured (X1, X8 byte identity on one build); "same plan and seed give identical output" is stated as a design property (`compiler.h:5-6`) | `artifact-manifest.json` (X1 outputs); `x8-results.json` (`identical_bytes`, written by `x8_run.py:108-113` at `f35e7e9c5`) |
| 6 | Score. `Composition` (`include/midigenesis/core/score.h:112-131`); studio commit `WorkspaceService::commit` (`include/midigenesis/workspace/service.h:217-221`) | `Composition`: tracks of `Note` with start and duration in `Tick` (int64, `include/midigenesis/core/time.h:13`), pitch 0..127, velocity 1..127 (`score.h:18-29`); time map at 480 PPQ by default (`score.h:115`). Commit input: `ChangeRequest` = branch, base token, whole proposed revision envelope, kind, reason (`service.h:75-87`) | Commit: `CommitResult` = revision id, sequence, token, event (`service.h:98-104`). CLI path: a `.mgproj` file (`mgl_cli.cpp:294-299`) | `ws.service.stale`, `ws.service.locked`, `ws.service.not_permitted`, `ws.service.read_only`, `ws.service.noop` and others (`service.h:217-220`); the workspace CLI maps refusals to exit 7 (`src/cli_ws/ws_cli.cpp:34, 976`) | Edit case (X4: 320 cases in 8 workspaces); the X1-X8 compile path writes files and does not commit | construction (tested-repo); X4 measured stale, locked and invalid edits from one command-line principal | `artifact-manifest.json` line 64 (`x4_results.json` sha256); X4 harness `docs/lab/paper/exp/x4_run.py:211-222` |
| 7 | MIDI export. `compositionToSmf` + `writeSmf` (`include/midigenesis/midi/smf.h:43, 60`), called by `mgl compile --out` (`mgl_cli.cpp:289`) | `Composition` | Standard MIDI File bytes: format 1, division 480 PPQ (`smf.h:27-31`); export version 2 by default at the pin, version 1 kept for historical files (`smf.h:52-61`) | No error class for musical loss. Same-pitch overlaps are rewritten in V2 (`smf.h:54-57`) and kept overlapped in V1. Plan fields with no MIDI event type are not written (manuscript Section 3.8). I/O failure: exit 3 (`mgl_cli.cpp:290-293`). On re-import, the decompiler drops same-pitch overlaps with warning `mgl.decompile.overlap` (`src/mgl/decompiler.cpp:44, 382`) | File (X5: 24 projects, 57,529 generated note events; X8: 183 files) | measured (X5, X8 roundtrip; X8 hashes were recorded at export version 1 on an earlier build, manuscript Section 5.8) | `artifact-manifest.json` line 58 (`x567_results.json`); `x8-results.json` (`midi_sha256_a`, `midi_sha256_b`) |
| 8 | Metrics. `computeMetrics` (`include/midigenesis/analysis/analysis.h:39`) through CLI `analyze` (`src/cli/main.cpp:185-200`); full registry `computeAllMetrics` (`include/midigenesis/analysis/metric_registry.h:52-63`) | `Composition` loaded from a project or MIDI file (`main.cpp:187`) | Per metric: id, value normalised 0..1, confidence 0..1, `unknown` flag, explanation (`analysis.h:29-36`); registry values also carry raw value and units (`metric_registry.h:52-60`). Composite: score over known metrics, coverage, excluded ids (`analysis.h:66-73`; `main.cpp:194-197`) | Unknown values (insufficient material) are flagged and never scored as zero (`analysis.h:34`; harness keeps them as null, `exp/x567_run.py:44` at `5a8cd45f0`). Load failure: exit 3 or 4 (`main.cpp:188`). The CLI reports the baseline catalogue only, not the full registry (`main.cpp:189`) | Metric x perturbation (X6); candidate set (X7) | construction for the arithmetic; validity per metric is a hypothesis until tested (X6, X7 measured behaviour only) | `artifact-manifest.json` line 58 (`x567_results.json`); `exp/x567_run.py:33-44` at `5a8cd45f0` |
| 9 | Evidence record. Harness rows and manifest (`docs/lab/paper/exp/x8_run.py:83-113, 131, 166-170`, all `x8_run.py` lines in this row at `f35e7e9c5`); hashing (`exp/common.py:17`); canonical events (`exp/common.py:60`) | Command records (argv, exit code, stdout, stderr; `x8_run.py:35-50`), files produced above | JSON lines per cell or case; a manifest with sha256 of binaries, scripts and inputs, command count and nonzero exits (`x8_run.py:166-170`); the committed `artifact-manifest.json` names the source SHA, executables, environment, inputs, scripts and outputs (lines 1-78) | Binary hash mismatch against the pinned hashes (`x8_run.py:22-23, 62-65`); plan hash mismatch (`x8_run.py:95`); timeout after 600 s recorded, not retried (`x8_run.py:41-44`); lost raw record (deviation 23) | Row per cell or case | measured (the record exists and is hashed); it is a same-team record, not an independent reproduction | `docs/lab/paper/artifact-manifest.json`; `docs/lab/paper/exp/x8-results.json`, `x8-results.md`; `docs/lab/paper/experiments.md` |

## 4. Open items

1. **"diagnostic P019" in the manuscript (Section 3.2 and Table 2, row 3; lines 291 and 385 when read).** At the pin, `P019` is not a diagnostic code: it does
   not occur in `src/` or `include/` (`git grep -n P019 f30c9b8d -- src include` finds nothing). It is a prompt id in
   the tuning set (`docs/benchmarks/round2-comparative-tuning.json:4127` at the pin) and in X8
   (`docs/lab/paper/exp/x8-results.json:2152`). The engine-precondition failure would surface as a generation-class
   code such as `mgl.compile.engine_failed` (`src/mgl/exit_codes.cpp:13`), but which code that X8 cell carried is
   not recorded in a committed file. Proposed wording for both places: "(one X8 cell, prompt P019)" if research
   confirms the cell, else drop the parenthesis. Not changed here.
2. **Two figures that overlap.** Figure 1 (product stage to experiment) and the figure proposed below (units per
   boundary) cover the same chain. The proposal keeps both, because 5.3 asks for units and Figure 1 has none, and
   places the new one in Section 4 (Method), not Section 3. If the owner's doc cut (G5) prefers one figure, the
   units can move into Figure 1's left column instead.
3. **RC1 build.** The units and failure classes above are read at the pin `f30c9b8d`. The RC1 runs use the candidate
   build and the `mg_evidence` evidence path, which came later. Whether every boundary unit is the same on that build
   was not checked here. Section 6 of the manuscript stays a slot until the runs end.
4. **Export version.** At the pin `mgl compile` writes export version 2 by default (`smf.h:59-60`,
   `mgl_cli.cpp:289`), while the X8 hashes were recorded at version 1 on an earlier build (manuscript Section 5.8). The
   table states both; any new run should name its export version in the evidence record.
5. **Mermaid in the manuscript.** Figure 1 is plain text in a `text` block because of the drift-test constraints
   (no line starting with `#` inside a figure). The insertion below is therefore plain text too. The Mermaid block in
   section 2 stays in this audit file.

## 5. Proposed manuscript insertion

**Where.** Manuscript Section 4.4 "Units and statistics", after the paragraph that ends "Technical report Section
5.1 gives the full rules." and before the heading `### 4.5 Deviations`. It becomes **Figure 2**. No table is added,
so Tables 1-11 keep their numbers. Anchors are quoted text, not line numbers.

**Exact text to insert:**

---

**Figure 2.** Units at each boundary of the pipeline at the pinned build. Each arrow names the unit that crosses it
and what happens on failure. The bracket gives the counting unit our statistics use.

```text
 Brief: prose; optional genre, mood, key, target seconds, instruments,  [brief; seeds nested]
   constraints, sections; tempo (integer BPM, default 120) and metre
   (default 4/4) are always sent
   |  one request: system text and one user turn, with the provider's
   |  output token limit (4,096 if none is set)
   v
 Provider (Claude API or local Qwen)
   |  reply text, stop reason, token usage (or "not reported")
   |  fail: provider failure, refusal or truncation -> stopped; never repaired or resent
   v
 MGL plan text, cut from the reply (at most 64 KiB)                      [X8 cell: arm x prompt x seed]
   |  fail: empty, too large or no MGL -> reasons
   v
 Validator: syntax, names, parameter ranges, preview compile
   |  fail: reasons (code and line:col; an engine failure in the preview
   |  compile counts too) -> one repair turn -> refused
   |  the plan's TEMPO and METER replace the brief's
   v
 Engines compile plan + 64-bit seed
   |  composition: notes with start and duration in ticks (480 per quarter),
   |  pitch 0-127, velocity 1-127
   |  fail: engine failure, invalid score, more than 1,000,000 notes
   v
 Score (song workspace)                                                  [X4 edit case]
   |  commit: whole replacement score + base revision
   |  fail: stale base, locked item, not permitted -> refused (exit code 7)
   v
 MIDI export: Standard MIDI File, format 1, 480 ticks per quarter        [file; X5 note event]
   |  no failure class for musical loss: plan fields not written,
   |  same-pitch overlaps rewritten or dropped on decompile (counted warning)
   v
 Metrics: value 0-1, confidence, "unknown" flag (never scored as zero)   [metric x perturbation]
   v
 Evidence record: rows per cell or case, sha256 of binaries, scripts, inputs, plans and MIDI files
```

*Caption.* The offline path replaces the provider and the validator with a rule parser that falls back to a default
genre without notice (Section 5.2). Command-line runs in X1-X3 and X5-X8 write the composition to a file and do
not commit it; only X4 exercises the commit step. Units, limits and failure classes are those of the code at the
pinned commit; Section 3 gives the status of each stage. Seeds, repair turns, notes and tracks are not independent
samples (Section 4.4).

---

## 6. Correction note (2026-12-09, red team rev-tonight-redteam.md M1, M2, M3, m8)

Every code claim below was re-read with `git show f30c9b8d:<path>` (product) or `git show <rev>:<path>` (harness).
Old text, as committed at fd0438a9a and before:

- **M1.** Diagram edge B->P said "maxTokens 4096"; Figure 2 said "at most 4,096 output tokens". 4096 is only the
  planner's fallback when the caller passes 0 (`llm_song_plan.cpp:159`, `llm_song_plan.h:50`; `src/gui/ai_song_flow.h:45`
  "0 = the planner's default (4096)"). The studio passes the derived provider limit:
  `c.maxTokens = std::max(1, providerSettings().limits.maxOutputTokens)` (`src/gui/ai_connection.cpp:352`, comment
  350-351). Now: diagram edge, row 2 input and Figure 2 "with the provider's output token limit (4,096 if none is set)".
- **M2.** Row 1 said "optional fields: genre, mood, key ..., tempo in integer BPM, metre as numerator/denominator,
  target seconds"; Figure 2 said "Brief: prose, plus optional genre, key, tempo (integer BPM), metre". `PlanBrief` has
  `tempoBpm = 120` and metre 4/4 (`plan_editing.h:48-49`) and `planBriefText` always writes the Tempo and Metre lines
  (`plan_editing.cpp:438-439`); only empty text fields, a zero target duration and empty lists are skipped. Now:
  tempo and metre are listed as always sent, with their defaults.
- **M3.** Section 1 said "Harness lines (`docs/lab/paper/exp/*.py`) are at the research/paper HEAD `a0c1cff24`; those
  scripts did not change after the runs." False: `x8_run.py` changed after its run at 1dd8a5a2c, d2ffc2471, 4fdf5fee3
  and 7dbbb02ed, and `x567_run.py` at 4278ffabe. The x8 manifest hash `d666df97...` (x8-results.json:2930) equals the
  CRLF bytes of `x8_run.py` at f35e7e9c5 (checked: `git show f35e7e9c5:docs/lab/paper/exp/x8_run.py`, LF to CRLF,
  sha256); the a0c1cff24 CRLF bytes hash to `fa102184...`. The `x567_run.py` hash in artifact-manifest.json line 26
  (`4d8286a4...`) equals its LF bytes at 5a8cd45f0. Re-cited lines (old at a0c1cff24 -> new):
  `x8_run.py` 87-123 -> 83-113 (diagram; row 9), 181-185 -> 166-170 (diagram; row 9 twice), 93-99 -> 89-95 (row 3),
  100 -> 96 (row 4), 116-123 -> 108-113 (row 5), 145 -> 131, 39-54 -> 35-50, 26-27, 66 -> 22-23, 62-65, 99 -> 95,
  45-47 -> 41-44 (row 9); `x567_run.py` 48 -> 44 and 37-48 -> 33-44 at 5a8cd45f0 (row 8). `x4_run.py` (one commit,
  dae20ac60) and `common.py` (one commit, 1420d236b) are unchanged and keep their line numbers.
- **m8.** Row 1 and the diagram said the offline CLI calls `compilePrompt` "called with no provider (`src/cli/main.cpp:93`)".
  main.cpp:93 calls `ai::planWithFallback(nullptr, ...)`, which parses with `compilePrompt` (`ai.cpp:287`). Figure 2's
  validator line said "syntax, names, parameter ranges" and its failure line "reasons (code and line:col)"; `checkPlan`
  is load + preview compile (`llm_song_plan.cpp:231`), so generation-class codes can arrive at validation. Now "preview
  compile" is named. Row 4's parse class lacked `mgl.tx.schema` and `mgl.decompile.midi` (`exit_codes.cpp:10-11`) and
  the generation class, and the rejected-plan classes lacked the fallback reason `mgl.invalid` (`llm_song_plan.cpp:237-240`);
  all are added.
