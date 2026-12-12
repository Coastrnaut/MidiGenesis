# Cluster drafts 004 (E4): truncated role answers

2 MG feature drafts with 17 acceptance rows, made from research's truncation join and register item 56. No ids are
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
| DRAFT-T1 | Announce and record a role's offline fallback | 5 | 9 |
| DRAFT-T2 | Report a truncated tool call as truncation, not `response.tool_input` | 4 | 8 |

Revision 2 (steer.md 11.7.77 item 3, adopted in 11.7.79): T1 AC-7/AC-8, T2 AC-6..AC-8, the `boundary-mock` fixture
and a proposed dispatch policy for a framed tool block followed by cut-off commentary. 16 acceptance rows now.

Revision 3 (steer.md 11.7.88 E4): T1 AC-9, a missing role answer or missing passage is told apart from a successful
provider answer, with the `absent-mock` fixture. 17 acceptance rows now.

Revision 4 (steer.md 11.7.90 item 2): AC-9 gains case M3 (a normal stop where the request left a role out on purpose)
and the requested-rest sub-case M2r. M2 is the normal stop that is missing a requested passage. The AC-9 field table
gives the values for M1, M2, M2r, M3 and the successful answer. Still 17 acceptance rows (AC-9 is extended, not
split).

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
  `budget`, `no_answer`, `missing_passage`), `failure_code`, `stop_reason`, `output_tokens`, `max_tokens`, `calls`.
- Per role, `requested` (true | false, with `omission_source` when false), `answer_status` (`answered` | `partial` |
  `absent` | `not_requested`), `missing_passages` (the requested passages with no answer block) and `requested_rests`
  (passages the musician asked to be silent), on every role, including roles that answered (AC-9).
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
| AC-7 | A fallback is announced only when one occurred; incomplete commentary is its own field. | `boundary-mock` Case A (below) under DRAFT-T2's dispatch policy: the framed tool action is dispatched and staged, so no fallback record and no fallback warning. The role's record carries `commentary_complete: false` and `stop_reason: max_tokens`, and the report shows "commentary cut off" as a note, not as "offline fallback". | A fallback warning or `partial_offline` marking for Case A, or `commentary_complete` missing or `true`: the test fails. |
| AC-8 | Warnings belong to their own run; nothing carries over. | The same role (`harmonic_analyst`) runs in two runs of one song: run R1 with `trunc-mock` (fallback, reason `truncation`), run R2 with a normal answer. Reopen offline: one warning keyed `{run_id: R1, role: harmonic_analyst, reason: truncation}`; R2 shows no warning and `model_contribution: full`. Swap the order (R1 normal, R2 truncated): the warning names R2 only. Zero sends on reopen. | A warning keyed by role only, R2 shown as fallback because R1 was, R1's warning lost after R2, or a send on reopen: the test fails. |
| AC-9 | A request with no answer, a normal stop that leaves out a role on purpose, and a normal stop that is missing a requested passage get three different records, and none of them is recorded as a successful answer. A rest the musician asked for is not a missing passage. | `absent-mock` (scripted mock), four cases plus the successful role `rhythmic_analyst`: M1, the `harmonic_analyst` call gets no answer (zero content blocks, no `stop_reason`, `output_tokens` 0); M2, the `music_theorist` answer ends `end_turn` with bars 1-8 answered and no block for the requested bars 9-16; M2r, the `melody_writer` answer ends `end_turn` and has no notes in bars 13-16, which the brief asked to be a rest (`requested_rests: [bars 13-16]`); M3, the brief says "no percussion", so the request leaves out the `percussion` role (`requested: false`, `omission_source: brief`) and the answer ends `end_turn`. The field values for each case are in the AC-9 field table below. | A planted reporter that merges any two of M1, M2 and M3 fails the test. That covers: the same `answer_status` for any two of them; M3 recorded as `absent` or `partial`, or with a fallback record or a warning; M1 recorded as `not_requested` or as answered; M2 counted as complete because the call ended `end_turn`. The test also fails when M2r is listed in `missing_passages` or gets a warning, or when the record for M1, M2 or M3 has the same fields as the successful role's record. |

**AC-9 field table** (`absent-mock`; every field is checked, offline, with zero sends):

| field | successful (`rhythmic_analyst`) | M1 no answer | M2 missing passage | M2r requested rest | M3 role left out on purpose |
|---|---|---|---|---|---|
| `requested` | true | true | true | true | false (`omission_source: brief`) |
| `stop_reason` | `end_turn` | none | `end_turn` | `end_turn` | `end_turn` (whole request) |
| content blocks for the role | all requested passages | 0 | bars 1-8 only | all, bars 13-16 empty as asked | none, and none expected |
| `answer_status` | `answered` | `absent` | `partial` | `answered` | `not_requested` |
| `missing_passages` | [] | [all requested] | [bars 9-16] | [] | [] |
| `requested_rests` | [] | [] | [] | [bars 13-16] | [] |
| fallback record | none | reason `no_answer` | reason `missing_passage` | none | none |
| counted in `model_contribution` | yes, full | lost, so `partial_offline` | lost in part, so `partial_offline` | yes, full | not counted (no contribution was asked) |
| announced warning | none | yes | yes, naming bars 9-16 | none | none (the omission is shown once as "left out by the brief: percussion", not as a fallback) |

The song-level `model_contribution` with M1 or M2 present is `partial_offline`. In a run with only M2r, M3 and
successful roles, it is `full`.

