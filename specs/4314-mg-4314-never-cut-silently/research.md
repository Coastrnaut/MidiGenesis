# Research: MG-4314 A text for an AI is never cut silently

All places are named at commit `c5a5429958` (main). The findings come from reading the code. No request was sent and no test
was run for this page.

## 1. Is the fault real?

**Yes, by reading.** `sanitizeRequest` (`src/ai/consent/privacy.cpp:362`) replaces private data and then shortens with
`capText` (`privacy.cpp:58`) the instructions, each turn and each tool answer to `PrivacyPolicy::maxTurnChars`
(`include/midigenesis/ai/privacy.h:23`, default 20,000). `PrivacyFilteredProvider::send` (`privacy.cpp:390`) sends the
result. The privacy layer is a part of each chain that `ProviderFactory::build` makes (`src/qt/provider_factory.cpp:413`).

| Part of the report | Result |
|---|---|
| Text is shown whole and then cut | Real for the tab AI verbs with the Claude API. On the other routes the person does not see the text at all, or sees only its size. |
| Cut at 20,000 bytes, not letters | Real. The cut can split a letter; the last bytes are then not valid UTF-8, followed by ` [truncated]`. |
| The request is paid for | Real. In the tab AI verbs the reservation is computed from the whole text (`src/ai/api_verb_route.cpp:237`), the real use is less. |
| Nobody is told | Nearly. `RedactionReport.truncated` has two readers that a person can see: the payload view (`src/qt/payload.cpp:122`, "text was shortened") and the count in the provider window (`src/qt/provider_factory.cpp:158` to `src/ai/consent/send_report.cpp:105`). Neither speaks at the send. No reader refuses, and no record stores it. |
| Only three routes raise the limit | Real: `src/qt/cli_studio_route.cpp:48`, `src/qt/factory_cli_route.cpp:51`, `src/cli_ws/studio_host.cpp:678`. |

Found in addition, by reading:

- **A second silent loss.** A text over 8 MiB is not checked for private data. `redactText` (`privacy.cpp:104`) replaces the
  whole text by one remark, and the request goes out with the remark. It counts as a replaced secret.
- **A third one in `studio critique s5a`.** `src/cli/studio/studio_critique_s5a.cpp:144` cuts the plan at 48,000 bytes and
  says nothing. `prompt.json` holds the cut text.
- **A tool answer is cut at 16,000 bytes** by the tool loop itself (`src/ai/provider/toolloop.cpp:244`), with "..." at the
  end. The person never sees tool answers. No record of the loop names the cut.
- **Budgets outside the chain book a refused request.** See section 3.
- **The audit can name a wrong reservation.** After any refusal of the privacy layer, `PersistentAuditProvider::send`
  (`src/workspace/provider_audit.cpp:217`) reads the last attempt of the budget layer, and that is the attempt of the
  request before.

## 2. Every route to an AI

"Chain" means a chain of `ProviderFactory` with the default privacy policy. "Limit" is the limit of one message today.

### Routes that a person can start

