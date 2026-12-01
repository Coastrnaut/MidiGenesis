# Research: MG-575 AI composer guide

Facts come from the source tree and recorded evidence on main (2026-12-01), read-only. No external source is needed;
none is cited (the S960..S969 range stays unused by this feature).

## Inspected implementation

| Topic | Where (read-only) |
|---|---|
| Modes | `include/midigenesis/orchestration/guided_mode.h`, `collaborative_mode.h`, `autonomous_mode.h` |
| Run policy and controls | `orchestration/run_policy.h`, `session_controls.h`; GUI `src/gui/run_policy_panel.*`, `session_controls_bar.*` |
| Routing and role tools | `orchestration/routing.h`, `orchestration/role_tools.h`, `include/midigenesis/mcp/role_tools.h` |
| Task map | `orchestration/task_dag.h`, `session_service.h`, `progress_map.h` |
| Consent | `include/midigenesis/ai/consent_policy.h`, `include/midigenesis/qt/consent.h`, `qt/provider_factory.h` |
| Cost | `workspace/provider_budget.h`, `workspace/cost_token_view.h`, `ai/budget.h` |
| Saving and resume | `workspace/request_journal.h`, `durable_tool_loop.h`, `provider_pause.h`, `retry_policy.h`, `orchestration/resume_routing.h`, `offline_fallback.h`, `provider_handoff.h` |
| Existing guides | `docs/guides/provider-operations.md` (reference depth), `composer-session.md` (MG-221 legacy panel), `provider-privacy-notice.md` |
| Real runs | `.autonomy/evidence/MG-496/real-notes.md`, `MG-494/real-notes.md`, `MG-375/real-notes.md` |

## Decisions

1. **Placement.** Decision: `docs/guides/ai-composer.md`. Rationale: user guides live there and `docs_check.py` already
   checks links and removed-model terms in that folder. Alternative: `docs/round3/` (rejected: design notes, not user
   guides).
2. **Fact format.** Decision: a `## Source facts` Markdown table (Claim | File | Symbol | Test | Code). Rationale: human
   readable and machine checkable in one place. Alternative: a JSON sidecar (rejected: drifts from the prose).
3. **Test references.** Decision: a CTest name registered by `add_test(NAME x …)` or `mg_add_qtest(x …)` in any
   tracked `CMakeLists.txt` or `tests/*.cmake`, or `<file>::<function>` with the function name followed by `(` in
   that file. Rationale: both forms exist in the repository (core standalone checks are CTest names; QtTest slots are
   functions). Note: `threat_check.py` only reads `CMakeLists.txt`; this checker also reads `tests/*.cmake`, where
   most Round 3 tests are registered.
4. **Error codes.** Decision: a code is valid when it appears as a complete double-quoted string literal in `src/` or
   `include/` C++ files. Rationale: codes are string constants; prefix-composed codes are avoided in the table.
5. **Links and ADRs.** Decision: relative links must resolve to a file (anchors must match a heading slug in Markdown
   targets); "ADR 000N" resolves to `docs/architecture/adr/000N-*.md`, "ADR R3-000N" to `docs/round3/adr/000N-*.md`.
6. **Forbidden claims.** Decision: reuse the blanket phrase list of `provider_privacy_check.py` (imported by path at
   run time, so one list), allowed only on a line that attributes the words to a provider ("states", "says",
   quotation). Also forbid e-mail addresses, profile paths, key-shaped text and the words the repository wording
   policy excludes.
7. **Legacy versus durable composer.** Decision: describe both and say which needs a workspace project (spec
   clarification).
8. **Self-test.** Decision: in-memory mutations of the live guide text, each must produce a finding of its class; no
   temp files. Output `guide facts selftest: all N defects detected`.

## Real-run summary to use (from evidence, no quality claim)

- MG-496: one smoke per provider (Claude `claude-opus-5-5`, local `qwen/qwen3.8-27b`), plans validated, replay
  reproduced the MIDI; one fixed brief.
- MG-494: real crash-resume of a durable tool loop with both providers; nothing re-sent without the person's
  acknowledged retry; the propose path was not exercised by a real model.
- MG-375: reduced 7-window plan-only versus tool-use comparison; Claude made 0 tool calls, Qwen 13; deltas do not
  isolate a tool-use effect.
