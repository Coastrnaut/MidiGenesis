# T-CRIT evidence 001: truncated role answers (register item 56) and the `response.tool_input` label

Static reading only, at origin/main df11201c3. Nothing was built or run, no provider was contacted, no holdout path
was read. Research's join is `docs/lab/claude-code-arm/tcrit/truncation.md` on origin/research/paper (read only): 1,521
max_tokens results, 1,369 of them role answers; 318 of the 670 kept aisong songs contain at least one truncated role
answer; all 1,126 role runs recorded as `response.tool_input` in `tool_loop_failures` contain a truncated call
(truncation.md §4 "Recovery after a truncation", §7 items 2-3). The owner has decided nothing on either issue; the
drafts are in `../cluster-drafts/drafts-004.md` (DRAFT-T1, DRAFT-T2).

All paths below are at origin/main df11201c3.

## 1. Where a truncated tool call becomes `response.tool_input`

Trace for one role tool-loop turn that stops at max_tokens while writing a tool call:

1. **The adapter keeps the cut tool call.** The Claude adapter parses every `tool_use` block whose `input` is an object
   into `toolCalls` (src/qt/claude.cpp:110-114) and sets `stopReason` from `stop_reason` (:121). The response is
   then normalized (:302). `normalizeResponse` turns max_tokens into the typed `response.truncated` failure only when
   the answer has no text **and no tool calls** (src/ai/provider/resilience.cpp:155-159), so a turn that cut a tool
   call passes through as `ok` with `stopReason` MaxTokens and a partial `input` object.
2. **Isolation runs before anyone looks at the stop reason.** The outermost chain layer `ValidatingProvider`
   (src/qt/provider_factory.cpp:26-41) calls `isolateResponse` on every ok response (:32). For each tool call,
   `isolateResponse` denies with `response.tool_input` when the input is not an object (src/ai/provider/response_isolation.cpp:166),
   too large (:167), over the limits (:172) or **does not match the offered schema (:176-178)**. A partial input from
   a cut call is missing required fields, so it lands on :178. `isolateResponse` never reads `resp.stopReason`
   (:138-181). This is where the label is assigned.
3. **The stop reason is dropped.** The denied response is rebuilt with `failedResponse` (src/ai/provider/provider.cpp:204-211),
   which sets no stop reason; `ValidatingProvider` copies back only model, usage and request id
   (src/qt/provider_factory.cpp:34-37). `stop_reason: max_tokens` survives only in the wire log, which sits below
   this layer.
4. **The tool loop's own truncation branch is never reached.** `runToolLoop` returns at `!r.ok` with the failure as
   given (src/ai/provider/toolloop.cpp:111-113), before it reads the stop reason (:115-116). Its switch already has the
   right outcome for this case, `tool.truncated` "the reply was cut off ... tool calls are not run" (:134-136), but
   the isolation denial pre-empts it.
5. **The role records the code only.** `askProvider` turns the loop failure into the reason string
   `"tool loop failed: response.tool_input after N call(s)"` (src/orchestration/roles/role.cpp:444-446). The aisong
   runner of mg_real_run appends `"<role>: response.tool_input"` to `tool_loop_failures` (tests/tools/real_validation.cpp:4212,
   written at :4287). No stop reason, token count or "truncated" word is recorded.

The single-request (no tools) path already names truncation honestly: role.cpp:478
`"answer truncated at the token budget"`, and the structured path uses `structured.truncated`
(src/ai/provider/structured.cpp:372-373). Only the tool-call path mislabels it.

**Consumers of the label** (must change with a new code; historical records keep theirs):

| consumer | file:line | use |
|---|---|---|
| studio tool-safety probe classifier | src/cli/studio/studio_toolsafety_inject.cpp:221 | maps `response.tool_input` to class "schema" |
| propose-only probe | tests/r6/toolsafety/propose_only/propose_only_probe.cpp:100, propose-only.golden.json | accepts `tool.invalid_input` or `response.tool_input` |
| isolation unit tests | tests/unit/test_response_isolation.cpp:75-78, :114, :127, :131 | genuine malformed input; must keep `response.tool_input` |
| header contract | include/midigenesis/ai/response_isolation.h:11 | code list |
| operator guide | docs/lab/reference/guides/provider-operations.md:531 | code table |
| research analysis scripts | docs/lab/research-review-audit/agents-1210b/b27/t2_analysis.py:19; b31/test_paired_analysis.py:16 | count `response.tool_input` as a failure code |
| recorded fixtures | tests/r6/e34/fixtures/recorded/real/call-0002.json (`"code": "response.tool_input"`, :543 and others) | frozen recorded data: never rewritten |
| backlog note | docs/lab/engineering/backlog.md:107 | already reads 70 of 73 stage-2 endings as cut tool calls |

## 2. Where the role's part is filled offline without notice

Which roles truncated (truncation.md A1 by role): harmonic_analyst, rhythmic_analyst, mix_texture_reviewer,
music_theorist, transition_specialist, independent_critic (plus plan_composer, which always fails the song instead).
Their 400-token limit is set in `providerCommentary` (src/orchestration/specialists/specialist_util.cpp:144) and the
theorist's commentary request (src/orchestration/specialists/theorist.cpp:443).

Trace:

1. **The song's notes come from the offline compiler first.** mg_real_run aisong compiles the approved plan and sets
   `project.score = *compiled.composition` (tests/tools/real_validation.cpp:4176-4181) before any role runs. Roles add
   findings, commentary and proposals on top.
