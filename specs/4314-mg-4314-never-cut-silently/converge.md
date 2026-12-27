# Converge MG-4314
Date: 2026-12-24 · Commit: fc642405e1 · Batch: batch-05 (outside converge, decision 446, dialogue A, A3; 5b)
Outcome: gaps
Reader: outside converge reader, batch 05

Paths are under `src/` unless named otherwise. Every test named below is registered with the label `tier_gate` (the
`governance.architecture*` tests also `tier_fast`) and Passed in `.autonomy/evidence/MG-1807/20261224T082002Z/test-product.log`;
none is in the gate's skip list.

Shared path of every route: the provider chain is built only in `qt/provider_factory.cpp`; it pushes the privacy layer without a condition
(`qt/provider_factory.cpp:460`), whose `send` measures after the replacement and refuses whole (`ai/consent/privacy.cpp:368-398`, `:437-441`)
with `textTooLongFailure` (`ai/consent/privacy.cpp:405-413`). `governance.architecture` keeps senders in the factory.

| ID | Entry-point caller (file:line chain) | Gate test (labels, result) | User-facing promise text (checked by) | Gap |
|----|----|----|----|----|
| FR-001 | every studio AI action and `midigenesis_ws` route → provider chain `qt/provider_factory.cpp:460` → `ai/consent/privacy.cpp:440` (refuse) or `:442` (send whole) | `core.never_cut.whole`, `backlog.mg_4314.ac01_chain_whole`, `backlog.mg_4314.ac01_every_route_entry` (tier_gate, Passed) | - | - |
| FR-002 | as FR-001 → `ai/consent/privacy.cpp:405-413`; own codes: `qt/cli_studio_route.cpp:50` (Claude Code), `cli/studio/studio_critique_s5a.cpp:125-128`, `ai/provider/batch_send.cpp:381` | `core.never_cut.refused`, `backlog.mg_4314.ac02_chain_refused`, `backlog.mg_4314.ac02_claude_code_refused` (tier_gate, Passed) | "the text is too long to send: a message has N bytes, the limit is 400000; it was not cut and nothing was sent; choose fewer tracks or bars, or a shorter text" (`core.never_cut.refused`) | - |
| FR-003 | `PrivacyFilteredProvider::refusalBeforeSend` `ai/consent/privacy.cpp:430-435`, used before booking: `ai/api_verb_route.cpp:157`, :274; `orchestration/parallel_roles.cpp:234`; `orchestration/role_output_budget.cpp:131`; `orchestration/batch_campaign.cpp:806`; `workspace/retry_policy.cpp:432` | `backlog.mg_4314.ac02_chain_refused` (0 connections, 0 bookings), `core.never_cut.budgets` (tier_gate, Passed) | - | - |
| FR-004 | `include/midigenesis/ai/privacy.h:22` `kMaxTextBytes = 400000`, :29 default; own limits `qt/cli_studio_route.cpp:50`, `qt/factory_cli_route.cpp:71` (1 MiB), `cli_ws/studio_host.cpp:701` (`kS5aUserTextBound`, `include/midigenesis/orchestration/prompt_kit.h:138`) | `core.never_cut.whole`, `core.never_cut.refused`, `core.studio_critique_s5a` (tier_gate, Passed) | docs/guides/privacy-security.md:139 "up to 400,000 bytes" (reader) | - |
| FR-005 | `ai/consent/privacy.cpp:374` (`s.size()`, bytes) | `core.never_cut.whole`, `core.never_cut.refused` (tier_gate, Passed) | - | - |
| FR-006 | `ai/consent/privacy.cpp:407` (withheld over `kMaxRedactBytes`) | `core.never_cut.refused` (tier_gate, Passed) | "it has more than 8388608 bytes and could not be checked for private data; it was not cut ..." (`core.never_cut.refused`) | - |
| FR-007 | `ai/consent/privacy.cpp:368-398` (no shortening left; no 20,000 limit in `src/ai`, `src/qt`, `src/gui`, `src/orchestration`) | `core.never_cut.whole`, `backlog.mg_4314.ac01_chain_whole` (tier_gate, Passed) | - | - |
| FR-008 | Studio tab AI verbs → `gui/api_verb_transport.cpp:84` → `ai/api_verb_route.cpp:152-157` before consent/reservation | `core.never_cut.verbs`, `backlog.mg_4314.ac03_studio_ai_verb` (tier_gate, Passed) | - | - |
| FR-009 | `orchestration/parallel_roles.cpp:234`, `orchestration/role_output_budget.cpp:131`, `orchestration/batch_campaign.cpp:806`, `workspace/retry_policy.cpp:432` | `core.never_cut.budgets` (tier_gate, Passed) | - | - |
| FR-010 | tool loop of roles → `ai/provider/toolloop.cpp:247` (`shortenedFrom` in the record; bytes sent unchanged) | `core.never_cut.later` (tier_gate, Passed) | - | - |
| FR-011 | studio: `gui/ai_song_flow.cpp:283`; `orchestration/contextual_actions.cpp:513`, :873 (AI Regenerate/Vary/Revise); connection state kept `ai/provider/connection_status.cpp:49`; CLI `cli/studio/studio_core.cpp:118`, :175 | `backlog.mg_4314.ac03_studio_ai_verb`, `ac03_studio_compose_with_ai`, `ac03_compose_note`, `ac01_studio_regenerate`, `ac01_studio_vary`, `ac01_studio_revise`, `test_mg4314_never_cut_studio`, `core.never_cut.budgets` (tier_gate, Passed) | the refusal message of FR-002 shown in the status (`ac03_*`, `ac01_studio_*`) | - |
| FR-012 | provider window report → `qt/provider_factory.cpp:175` (`tooLong`) → `ai/consent/send_report.cpp:104-108` | `test_send_report`, `test_send_report_window` (tier_gate, Passed) | "Not sent because a text was too long: <model> N requests." (`test_send_report`) | - |
| FR-013 | payload view `qt/payload.cpp:123-124`; privacy summary `ai/consent/privacy_summary.cpp:69` | `backlog.mg_4314.ac03_preview_says_refused`, `core.never_cut.records` (tier_gate, Passed) | "a text has N bytes, over the limit of M: this request would be refused, not cut" (`ac03_preview_says_refused`) | - |
| FR-014 | `workspace/provider_audit.cpp:219-224` | `core.never_cut.records`, `backlog.mg_4314.ac02_chain_refused` (tier_gate, Passed) | - | - |
| FR-015 | no change in consent, usage guard or network files (read) | no test of this feature; existing consent/network tests (tier_gate) | - | - |
| FR-016 | `midigenesis_ws studio critique s5a` → `cli/studio/studio_critique_s5a.cpp:121-128` (refused before contact, no file), exit 7 `cli/studio/studio_core.cpp:118` | `core.studio_critique_s5a` (tier_gate, Passed; `tests/cli/studio/critique/critique_s5a_check.cpp` checks `plan_too_long`) | refusal "the plan has N bytes, the limit is 48000; it was not cut and nothing was sent or written; use a shorter plan" (`core.studio_critique_s5a`); program help `cli/studio/studio_critique_s5a.cpp:305-306` says "up to 48000 characters" (not checked) | promise text: help says characters, the limit counts bytes |
| FR-017 | docs: `docs/guides/privacy-security.md:49`, :115, :139-148; `docs/guides/ai-composer.md:156`; `docs/cli/README.md:3781-3783` | guide checks (governance/docs, run in CI) | "Long texts are not cut. A text goes out whole, or the request is refused before it is sent." (reader) | - |
| FR-018 | role song summary → `orchestration/context_compression.cpp:249` `shortened_from_bytes` | `test_orch_context`, `core.never_cut.later` (tier_gate, Passed) | `"shortened_from_bytes": N` in the summary sent to a role (`test_orch_context`) | - |
| SC-001 | as FR-001; each route by `backlog.mg_4314.ac01_every_route_entry` | `ac01_every_route_entry`, `ac01_chain_whole` (tier_gate, Passed) | - | - |
| SC-002 | as FR-003 | `ac02_chain_refused`, `ac02_claude_code_refused`, `core.never_cut.budgets` (tier_gate, Passed) | - | - |
| SC-003 | planted fault (old 20,000 limit) | `core.never_cut.whole` fails with it by construction (20,001-byte text) (tier_gate, Passed) | - | - |
| SC-004 | as FR-007; factory `qt/factory_cli_route.cpp:71` | `core.never_cut.whole`, `test_mg4314_never_cut` (tier_gate, Passed) | - | - |
| SC-005 | as FR-017 and FR-016 | as there | the program help of `studio critique s5a` still names "48000 characters" | see FR-016 |

## Gaps
1. FR-016 / SC-005 (low): the program help of `studio critique s5a` (`src/cli/studio/studio_critique_s5a.cpp:305-306`) says the plan is
   sent "up to 48000 characters", while the limit counts bytes (FR-005, FR-016); a plan of fewer than 48,000 characters with letters of
   more than one byte is refused. `docs/cli/README.md:3781-3782` adds "The limit counts bytes"; the program's own help does not, and no test
   checks that sentence. Nothing is cut silently; only the wording is off.
