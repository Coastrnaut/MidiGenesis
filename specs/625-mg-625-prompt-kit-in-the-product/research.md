# Research: MG-625 Prompt kit in the product

Sources: docs/lab/prompt-kit/ K1-K7 and README gap table; docs/lab/engineering-plan.md EP-23; docs/lab/p1/RESULTS.md
F-P1-3, F-P1-4; register rows S1101, S1106, S1109, S1110, S1126 (docs/round5/research/song-craft-register.md). No new
sources were needed (S1290-S1299 left unused).

## R1 Prompt versioning
- Decision: catalogue entries `{id, version, purpose, labSource, text}`, hash = SHA-256 hex of the UTF-8 text; tests pin
  every hash. Old versions are kept (v1 = MG-593 / MG-? product text) so recorded requests stay explainable and the A/B
  has a control arm.
- Alternatives: text files under resources (needs I/O in core; rejected), hash of request only (does not identify the
  prompt).

## R2 Enforcement of kit rules
- Decision: model replies with MG-619 lint errors are refused (repair turn); `plan.kit.*` findings are advisories unless
  `PlanPromptOptions::enforceKit`. Rationale: lint errors are deterministic compile failures (MG-619 contract); kit
  rules are craft choices whose effect the A/B must show (S1110: intrinsic self-correction does not help, external
  feedback does, S1109 — the lint report is that external feedback).
- Alternatives: enforce kit by default (breaks MG-593 mock tests and refuses valid short plans before evidence).

## R3 Repair wording
- Decision: K4 wording: "Your plan was rejected. Each line gives the check, where, what was found and what is required"
  then `code | where | message | required: hint`; then the lint report as formatted lines (`formatLintFinding`), at most
  20 findings, plus counts and skipped rules. Lines rather than raw JSON keep tokens low (Qwen 8k context, K4 budget).
  The structured JSON stays available via `lintReportJson` for tools.

## R4 Local reasoning control
- Decision: `StructuredRequest::reasoning` in {"", "off", "low", "medium", "high"}; local body: low/medium/high ->
  `reasoning_effort`; off -> `chat_template_kwargs: {enable_thinking: false}`. Plan default `low`.
- Rationale: F-P1-3 (94% reasoning, 4-14 min per plan); S1126 documents per-request `enable_thinking` and
  `reasoning_effort` levels low/medium/(x)high; `reasoning_effort` is the OpenAI chat-completions field, the one an
  OpenAI-compatible server is most likely to accept; `low` keeps some reasoning for plan quality where `off` might lose
  it. Limitation: whether LM Studio forwards either field is unverified (S1126 limits); a server that ignores them
  behaves as before. MG-375 found a `/no_think` system suffix ineffective, so no prompt suffix is used.
- Alternatives: endpoint-level setting (affects every role, not only planning); `/no_think` suffix (measured not to work).

## R5 Melody chords per beat
- Decision: `MelodyChordSlot{bar, beat, symbol, pitchClasses}`; strong beats = beat 1, and beat 3 in 4-beat bars (same
  rule as MG-614 guard facts). Provider hooks below 0.9 strong-beat chord tones are dropped when chords are given (K5).

## R6 Critic diff
- Decision: contract `mg.critic.mgl_diff/1` (K6 shape): base_revision, changes[0..3] {op replace|add|remove, statement
  "KEYWORD NAME" with keyword TRACK|THEME|HARMONY|SECTION, new (absent for remove, starts with the statement key),
  evidence [fact ids], expected}. Facts come from offline findings (F1..Fn, all flagged). Checked, never applied.

## R7 A/B protocol
- Decision: the 6 briefs of the lab test protocol, arms `plan v1` vs `plan v2` per provider (Claude, local Qwen), seeds
  1-3, metrics from K4 guards (compile errors, gate pass, lint errors/warnings, kit advisories, bass present, REGISTER
  coverage, section lengths, register collisions, repair turns, tokens, reasoning tokens, wall time). Blocked on an
  owner cap; the offline dry run uses scripted replies only.