**Fallback evidence versus notice (11.7.77 reasoning, adopted in 11.7.79 as a T-CRIT reporting rule).** The record
separates four facts: (1) evidence of fallback (the fallback record), (2) durable notice available to the musician (the
saved warning, AC-4/AC-5/AC-8), (3) lost role output (the discarded commentary, diff or cut proposal, named in the
record), (4) a measured event change (note-level difference against a run without the fallback). The record never
claims (4) from (1) or (3): a fallback record does not prove the notes came from a different source. AC-2's
`partial_offline` means "a role's model contribution was lost", not "notes were replaced".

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
| Codex falsification review | docs/lab/engineering/steer.md 11.7.77 item 3 (review/discovery, 18:03 EST), adopted 11.7.79 | Codex / lead |
| Codex E4 coverage note | docs/lab/engineering/steer.md 11.7.88 Next E4 (review/discovery, 19:02 EST) | Codex / engineering review lane |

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
| AC-6 | Case A: a framed, valid tool block followed by cut-off commentary follows the dispatch policy. | `boundary-mock` Case A, streamed and non-streamed: the tool block is dispatched once (one staged proposal), the response records `commentary_truncated` with `stop_reason: max_tokens`, the block index and `framed: true`; no failure code. | The block is refused as `response.tool_input`, refused as `response.truncated_tool_call`, or dispatched with no truncation recorded: the test fails. |
| AC-7 | Case B: a cut tool block whose prefix happens to validate is never executed. | `boundary-mock` Case B, streamed and non-streamed: `response.truncated_tool_call`, `framed: false`, zero handler calls, zero staged proposals. | The handler runs once, or a proposal is staged from the prefix: the test fails. |
| AC-8 | Malformed is never inferred from truncation. | The three fixtures `malformed-mock`, Case A and Case B give three different outcomes: `response.tool_input`, dispatched with `commentary_truncated`, and `response.truncated_tool_call`. Block boundary, stop reason and disposition are kept in the record for each. | Any truncated case (A or B) labelled `response.tool_input`, or the record missing the block boundary or stop reason: the test fails. |

**Boundary fixture** (11.7.77 item 3). `boundary-mock` has two cases, each scripted both as a stream (per-block
`content_block_start`/`stop` events) and as a non-streamed message, for the `harmonic_analyst` tool loop:
- **Case A:** block 0 is a `tool_use` for an offered propose tool with a complete input that validates against its
  schema, and in the stream a `content_block_stop` for it. Block 1 is a `text` block of commentary cut mid-sentence.
  `stop_reason: max_tokens`.
- **Case B:** block 0 is text. Block 1 is a `tool_use` cut mid-input; the input prefix closed at the last complete
  member happens to validate (all required fields present). It is the last block in both forms. In the stream it still
  gets a `content_block_stop` before `message_delta` (a cut block is closed too, and a `message_stop` with an open
  block is refused as `stream.protocol`, stream.cpp:195-196). `stop_reason: max_tokens`.
- **Case B-2 (control):** Case B scripted with no `content_block_stop`: refused as `stream.protocol` before isolation,
  zero handler calls.

**Proposed dispatch policy** (for the owner to accept or change). A tool block under `stop_reason` max_tokens is
dispatched only when all three hold:
1. **Framed:** a later content block started after it, in the stream or in the non-streamed reply. Its own
   `content_block_stop` is not proof under max_tokens, because a cut block is closed as well. The last block of a cut
   reply is never framed.
2. **Valid:** its input passes the full isolation checks against the offered schema.
3. **The cut is after it:** stop_reason is `tool_use`, or it is `max_tokens` with the cut falling in a later block.

When a block is dispatched under max_tokens, the response carries `commentary_truncated` (stop reason, block index,
output tokens): a recorded note, not a failure. Every other tool block under max_tokens gets
`response.truncated_tool_call` and is not run. Tools stay propose-only, so a dispatched block only stages a proposal
that the person still approves. No block is labelled malformed because of truncation.
Today (by reading, not observed) Case A is not run: toolloop.cpp:134-136 refuses every max_tokens turn as
`tool.truncated`. The text/tool block order is also lost before the loop sees the response
(stream.cpp:211-214, claude.cpp:107-114). So the policy needs a per-block `framed` flag and the block index carried in
`ToolCall`/`StructuredResponse` (tcrit-evidence-001.md §4).

**Consumers to update** (file:line at df11201c3):
- src/cli/studio/studio_toolsafety_inject.cpp:221 (maps `response.tool_input` to "schema").
- tests/r6/toolsafety/propose_only/propose_only_probe.cpp:100 and propose-only.golden.json.
- include/midigenesis/ai/response_isolation.h:11 (code list) and docs/lab/reference/guides/provider-operations.md:531 (code table).
- src/ai/provider/resilience.cpp:100 (`adviseFailure`: add the advice for the new code).
- tests/tools/real_validation.cpp:4212 (`tool_loop_failures`: add the stop reason).
- src/ai/provider/stream.cpp:174-175 (a cut tool block in a max_tokens stream gets the truncation code, not `stream.malformed`; AC-7 streamed). The ordering of `stop_reason` after `content_block_stop` means this is decided at `message_stop`, not at the block.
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
| Codex falsification review | docs/lab/engineering/steer.md 11.7.77 item 3 (review/discovery, 18:03 EST), adopted 11.7.79 | Codex / lead |
