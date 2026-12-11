# Cluster drafts 004 (E4): truncated role answers

2 MG feature drafts with 11 acceptance rows, made from research's truncation join and register item 56. No ids are
allocated and there are no ledger edits. The owner has decided nothing on either item. The code trace for both is in
`../tcrit/tcrit-evidence-001.md` (origin/main df11201c3). drafts-004-index.tsv has one line per source and draft.

Every acceptance row runs offline with a scripted mock provider (mocks never count as real models), on dev or
synthetic fixtures, with no provider contact and no holdout. Each row has one passing fixture and one failing fixture;
the failing fixture is a planted wrong behaviour the test must reject.

**Shared fixture.** `trunc-mock`: a scripted mock that answers the `harmonic_analyst` tool loop with
`stop_reason: max_tokens`, one `tool_use` block whose input is a partial object missing a required field, and
`usage.output_tokens` = the request's `max_tokens` (400). `malformed-mock`: the same partial input with
`stop_reason: tool_use` (genuinely malformed, not truncated). Every other role answers normally.

| draft | title | sources | AC rows |
|---|---|---|---|
| DRAFT-T1 | Announce and record a role's offline fallback | 3 | 6 |
| DRAFT-T2 | Report a truncated tool call as truncation, not `response.tool_input` | 3 | 5 |

## DRAFT-T1: Announce and record a role's offline fallback

**Problem.** When a role's answer is cut at the token limit, the role drops the model's contribution and its output is
offline-engine output alone (specialist_util.cpp:160-164, theorist.cpp:459-462, independent_critic.cpp:210-215). The
fact is kept only as a `"; fallback: <reason>"` suffix in an in-memory run-log line (coordinator.cpp:518-535), which
mg_real_run discards (real_validation.cpp:4268), and the song is kept with rc 0. 318 of 670 kept aisong songs contain
such a role (truncation.md §4). This conflicts with CLAUDE.md "the offline fallback is always announced (never
silent)".

**Musician action.** After an AI song, see which roles' parts fell back to the offline engines and why, before
accepting the song as model-written.

**Preconditions.** An AI song session with a provider enabled; at least one role's provider answer is not used.

**Artifact.**
- Per role, a fallback record: `role`, `reason` (`truncation`, `refusal`, `invalid_answer`, `provider_failure`,
  `budget`), `failure_code`, `stop_reason`, `output_tokens`, `max_tokens`, `calls`.
- A song-level `model_contribution`: `full` | `partial_offline` | `offline`, with the list of fallback roles.
- The same facts in the coordinator's structured session record, in `result.json` of mg_real_run aisong
  (`generation.role_fallbacks`, `final.model_contribution`), in `studio song --json` and its text report as an
  announced warning ("offline fallback (announced): harmonic_analyst, truncation at 400 tokens"), and in the studio's
  AI song panel.

