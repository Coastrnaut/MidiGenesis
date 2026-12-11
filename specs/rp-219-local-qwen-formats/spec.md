# Feature Specification: Local Qwen and formats (RP-219)

**Feature Directory**: `specs/rp-219-local-qwen-formats`
**Created**: 2026-12-10
**Status**: Draft
**Input**: Research ledger RP-219 (P3; bound 2026-12-10 from `C:/GIT/MidiGenesis-tmp/alloc-research.md`, owner 18:05 EST
"Draft and bind tonight"). steer.md 844e3741f §8 "Research order after T6 ($0)" item 10 "local Qwen and formats".
Origin rows: N4 (local Qwen matched DEV arm, row 35) and rows 60 + 62 (IDEA-23 constrained envelope; MGL vs ABC vs
JSON format), merged by research into "one local-Qwen RP with two pre-declared contrasts: one set of briefs and seeds,
one report" (`docs/lab/research-review-audit/steer12-6-research-input.md` §1; steer.md 93335f23b rows 35, 60-62).
Acceptance: "Format list committed (sha) before the run; one log per format; local only".

## Context

MidiGenesis can ask a local model (Qwen in LM Studio on the same machine) to write a song plan. RC1 had no Qwen arm.
This feature asks two questions about the local model only: can it write admissible plans at all under the product's
settings (N4 feasibility), and does the requested output format (the product's MGL, ABC notation or a JSON event list)
or a constrained output envelope change how often its output is admissible? The model runs on the local machine over
loopback only, on released binaries with no build. No provider is paid and nothing leaves the machine.

This feature fixes the format list, the briefs, the seeds and the analysis plan now, outcome blind; the run is later.

## Clarifications

### Session 2026-12-10

Autonomous run: each question resolved with the recommended default (reversible research decision).

- Q: What is the "constrained envelope" of row 60 (IDEA-23)? → A: The local server's schema-constrained structured
  output (a fixed JSON wrapper whose one string field carries the same MGL payload) against the ordinary free-text
  response; same model, prompts, seeds and MGL payload (steer.md 3294afcef IDEA-23: "constrained vs ordinary
  envelope"). It tests syntax reliability, not the musical representation.
- Q: Which prompts and seeds? → A: The DEV prompts and seeds (steer IDEA-23 "original DEV prompts/seeds"): 12 prompts
  from the DEV tuning set, named by id in the protocol before the run, 2 seeds each (11, 12), 1 call per cell; never
  holdout, E63 held-out phrasings, the R6-141 held-out part or the 400 USD study briefs. If the lead cannot name 12
  DEV prompt ids, research writes 12 new briefs and commits them with the protocol.
- Q: How many cells? → A: Four: MGL ordinary (the N4 feasibility cell, product settings), MGL constrained, ABC
  ordinary, JSON ordinary; 12 prompts x 2 seeds = 24 calls per cell, 96 in all.
- Q: How are ABC and JSON outputs checked? → A: Only through a native, independent converter into the same note
  representation (steer row 62 "native independent converters ... no unsupported converter claim"). If the released
  binaries have none for a format, that format's cells are `not_run (no released converter)`.
- Q: Which outcomes are recorded? → A: Per call: syntax (admitted / rejected with stage), actual notes (count of
  realised notes > 0), refusal, output tokens, wall time; plus truncated / timeout / no_output.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Format list, briefs, seeds and analysis plan fixed before any run (Priority: P1)

**Why this priority**: the acceptance needs the format list committed (sha) before the run, written blind.

**Independent Test**: The protocol file lists the formats with their admission rule, the cells of the two contrasts,
the briefs and seeds, the logs to keep, the outcome definitions and the analysis; it holds no run value.

**Acceptance Scenarios**:

1. **Given** rows 60 and 62, **When** the protocol is written, **Then** it declares exactly two contrasts (format;
   envelope) on one set of briefs and seeds, and one report.
2. **Given** each format, **Then** the protocol names its admission rule and the released converter or checker that applies
   it, or states that the format's cells are `not_run (no released converter)`.
3. **Given** the protocol file, **Then** it contains no number from any run.

### User Story 2 - Run locally on released binaries (Priority: P2)

**Why this priority**: needs T6 and released binaries.

**Independent Test**: one log per format exists, each naming the binary sha256, the local model id and server, the
settings, the brief, the seed and the outcome; the report gives per-cell counts and the two contrasts as declared.

**Acceptance Scenarios**:

1. **Given** the released binaries and a running loopback model, **When** a cell runs, **Then** its request goes only
   to the loopback address, and the log records it.
2. **Given** the local model is not reachable, **Then** the cell is `not_run (local model unavailable)`; no remote
   provider is tried.
3. **Given** a format without a released converter, **Then** its cells are `not_run (no released converter)` and the format
   contrast is reported only over the formats that ran, said plainly.

### Edge Cases

- The server ignores the seed: recorded per call ("seed honoured: yes / no / unknown"); replicates still count.
- The model id or quantisation differs from the protocol's: the run stops and is reported as a deviation, never mixed.
- A call times out or is cut by the output limit: outcome `truncated` or `timeout`, counted, never retried.
- Thinking or reasoning output: the setting is fixed in the protocol and recorded per call.
- The local server does not offer schema-constrained output: cell Q2 is `not_run (no structured output)`.
- Matching with T1's cells (N4): only if the bench options match exactly; otherwise no comparison is made.
- Prompts: DEV prompts only (or new briefs if the lead cannot name 12); never the 400 USD study briefs, E63 held-out
  phrasings or the held-out part of the R6-141 set.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The protocol MUST be in `docs/lab/research-review-audit/after-t6/rp-219-local-qwen-formats.md`, with the
  format list, contrasts, cells, briefs, seeds, settings, logs, outcome definitions, analysis and report shell.
- **FR-002**: The protocol MUST be committed by the research lead and its sha recorded in the report header before the
  first call; an edit after that is a new dated version, and cells already run stay under the old one.
- **FR-003**: Calls MUST go to the local loopback model only, on released (bin-root) binaries with no build; 0 USD; no
  remote fallback.
- **FR-004**: There MUST be one log per format (MGL, ABC, JSON), plus one for the envelope cell, each line naming
  binary sha256, model id, server, settings, brief id, seed, replicate, outcome and time EST.
- **FR-005**: Each output MUST receive exactly one outcome: `admitted`, `rejected (stage)`, `refused`, `truncated`,
  `timeout`, `no_output`, or the cell `not_run (reason)`; each log line also records realised note count, output
  tokens and wall time.
- **FR-010**: The cells MUST be the four of the Clarifications (MGL ordinary, MGL constrained, ABC ordinary, JSON
  ordinary), 12 prompts x 2 seeds (11, 12), 1 call each; prompt ids are fixed in the protocol before the run.
- **FR-006**: The two contrasts MUST be declared before the run with their cells and summary (admission proportion per
  cell with a 95% Wilson interval; paired differences by brief and seed), descriptive only; no significance claim.
- **FR-007**: Claims are limited to the admission of local Qwen outputs under the stated settings; no musical quality
  claim, no claim about other models and no pooling with RC1, T1 or paid runs.
- **FR-008**: Outcome blind until the run: no run folder, cells file, lane-log result field or rulings file is read;
  the holdout is pruned and never opened.
- **FR-011**: Out of scope: the row 63 paraphrase LLM arm, the R-12 offline half (both later in the steer12-6 §5
  item 11 order) and export formats (covered by E07).
- **FR-012**: Raw model outputs and logs MUST stay in the gitignored `out/` tree; only paths and sha256 values are
  committed; no credential or remote endpoint appears in any log.
- **FR-009**: Asks MUST go to `specs/rp-219-local-qwen-formats/handoff.md`.

### Key Entities

- **Format**: name, prompt instruction, admission rule, released converter (or none).
- **Cell**: format, envelope (on / off), brief, seed, replicate.
- **Call log line**: binary sha256, model id, server, settings, cell, seed honoured, outcome, time EST.

## Success Criteria *(mandatory)*

- **SC-001**: The protocol's commit sha is recorded before the first call (0 calls dated before it).
- **SC-002**: 3 format logs and 1 envelope log exist after the run; 100% of cells have exactly one outcome.
- **SC-003**: 0 calls to any non-loopback address; 0 USD.
- **SC-004**: 100% of reported contrasts are the two declared ones; 0 undeclared comparisons.

## Assumptions

- LM Studio serves the owner's model `qwen/qwen3.8-27b` on loopback; the lead or research operator starts it.
- The released binaries offer a local-provider command that takes a custom prompt; if not, the affected cells are not
  run and the gap goes to engineering through the handoff.
- Times EST. Exploratory, $0.