| # | Route | Where it sends | Limit today | What the person sees | What goes out today |
|---|---|---|---|---|---|
| R1 | Tab AI verbs (Ask, Section edit, Global change, Create), Claude API | `src/gui/ai_verb_panel.cpp:470`, `src/gui/api_verb_transport.cpp:106`, `src/ai/api_verb_route.cpp:286` | 20,000 | the whole text (`ai_verb_panel.cpp:413`), its size in bytes | the first 19,988 bytes and ` [truncated]` |
| R2 | New song with AI and its repair requests, Claude API | `src/gui/brief_editor.cpp:652`, then as R1 | 20,000 | the whole text, asked before each repair | as R1 |
| R3 | R1 and R2 with Claude Code | `src/qt/cli_studio_route.cpp:602` | the person's setting, at most 400,000 | the exact text after private data was replaced | the whole text, or `cli.request_too_large` (`cli_studio_route.cpp:354`, `:366`) |
| R4 | Song factory with Claude Code | `src/ai/factory/factory_run.cpp:933`, `src/qt/factory_cli_route.cpp:59` | 1,048,576 | each text of the plan | the whole text; a difference is refused (`factory.transmit_mismatch`) |
| R5 | Compose with AI, first request and repair | `src/gui/ai_song_flow.cpp:210` | 20,000 | the brief, not the request | cut |
| R6 | Generate > Compose with Claude, first request and repair | `src/gui/mainwindow.cpp:1790`, `src/ai/provider/structured.cpp:355` | 20,000 | the prompt, not the request | cut |
| R7 | Generate > Compose with a local model, first request and repair | `src/gui/mainwindow.cpp:1861`, `src/ai/ai.cpp:315` | 20,000 | the prompt, not the request | cut |
| R8 | AI Regenerate, AI Vary, AI Revise | `src/gui/ai_connection.cpp:458` | 20,000 | bars, tracks, number of notes, size and fingerprint of the uncut payload (`src/orchestration/contextual_actions.cpp:487`) | cut: the person's words stand last and are lost first |
| R9 | Composer roles, one request | `src/gui/composer_session.cpp:115`, `src/orchestration/roles/role.cpp:512` | 8,192 for the prompt (`role.h:48`, refused above it), then 20,000 | nothing of the text | whole, because the role's own check refuses first |
| R10 | Composer roles, tool turns | `src/orchestration/roles/role.cpp:79`, `src/ai/provider/toolloop.cpp:98` | 16,000 for a tool answer, then 20,000 | nothing of the text | tool answers over 16,000 bytes end with "..." |
| R11 | `studio critique run` with a local model | `src/cli/studio/studio_critique.cpp:64`, `src/cli_ws/studio_host.cpp:682` | 51,698, after the role's 8,192 | nothing of the text | whole |
| R12 | `studio critique s5a` | `src/cli/studio/studio_critique_s5a.cpp:204`, `src/cli_ws/studio_host.cpp:682` | 48,000 for the plan, 51,698 for the message | `prompt.json` with the cut plan | the first 48,000 bytes of the plan |
| R13 | Check status and the test of a local server | `src/gui/provider_studio.cpp:1040`, `src/gui/panels.cpp` | 20,000 | the payload view, if switched on | whole: fixed short texts |
| R14 | Claude batch of the provider window | `src/ai/provider/batch_send.cpp:367` | 20,000 | the payload view of the batch | cut; today only fixed short texts |

### Senders in the core that no window or command starts with a real provider

They get their provider from the caller. With a chain of the factory they have the limit of the chain.

| # | Sender | Where it sends | Budget outside the chain |
|---|---|---|---|
| C1 | Parallel roles, full song workflow, concurrent realisation | `src/orchestration/parallel_roles.cpp:243`, `full_song_workflow.cpp:637`, `:648`, `:671`, `concurrent_realisation.cpp:83` | shared budget: reserved before the send, settled at the worst case when no use is reported |
| C2 | Role output budget | `src/orchestration/role_output_budget.cpp:159` | output tokens of the role: reserved before the send, never given back |
| C3 | Campaign of stored briefs | `src/orchestration/batch_campaign.cpp:847` | reserved in the song's budget rows before the send |
| C4 | A repeat after a failure or pause | `src/workspace/retry_policy.cpp:472` | an intent and, with a link, a reservation before the send |
| C5 | Durable tool loop | `src/workspace/durable_tool_loop.cpp:583` | none of its own; it treats a refusal as not sent |
| C6 | Task router, long plan, plan tool loop, album bible arm, comparative benchmark | `src/orchestration/routing.cpp:220`, `long_plan.cpp:84`, `plan_tool_loop.cpp:72`, `src/composer/album_bible_arm.cpp:126`, `src/evolution/comparative_benchmark.cpp:578` | none; the router notes "sent" |
| C7 | Commands with a mock or a replay | `src/cli/studio/studio_provider.cpp:441`, `src/mcp/studio/studio_roles.cpp:238`, `:248`, `src/orchestration/autonomy/autonomy_loop.cpp:649` | no AI is reached; the text is not filtered and not cut |
| C8 | Research runner | `tests/tools/real_validation.cpp:3158` | a chain of the factory; not a part of the product |

## 3. What is booked when the privacy layer refuses

Inside the chain, the privacy layer stands before budget, consent, key and adapter (`provider_factory.cpp:254` to `:470`). A
refusal there books nothing. Outside the chain:

