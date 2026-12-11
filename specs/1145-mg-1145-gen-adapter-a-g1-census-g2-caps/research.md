# Research: GEN adapter a, G1 census and G2 caps

All decisions are reversible lead defaults (autonomous run, CLAUDE.md "never stop a run to ask").

## R1 Where the caps are checked today

- Decision: keep the existing in-memory checks in `runToolLoop` (toolloop.cpp:38-60) and `validateRoleToolSets`, and
  add one check on the serialized body (`ai::checkGenRequest`) used by both the census and the GEN request gate.
- Rationale: research condition 1 (b85 §6.3) asks for the counts on the request as really sent; the in-memory list can
  differ from the body (projection, output schema, harness tools added later in the chain). One function for census
  and run means a census PASS implies the run's requests pass.
- Alternatives: count in the Claude adapter (rejected: adapter is shared by every route, byte-identity risk); count
  only in the census (rejected: a run could still drift from the census).

## R2 Exact bytes for the projected-schema digest

- Decision: serialize with `qt::buildMessagesBody` (the adapter's own body builder), parse the body, and hash
  `QJsonDocument(tool["input_schema"]).toJson(Compact)`. The test asserts that these bytes occur verbatim in the body.
- Rationale: Qt's compact writer is deterministic and sorts object keys, so a parsed-and-rewritten sub-object equals
  its bytes in the body; this meets FR-002 without a hand-written extractor.
- Alternatives: hash `ToolDefinition::inputSchema` via mg::Json (rejected: not the wire bytes); substring scanning
  (rejected: fragile).

## R3 Handler digest

- Decision: sha256 of `source\thandlerEntry\tbehaviourVersion\n`; registry and core song tools use `ToolSpec::version`
  as the behaviour version; harness tools declare a constant beside the handler. The study binary sha256 is in the
  census header only (clarification 2).
- Rationale: stable across unrelated rebuilds; changes when a tool's entry or declared behaviour changes. Replay
  (MG-1147 G5) tests that behaviour actually matches the declared version.
- Alternatives: hash of compiled code (not portable, changes on every rebuild).

## R4 Stage and role enumeration

- Decision: the census builds, for each role of the T arm and each window-loop step that sends a request with tools
  (`draft`, `repair`, `critique` as the fullsong window loop names them), the request on a fixed census window
  (offline reference, first window) with MG-1133's fixed subset; prompt text is fixed fixture text and is never
  written to the census (only counts and digests).
- Rationale: tools depend on role and stage, not on prompt content; a fixed window keeps reruns byte-equal.

## R5 Result-byte bound

- Decision: opt-in `ToolLoopOptions::resultBoundBytes` (0 = off); the GEN route sets it from `--tool-result-bytes`
  (default 16384, 1024..65536, other values exit 2). Over-bound -> `is_error` tool_result
  `gen.result_too_large: <size> bytes > bound <B>`; the loop continues (clarification 4).
- Rationale: today's `maxResultChars` clips silently ("..."), which research forbids for the study; opt-in keeps
  every other route byte-identical.

## R6 Turn bound and request-byte bound

- Decision: `GenRequestGate` counts requests per attempt (`beginAttempt()` resets) and refuses request N + 1 with
  `gen.turn_bound`, N = MG-1133 `--tool-turns` (the MG-1101 final turn counts inside N). The request-byte bound is
  MG-1127's value and code, checked in the same call on the serialized body length.
- Rationale: a second, independent bound on the wire protects against loop configuration drift; no new byte bound
  mechanism (spec assumption).

## R7 Quiet windows and protected roots

- Decision (lead decision 2026-12-10, reversible; one convention shared with MG-1152 research R4/R5): the census and
  GEN mock runs refuse to start (exit 7, nothing written, message on stderr) while the machine-wide marker file
  `.claude/worktrees/build-tokens/quiet-window` exists in the main checkout (found as the parent of
  `git rev-parse --git-common-dir`; `gen.quiet_window`), or when `--out` or the running executable resolves under a
  protected root (`gen.protected_path`). Protected roots are the absolute paths listed one per line in the marker file
  or in the sibling `protected-roots.txt`. `MG_QUIET_WINDOW` (non-empty = active) and `MG_PROTECTED_ROOTS`
  (`;`-separated, replaces the list) are test overrides only; the operational rule in steer §3 still applies.
- Rationale: a file is machine-wide, while environment variables do not carry across agent shells; the build-token
  folder is already the shared coordination point (`gate.lock`); tests still plant the overrides, and no code reads
  the frozen bin-root itself.
- Alternatives: environment variables set by lane wrappers (rejected by the lead: not machine-wide); a schedule table
  of windows (drifts from the real runs).

## R8 Exit codes

- Decision (lead decision 2026-12-10, reversible): the MG-1023 table. 0 census written and all limits met; 5 census
  written with a failed condition (cap exceeded, a study tool not offerable, name collision); 7 refused before start
  (quiet window, protected path; nothing written) and a cap refusal that stops a run before its first send; 2 usage
  (unknown option, bad value, key or share option given); 3 io; 1 only for an internal error.
- Rationale: one exit table across the Round 8 commands; fail and refusal stay distinguishable by code.
- Alternatives: real_validation's older 0/2/3 meaning (ready/usage/blocked), rejected by the lead decision.
