# Research: FS-D (MG-1144)

Sources: spec.md; steer §6 FS-D; research/paper `docs/lab/research-review-audit/agents-1210b/b19-study400-design-v2.md`
§2.1, §2.2, §2.10; `b9-fullsong-route-handoff.md` R11-R12; code at this branch's base (`fsw` =
`src/orchestration/full_song_workflow.cpp`, `rv` = `tests/tools/real_validation.cpp`). No NEEDS CLARIFICATION remained
in Technical Context.

## R1 Where the per-draft call lives
- Decision: inside the existing window job lambda in `fsw:383-418`, as one local `checkDraft` lambda used by all arms.
- Rationale: today P and T already parse and call `ingestRoleResultJson` once per attempt there; making it the single
  call site keeps "one call, same inputs" structural (FR-001, FR-002) and leaves P/T requests unchanged.
- Alternatives: a validator in the harness (second route, rejected by steer §6); a GEN/MCP tool (rejected: "not a GEN tool").

## R2 Shared formatter and order
- Decision: `formatIngestIssueLines` in `result_ingestion.*` (mg_core), line text `<code> <path>: <message>` as today's
  tool (`rv:2172`), stable sort by code, path, message (byte order), then cut to 20.
- Rationale: one function for route, P+ and tool gives byte equality by construction (FR-003); keeping today's line
  text means the only default-visible change is the order of tool lines (FR-011 exception). A repo search found no
  recorded fixture holding `window_check_draft` output (tests/**/*.json, *.jsonl, *.txt).
- Alternatives: keep validator order (rejected in clarify: order would depend on validator internals); sort only in
  study mode (rejected: two orders would reintroduce the drift FS-D removes).

## R3 What the frozen hash covers
- Decision: SHA-256 over the formatter output for a fixed canonical issue set built into mg_core; the expected hex is a
  constant in the test; the run records the build's value and refuses a pinned mismatch with exit 7 (MG-1023 table) before any send.
- Rationale: a change to line text, order or cut changes the hash, which is what D1 must detect; it is independent of
  any model output, so it is stable across runs.
- Alternatives: hashing the source text of the function (brittle across compilers/formatting); hashing live run issue
  text (varies with drafts).

## R4 P+ request shape and the bound N
- Decision: P+ reuses the attempt's user turn; after a rejected draft it appends the assistant draft and one user turn
  with `kPlanFeedbackSentence` (b19 §2.2 verbatim) holding the lines; at most N requests per attempt, N from MG-1133.
  No extra "final answer" text: the Nth request is simply the last one (b19 "the last turn asks for the final answer"
  is met by the feedback sentence's "answer again"; adding a sentence would add a fourth constant to the C7 test).
- Rationale: keeps P+ identical to P on the first request of every attempt (C7) and to T on validator text.
- Alternatives: carrying the lines inside the repair turn (that changes the between-attempt text for every arm).

## R5 Counting drafts in T
- Decision: T yields one draft per attempt (tool-loop final text or MG-1101 final-turn text); `window_check_draft`
  calls are tool calls (spec clarification). The route's call after the loop is the counted call.
- Rationale: matches the clarification and avoids counting the tool's own validation twice.

## R6 Metric part switch
- Decision: `--check-draft-metric yes|no`, default yes; `no` removes the `family` property, the metric clause of the
  description and the metric/notes fields of the output.
- Rationale: b19 §2.10 "metric part off by a strict flag"; the schema change is deliberate so the tool offers nothing
  P+ lacks. MG-1145's census sees the `no` schema in study runs (its digests are computed on the study command line).
- Alternatives: leave schema, ignore `family` (rejected: the model would still be told about metrics).

## R7 Study-mode result fields
- Decision: one `fsd` block only in study mode (variant `plan_feedback` or a new option given).
- Rationale: FR-011 byte identity for default runs; the study protocol always passes `--issue-text-sha256`, so study
  runs always carry the block.

## R8 Test placement
- Decision: Qt test `fullsong.fsd_same_call_both_arms` over `mg_real_validation` (needs the CLI, mock adapter and the
  tool), plus core-only cases in `core.full_song_standalone`.
- Rationale: the tool and the options live in the harness; core cases protect the Qt-free loop on gate builds (B6).