| Place | Booked today at a refusal | Measure |
|---|---|---|
| R1, R2: journal and call record (`api_verb_route.cpp:248`, `:276`) | a reservation (settled as not sent) and an open and a closed call record | ask the chain before consent, reservation and record |
| R8: `++reply.requests` (`ai_connection.cpp:459`) | one counted request | count only what went out |
| R9: `++prov.calls` (`role.cpp:514`) | one call of the role's budget | do not count this refusal |
| C1, C2 | tokens, for good | ask before the reservation |
| C3, C4 | a reservation, or an open intent | ask before the reservation |

## 4. Decisions

### D1. One rule in the privacy layer, not one check for each window

- **Decision**: `sanitizeRequest` never shortens a text. It reports the longest message over the limit. The privacy layer
  refuses such a request. One function computes the refusal for the send and for the question "would this be refused?".
- **Reason**: Each route passes this layer, new ones too. The refusal comes before each booking of the chain.
- **Rejected**: a check in each window. A new route would forget it, and repair and tool turns have no window.

### D2. The limit is 400,000 bytes

- **Decision**: the default rises from 20,000 to 400,000 bytes.
- **Reason**: It equals the highest limit of the Claude Code route (`kCliMaxRequestBytes`), so a song that goes out by one
  way to Claude goes out by the other. With 20,000 bytes and only a refusal, the tab AI verbs could not be used with the
  Claude API for a normal song.
- **Rejected**: 20,000 with a refusal (see above). No limit: a runaway text would be bounded only by money limits. 1 MiB as in
  the factory: over the context of the usual models, so the provider would refuse it anyway.
- **Cost**: a longer text costs more than the cut one. The price that the person sees in the tab AI verbs was always computed
  from the whole text, so it now becomes true.

### D3. The size counts after private data was replaced

- **Reason**: That text goes out. The preview of R3 counts the same way.

### D4. A question before the send, for budgets outside the chain

- **Decision**: a provider can be asked "would you refuse this request before anything is booked?". The default answer is no.
  The privacy layer and the chain answer with D1; wrappers pass the question on. Budgets outside the chain ask first.
- **Rejected**: book first and give back later. A stop of the program between the two leaves the booking.

### D5. The tool loop's 16,000 bytes stay

- **Reason**: A change alters bytes that are sent, and this feature must not do that. The loop's record gets the full size.
- **Open**: whether the text for the AI should name the full size. Recommended as a feature of its own, with a new version of
  the tool instructions.

### D6. `studio critique s5a` refuses a plan over 48,000 bytes

- **Reason**: The consent text of this command promises at most 48,000 characters, so the limit cannot rise here.

## 5. What is not a silent cut, and stays

- Role contexts and limited song contexts leave out notes and say so in their own text (`"truncated": true`).
- `minimalScoreContext` is cut at 8,000 bytes with a remark. No route calls it.
- A person's constraint over 400 bytes in a limited song context is cut (`src/ai/consent/context_scope.cpp:217`). No route
  passes constraints today: the only caller, `src/ai/bar_diff_request.cpp:125`, sets none.
- Names are limited to 200 bytes each.
- In the song summary for a role, the value of a constraint is shortened to 120 bytes without a mark
  (`src/orchestration/context_compression.cpp:42`, `:243`). This happens when the summary is made, before a request exists, and
  a change would alter the bytes that are sent. It is out of scope here and is reported as a follow-up; the privacy page says it.
- A local server with an unknown context length can drop text by itself. With a known length, `src/qt/llm.cpp` refuses before
  the send.
- Replaced private data (MG-4303, MG-4338).

## 6. The next batch (`integ/round3-small`)

It changes `privacy.cpp` in the lines around the tool-call inputs, `api_verb_route.cpp` after the send, `ai_song_flow.cpp`,
`ai_connection.cpp`, `studio_host.cpp` before the chain is built, and the public pages. `sanitizeRequest`,
`PrivacyFilteredProvider`, `payload.cpp`, `send_report.cpp`, `privacy_summary.cpp`, `contextual_actions.cpp`,
`resilience.cpp` and `provider_audit.cpp` are the same on both sides or differ only in single lines. Its version of
`docs/guides/privacy-security.md` has a part "Long texts are cut", a remark in the first table and two more sentences; they are
corrected when main is merged.