**Scope.** Record and announce only; no change to what a role does after a failure, no automatic resend (CLAUDE.md:
no automatic resend of uncertain requests), no change to the 400-token limit (that is backlog.md:107). Out of scope:
relabelling the failure code (DRAFT-T2; T1 uses T2's code when present and the stop reason otherwise).

**Acceptance rows.**

| AC | check | passing fixture | failing fixture (test must reject) |
|---|---|---|---|
| AC-1 | A truncated role answer produces one fallback record with all fields. | `trunc-mock`: one record `{role: harmonic_analyst, reason: truncation, stop_reason: max_tokens, output_tokens: 400, max_tokens: 400, calls: 1}`. | A record with `reason` empty or `stop_reason` missing, or no record at all: the test fails. |
| AC-2 | The song record is marked partly offline. | `trunc-mock`: `final.model_contribution` = `partial_offline`, roles = [`harmonic_analyst`]. | `model_contribution` = `full` while a fallback record exists: the test fails. |
| AC-3 | No fallback means no marking. | Every role answers normally: zero fallback records, `model_contribution` = `full`, no warning. | A planted spurious record or warning on a clean run: the test fails. |
| AC-4 | The CLI announces it. | `studio song --json` on `trunc-mock`: `warnings` contains one "offline fallback (announced)" entry naming the role and "truncation"; the text report prints it. | The JSON carries the record but `warnings` is empty, or the text report omits it: the test fails. |
| AC-5 | The announcement survives reopen and comes from the saved record. | Reopen the session offline: the same fallback records and warning are shown; the mock counts zero sends on reopen. | Records lost after reopen, or a send on reopen: the test fails. |
| AC-6 | The record is accurate per role, not per session. | `trunc-mock` truncates `harmonic_analyst` and `music_theorist` answers with an ordinary refusal: two records with reasons `truncation` and `refusal`; `rhythmic_analyst` has none. | Both records with the same reason, or a record on `rhythmic_analyst`: the test fails. |

**Evidence consumers.** mg_evidence and the experiment scripts that read `result.json` gain the two new fields;
records written before the fix have neither and stay as they are (no rewrite of frozen records). Research's per-line
"truncated role answers" process field (register item 56) can then be read from the record instead of joined from wire
logs.

**Amendment target.** None: new item. Related: backlog.md:107 (role limit from the budget), MG-834 (proposal
authorship, coordinator.cpp:312-318), MG-585 (announced offline fallback, plan level only).

**Sources.**

| source | path:lines | reader |
|---|---|---|
| truncation join | origin/research/paper docs/lab/claude-code-arm/tcrit/truncation.md §4 "Recovery after a truncation", §7 item 2 | research (read-only agent) |
| register item 56 | docs/lab/research-review-audit/rc1-disclosure-register.md:1451-1462 | research |
| code trace | docs/lab/engineering/idea-inventory/tcrit/tcrit-evidence-001.md §2 | engineering review lane |

## DRAFT-T2: Report a truncated tool call as truncation, not `response.tool_input`

**Problem.** A tool call cut at max_tokens has a partial input that fails the offered schema, so `isolateResponse`
denies it as `response.tool_input` (response_isolation.cpp:176-178) without reading the stop reason; the rebuilt
failure drops the stop reason (provider_factory.cpp:34-37, provider.cpp:204-211), and the tool loop's own
`tool.truncated` branch (toolloop.cpp:134-136) is never reached because it returns at `!r.ok` first (:111-113). All
1,126 role runs labelled `response.tool_input` are truncations (truncation.md §4), and three bench cells say the same
(§2).

**Musician action.** When a role or bench answer fails, see the real cause ("cut off at the output limit") and the
remedy (raise the limit), not "tool arguments do not match the schema".

**Preconditions.** A provider response with at least one tool call and `stop_reason` max_tokens (or the context-window
stop).

**Artifact.** A distinct code `response.truncated_tool_call` (kind LimitExceeded, like `response.truncated`) carrying
`stop_reason` and `stop_reason_raw` (`max_tokens`), output tokens and the limit, with failure advice "Answer cut off"
(as resilience.cpp:100-105 does for `response.truncated`). The check runs before the schema check in
`isolateResponse`, or `normalizeResponse` handles a truncated turn with tool calls; failed responses keep the stop
reason. `response.tool_input` stays for genuinely malformed input.

**Scope.** The code, its advice, keeping the stop reason on denied responses, and updating the consumers below. A cut
tool call is still never run (no partial execution). Out of scope: the offline-fallback announcement (DRAFT-T1).

**Acceptance rows.**

| AC | check | passing fixture | failing fixture (test must reject) |
|---|---|---|---|
| AC-1 | A truncated tool call gets the truncation code. | `trunc-mock`: failure code `response.truncated_tool_call`, `stop_reason` max_tokens, tool not run. | The same fixture labelled `response.tool_input`: the test fails. |
| AC-2 | Genuinely malformed input keeps `response.tool_input`. | `malformed-mock` (stop `tool_use`): `response.tool_input`; the existing tests/unit/test_response_isolation.cpp cases (:75-78, :114, :127, :131) unchanged. | `malformed-mock` labelled as truncation: the test fails. |
| AC-3 | The stop reason survives the chain. | Through `ValidatingProvider` and `runToolLoop`, the role's reason and `tool_loop_failures` entry carry `max_tokens` and the output-token count. | A denied response with an empty `stop_reason`: the test fails. |
| AC-4 | Nothing from a cut call runs. | `trunc-mock` with a valid-looking partial input that happens to satisfy the schema: still `response.truncated_tool_call`, zero tool executions. | The handler is called once: the test fails. |
| AC-5 | Consumers classify the new code. | studio_toolsafety_inject.cpp classifies `response.truncated_tool_call` as "truncation" (not "schema"); the propose-only probe and its golden accept it only for the truncation fixture. | The classifier maps it to "schema" or to an unknown class: the test fails. |

**Consumers to update** (file:line at df11201c3):
- src/cli/studio/studio_toolsafety_inject.cpp:221 (maps `response.tool_input` to "schema").
- tests/r6/toolsafety/propose_only/propose_only_probe.cpp:100 and propose-only.golden.json.
- include/midigenesis/ai/response_isolation.h:11 (code list) and docs/lab/reference/guides/provider-operations.md:531 (code table).
- src/ai/provider/resilience.cpp:100 (`adviseFailure`: add the advice for the new code).
- tests/tools/real_validation.cpp:4212 (`tool_loop_failures`: add the stop reason).
- Research-owned readers, to be told by message, not edited by engineering:
  docs/lab/research-review-audit/agents-1210b/b27/t2_analysis.py:19 and b31/test_paired_analysis.py:16 count
  `response.tool_input` as a failure code; they must count both codes for new records.

**Historical records keep their old label.** Recorded fixtures (tests/r6/e34/fixtures/recorded/real/call-0002.json),
the MidiGenesis-out run records and every frozen evidence record keep `response.tool_input`; nothing is rewritten.
Readers treat `response.tool_input` with `stop_reason` max_tokens in the wire log as a truncation, per truncation.md.

**Amendment target.** MG-489 (pass, provider response isolation: adds one code to its list). Related: MG-178
(`response.truncated`, empty answers only), backlog.md:107.

**Sources.**

| source | path:lines | reader |
|---|---|---|
| truncation join | origin/research/paper docs/lab/claude-code-arm/tcrit/truncation.md §2, §4, §7 item 3 | research (read-only agent) |
| backlog note | docs/lab/engineering/backlog.md:107 | lead code read 2026-12-09 |
| code trace | docs/lab/engineering/idea-inventory/tcrit/tcrit-evidence-001.md §1 | engineering review lane |