2. **Truncation is detected** at the isolation step (section 1, response_isolation.cpp:178) for tool turns, or at
   role.cpp:478 for single requests. Either way `askProvider` returns `ok=false` with a reason string
   (role.cpp:444-446 / :478).
3. **The offline fill.** Each role catches the failure and switches its provenance to offline:
   `prov.source = ProvenanceSource::Offline; prov.fallbackReason = why;` in specialist_util.cpp:160-164 (used by the
   rhythm, percussion, orchestration, bass, transition, critic and generation-specialist commentary), theorist.cpp:446-461,
   and independent_critic.cpp:192-215 (the critic's diff). What the role contributes to the score is then offline only:
   analyst findings are computed offline in any case (src/orchestration/coordinator.cpp:625-645), the theorist's
   chord proposal comes from the offline review (:646-655), the transition candidate is requested with
   `offline(ctx)` (:675), and a generation specialist's candidate is the offline native candidate or a seeded
   regeneration (src/orchestration/specialists/specialist_stage.cpp:401-431). Proposals made from this provenance are
   authored `offline_engine` (coordinator.cpp:312-318), and the song is still kept with rc 0
   (real_validation.cpp:4351-4356).
   Note for the record: in code, "filled offline" means the model's contribution for that role (commentary, critic
   diff, or the staged tool proposal that was cut) is discarded and the role's output is offline-engine output alone;
   the notes of the compiled plan were offline-generated from the start.
4. **What is logged.** Only the coordinator run log: `account` writes one `provider` line per role,
   `"<n> provider call(s), <t> output tokens; <label>"`, where the label of the first provenance with calls ends with
   `"; fallback: <reason>"` (coordinator.cpp:518-535; label at src/orchestration/roles/role.cpp:264-275;
   `provenanceToJson` has `fallback_reason` at :286). If that role's first provenance made no call, even this is absent.
5. **Why nothing is announced.**
   - mg_real_run reads the `provider` log lines only through `std::atoll(e.message)` to sum calls per role
     (real_validation.cpp:4268); the label and fallback reason are dropped. `result.json` gets `per_role_calls`,
     `tool_decisions` and `tool_loop_failures` (the bare code), and `plan.offline_fallback_used` is hard-set `false`
     (:4117) and covers the plan only. No song-level field says "partly offline".
   - The coordinator has an announcement pattern for budget exhaustion ("later roles run offline", coordinator.cpp:466-471)
     but none for a per-role fallback; the session status stays Completed.
   - The studio CLI announces only the plan-level fallback (`inv.warnings` "offline fallback (announced)",
     src/cli/studio/studio_song.cpp:500-505); there is no role-level counterpart.
   So the fallback is recorded only as a free-text suffix in an in-memory log line and in per-proposal authorship,
   neither of which reaches the person or the song record.

## 3. Proposed discriminating fixtures (named, not written)

Both drafts use one offline fixture: a scripted mock provider (never counted as a real model) that, for the
`harmonic_analyst` tool loop, returns `stop_reason: max_tokens` with one `tool_use` block whose input is a partial
object missing a required field, and `usage.output_tokens` equal to the request's `max_tokens` (400). A control mock
returns the same partial input with `stop_reason: tool_use` (genuinely malformed). Expected outcomes and the failing
variants are in drafts-004.md.

## 4. Block boundaries today (for the 11.7.77 boundary fixtures)

By reading at df11201c3, not observed:

- **Neither parser keeps framing.** The stream accumulator closes a block on `content_block_stop` and parses a
  tool input only then (src/ai/provider/stream.cpp:168-177). A `message_stop` with an open block is refused
  as `stream.protocol` (:195-196). A cut block is also closed with `content_block_stop` before `message_delta`, so in
  a max_tokens stream a closed block is not proof that it was complete. The non-streamed parser sees only the final `content` array and takes any
  object `input` (src/qt/claude.cpp:106-116). Neither parser can tell a closed block from a cut one, except by position
  (a block followed by another block was closed).
- **The boundary is lost before the tool loop.** Both parsers concatenate all text blocks into `r.text` and put tool
  calls in a separate vector (stream.cpp:211-214; claude.cpp:107-114). Block order, block index and framing do not
  reach `isolateResponse` or `runToolLoop`.
- **Today's outcome for the two cases.**
  - Case A (framed valid block, then cut text) passes isolation. `runToolLoop` then refuses the whole turn as
    `tool.truncated` and runs no tool (toolloop.cpp:134-136), and the role falls back offline (section 2). A usable,
    complete action is dropped.
  - Case B streamed: the cut partial JSON does not parse at `content_block_stop`, so the turn is refused as
    `stream.malformed` (stream.cpp:174-175), which is another label that hides truncation. Case B non-streamed (the
    API returns an object) passes isolation, because nothing there reads framing or the stop
    reason. It is then stopped by the same `tool.truncated` branch, so it is not executed today.
  - Case B with a prefix that fails the schema is the `response.tool_input` path of section 1.
- **Consequence for DRAFT-T2's dispatch policy.** Before the loop can apply the policy, `ToolCall` (or
  `StructuredResponse`) must carry a per-block `framed` flag and block index from both parsers. AC-7 (no partial
  execution) must keep holding once Case A is dispatched.
