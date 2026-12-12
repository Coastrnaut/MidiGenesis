# RP-178 area 5: AI orchestration
Tree: research/paper b12537c8 (main f75e3cb3) | Programs: Release build of 2026-12-04 11:19 (reports source a77af73-dirty; main was 3c6faaa9) | Date: 2026-12-04 | Auditor: area 5

Scope: the role tasks (20 roles), the coordinator and task DAG, budget reservation and limits, cancellation, pause on a
save failure, no automatic resend, provider errors as users see them, the per-role tool loop (propose-only), and the
guided, collaborative and autonomous modes with draft promotion. Mock or offline routes only; no provider was contacted.

## Flows walked
| id | flow | walked (yes/code-only/not exercisable) | coverage (covered/partial/none) | tests / proposed test |
|----|------|----------------------------------------|---------------------------------|------------------------|
| W5-01 | `midigenesis_ws compose` offline full song + `--rounds 1..3` critique rounds | yes (4 runs, 2 presets) | partial | compose_route_check, full_song_check, compose_cli_check.py check only that `critique_stop` is non-empty; proposed: cli.compose_rounds_effective (F5-09) |
| W5-02 | compose result → `promote` preview into main | yes | covered | MG-654 cli promote tests |
| W5-03 | Studio AI song flow: ask plan → cancel → ask again | code-only | none for cancel-then-retry | test_ai_song_flow (journey, fallbackIsAnnouncedBeforeOffline, accessibleNames: 4 passed offscreen); proposed: gui.ai_flow_cancel_then_retry (F5-01) |
| W5-04 | Composer session Cancel during a provider request; window close during a request | code-only | partial | test_composer_session::rejectAndCancel cancels only while the plan awaits approval; test_budget_http cancels a BudgetedProvider once and never sends again |
| W5-05 | Budget exhausted mid-session (calls, tokens, step budget) | code-only | partial | coordinator tests cover the step budget; no test checks the status headline or token accounting with unreported usage (F5-11, F5-12) |
| W5-06 | User cost / request / token limits from the Provider Studio panel applied to AI composition | code-only | none | test_studio_prefs covers only budgetLimitsFor itself (F5-04) |
| W5-07 | Cost and tokens panel after real provider work | code-only | none | provider_budget_check covers the ledger, not its wiring (F5-05) |
| W5-08 | Provider times out / returns malformed JSON / refuses (role single request and tool loop) | code-only | partial | role_tool_use_check, resilience tests; the 60 s role time budget vs provider timeouts is untested (F5-03) |
| W5-09 | Save fails while billable work is pending (pause) | code-only | partial | workspace_disk_fault_check, fault_autosave_uncertain_check cover RequestJournal::recordIntent; the composer single-request path never reaches it (F5-06) |
| W5-10 | Reopen with an uncertain request (AI flow plan, durable role loop, journal) | code-only | covered | llm_song_plan note "outcome unknown"; test_composer_resume_run; pause_resume admitTask refuses a task with an unknown outcome |
| W5-11 | No automatic resend (retry policy) | code-only | covered | resilience.cpp:30,46-56 only RateLimited is resendable; the studio chains set retries to 0 (ai_connection.cpp:270) |
| W5-12 | Per-role tool loop: propose-only, offered tools, limits | code-only | covered | role_tools.cpp lists no write/apply tool; toolloop.cpp refuses unknown tools, >20 strict tools, invalid inputs; test_composer_role_tools passed offscreen |
| W5-13 | Autonomous mode never writes main without promotion | code-only | covered | service.cpp:491 refuses any agent commit on main; autonomous_mode_check, test_autonomous_mode |
| W5-14 | Run controls "Promote draft" into main | code-only | partial | test_autonomous_mode / test_collaborative_mode promote onto an unchanged main only (F5-07) |
| W5-15 | Approval provenance of composer-session proposals | code-only | none | (F5-08) |
| W5-16 | Pause / resume of a durable session | code-only | covered | pause_resume.cpp; MG-370 tests |

## Findings

### F5-01 [major] Cancelling an AI plan request poisons the shared provider chain: every later AI request is refused until restart
- Impact: a person who presses "Cancel step" once in Compose with AI (or whose flow is destroyed mid-request) cannot use
  the connected model again in that studio session: the next "Ask AI for a plan", the role generation and the context
  AI actions all fail at once with "cancelled before request; nothing was sent" and the flow offers the offline fallback.
  Nothing tells them that restarting or reconnecting is the cure.
- Reproduction (trace): `AiSongFlow::cancel` (src/gui/ai_song_flow.cpp:405-408) calls `inFlight_->cancel()` on the chain
  returned by `StudioAiConnection::songConnection` → `route` → `build`, which caches and reuses one chain per settings key
  (src/gui/ai_connection.cpp:245 `if (chain_ && key == chainKey_) return chainRoute_;`; reset only in
  `configurationChanged`, :466). `ProviderChain::cancel` → `BudgetedProvider::cancel` sets `cancelled_ = true`
  (src/ai/budget.cpp:226-229) and `ClaudeMessagesProvider::cancel` sets its own flag (include/midigenesis/qt/claude.h:61);
  neither flag is ever cleared (no `cancelled_ = false` in src/ or include/). Every later `BudgetedProvider::send` returns
  `budget.cancelled` at src/ai/budget.cpp:343 before anything is sent. The same cached chain serves
  `contextReply` (ai_connection.cpp:357) and the role generation (ai_song_flow.cpp:352).
- Expected: a cancel stops only the request in flight; the next explicit request by the person is sent normally.
- Actual: the cancel is sticky for the lifetime of the cached chain; the flow shows "the plan request failed (cancelled,
  budget.cancelled)" for requests the person never cancelled.
- Location: src/ai/budget.cpp:226; include/midigenesis/qt/claude.h:61; src/gui/ai_connection.cpp:245
- Fix: make cancellation per request: either give `ModelProvider` a `resetCancel()` (called by the chain at the start of
  each top-level `send`, before the consent and budget layers) or drop the cached chain in `AiSongFlow::cancel` /
  `ComposerSessionService::cancel` (call `StudioAiConnection::configurationChanged`-like invalidation) so the next request
  builds a fresh chain. Keep "nothing is resent" by never re-issuing the cancelled request itself.
- Acceptance test: gui.ai_flow_cancel_then_retry: with a scripted mock adapter behind the studio connection, start a plan
  request, cancel it, then ask again: the second request reaches the mock (mock call count 2) and the flow reaches step 3;
  fails now (second request refused with budget.cancelled, mock call count 1).
- Dedup: new

### F5-02 [major] Composer session Cancel does not stop the request in flight; closing the window waits for it
- Impact: the person presses Cancel during a slow Claude or local Qwen request; the status says "Cancelled: no further
  role runs" at once, but the request keeps running (and is paid) until the provider answers or times out (Claude
  120 s, local presets up to 300 s). Starting again says "A session is running; cancel it first." Closing the studio in
  that state freezes the window until the request ends.
- Reproduction (trace): `ComposerSessionService::cancel` (src/gui/composer_session.cpp:361-375) only calls
  `Coordinator::cancel`, which sets an atomic flag (include/midigenesis/orchestration/coordinator.h:164); the flag is read
  between roles (coordinator.cpp:738) and before the next tool-loop turn (role.cpp:36), never passed to the provider.
  No code calls `provider_->cancel()` / `innerProvider_->cancel()` (grep in src/gui). The destructor
  (composer_session.cpp:104-107) cancels the coordinator and then `watcher_->waitForFinished()` on the GUI thread;
  `MainWindow::closeEvent` (mainwindow.cpp:1880-1883) relies on the same cancel. Timeouts: include/midigenesis/qt/claude.h:30
  (120000 ms), include/midigenesis/qt/llm.h:32 (LM Studio preset 300000 ms).
- Expected: Cancel aborts the HTTP request in flight (the adapters support it: claude.cpp:269 `guardedPostJson(hr,
  cancelled_)`), the status says the request outcome is unknown and may be charged, and closing does not hang.
- Actual: in-flight request runs to completion; misleading immediate "Cancelled" status; close blocks.
- Location: src/gui/composer_session.cpp:361
- Fix: in `ComposerSessionService::cancel`, after `coordinator_->cancel()`, call `provider_->cancel()` (and the tool-loop
  guard's inner provider through the same chain); keep the status "Cancelling: waiting for the provider to stop; a request
  already sent may be charged" until the watcher finishes. Combine with F5-01 so the next session is not poisoned.
- Acceptance test: gui.composer_cancel_in_flight: a mock adapter that blocks until cancelled; start a provider session,
  cancel after the request starts: the run finishes within 2 s and the mock saw `cancel()`; fails now (the run waits for
  the mock's own timeout).
- Dedup: new

### F5-03 [major] Role answers that arrive after 60 s are discarded although the provider timeout is 120-300 s
- Impact: with Claude (120 s timeout) or a local Qwen model (LM Studio preset 300 s), a role answer that takes 61-300 s
  is received in full, its tokens are paid or spent, and then it is thrown away: the role falls back to the offline engine
  ("time budget exceeded"), or the tool-loop turn becomes a Timeout. Slow local models are hit most.
- Reproduction (trace): `ProviderBudget::maxMillis = 60000` (include/midigenesis/orchestration/role.h:44) is never set by
  the coordinator or the studio (grep `maxMillis` in src: only role.cpp). Single request: role.cpp:398 `if (elapsed >
  budget.maxMillis) return failWith("time budget exceeded ...")` after `resp.ok`. Tool loop: `LoopBudgetGuard::send`
  role.cpp:65-70 replaces an ok response with `budget.time` Timeout.
- Expected: the role time budget matches the configured provider timeout (or is a visible session setting), and an answer
  that arrived complete is kept (or the person is told it was discarded and charged).
- Actual: a fixed 60 s cut-off, invisible in the UI, that discards completed answers.
- Location: src/orchestration/role.cpp:398 and :65
- Fix: set `ctx.budget.maxMillis` in `Coordinator::contextFor` from the chain's request timeout (expose it on
  `ProviderChain`), or drop the post-hoc discard and rely on the adapter timeout; when an answer is discarded, log it as
  "answer received after N s and discarded (tokens counted)".
- Acceptance test: core.role_slow_answer_kept: a scripted provider that answers ok after a simulated 90 s (injected clock)
  with the provider timeout at 120 s: the role uses the answer (provenance source model); fails now (fallback reason
  "time budget exceeded").
- Dedup: new

### F5-04 [major] The "Session cost limit" set in Provider Studio does not limit AI composition
- Impact: a person sets Max cost / Max requests / Max tokens in the Provider Studio "Cost and budget" box (labelled
  "Session cost limit (0 = unlimited)") and expects AI composition to stop there. The composer session and Compose with AI
  ignore it: the composer session chain has no limits at all apart from the coordinator's call and token counts, and no
  price table, so the cost is never known or capped.
- Reproduction (trace): `budgetLimitsFor(prefs)` (src/qt/studioprefs.cpp:115) has one caller, provider_studio.cpp:539
  (the panel's own test request). The composer session supplier (src/gui/mainwindow.cpp:404-443) builds
  `ProviderChainOptions` without `o.budget`, `o.prices` or `o.persistentBudget`, so `ProviderFactory::build` uses default
  `BudgetLimits` (all 0 = unlimited; provider_factory.cpp:182-186). The AI song flow chain (ai_connection.cpp:268-273)
  uses the MG-588 derived requests/tokens only, no cost and no prices.
- Expected: one budget the person sets applies to every provider entry point (or each entry point shows its own limit),
  with worst-case preflight against the person's prices as BudgetedProvider already implements.
- Actual: the visible limits apply only to the Provider Studio test request.
- Location: src/gui/mainwindow.cpp:404; src/gui/ai_connection.cpp:268
- Fix: pass `qt::budgetLimitsFor(prefs)` merged with the derived parameters (the stricter of each) and `qt::priceTableFor
  (prefs)` into `o.budget` / `o.prices` in both suppliers; relabel the panel fields "Studio-wide AI limits" if they are
  meant globally.
- Acceptance test: qt.composer_chain_uses_studio_limits: set Max requests = 1 in the prefs, build the composer session
  chain with a mock adapter and send twice: the second send is refused with budget.requests; fails now (both sent).
- Dedup: new

### F5-05 [major] Cost and tokens panel says "Nothing has been spent" after real provider work
- Impact: after a composer session or Compose with AI run against Claude, the Cost and tokens panel (composer tabs)
  shows "No AI budget is recorded in this song. Nothing has been spent through MidiGenesis." A person checking spend is
  told it is zero.
- Reproduction (trace): the panel reads only the workspace ledger (`costTokenView`, `budgetPeriods`:
  src/workspace/cost_token_view.cpp:150-240: `sessionBudget`, `providerAttempts`, `providerAuditEntries`). Those rows are
  written by `PersistentBudgetProvider` / `PersistentAuditProvider`, added to a chain only when `o.persistentBudget` /
  `o.persistentAudit` are set (src/qt/provider_factory.cpp:260-268, 305-315). No product code sets them (grep
  `persistentBudget =` in src: none; callers are tests and BatchCampaign). Empty label → panel text at
  src/gui/cost_token_panel.cpp:180.
- Expected: every provider attempt of the studio is reserved and settled in the song's ledger, so the panel shows it; or,
  if the panel cannot know, it says "spend by the composer session and Compose with AI is not recorded here" instead of
  "Nothing has been spent".
- Actual: false "nothing spent" statement.
- Location: src/gui/cost_token_panel.cpp:180; src/gui/mainwindow.cpp:404; src/gui/ai_connection.cpp:247
- Fix: bind `o.persistentBudget` (session label = the durable session or song, role from the coordinator) and
  `o.persistentAudit` in both studio suppliers; until then change the empty-state text to not claim zero spend.
- Acceptance test: gui.cost_panel_after_mock_session: run a composer session with a mock adapter that reports usage,
  refresh the Cost and tokens panel: the attempts table has >= 1 row; fails now (0 rows, "Nothing has been spent").
- Dedup: new

### F5-06 [major] Composer-session provider requests outside the durable tool loop are not journaled (no save-first, no pause on save failure, nothing to recover on reopen)
- Impact: Studio 2.0 rule "save prompts/assignments before requests ... pause potentially billable work on save failure ...
  do not auto-resend uncertain requests" holds only on the durable tool-loop path. A composer session started from the
  Composer session dock (always), and AI-flow roles whose tools are switched off or whose provider reports no tool use,
  send requests that are never recorded before sending. When saving is failing the requests still go out; after a crash
  there is no uncertain record, so the person is never told a paid request may have been processed.
- Reproduction (trace): the gate is `RequestJournal::recordIntent` (src/workspace/request_journal.cpp:410 "saving is
  failing; no paid request is started until a save succeeds") and the durable tool-loop journal
  (src/workspace/durable_tool_loop.cpp:331). The composer only uses them when `cfg.tools && cfg.tools->runner &&
  origin_ == "plan" && durableSession_` (src/gui/composer_session.cpp:322); `buildToolPolicy` sets a runner only with a
  durable session (composer_session.cpp:268-281), and only the AI flow sets one (ai_song_flow.cpp:385). The single-request
  path `askProvider` → `provider.send(req)` (src/orchestration/role.cpp:388-391) has no journal; `StudioDocument::
  criticalPersistenceAvailable` (document.cpp:324) has no caller in the GUI.
- Expected: every billable role request records its intent durably first and is refused while saves fail, on every entry
  point.
- Actual: only durable tool loops are protected.
- Location: src/orchestration/role.cpp:388; src/gui/composer_session.cpp:322
- Fix: add a journaling provider layer (recordIntent before send, outcome after) to the composer session chain, bound to
  a durable session task per role (create one for dock sessions), and refuse to start a provider session while
  `doc_->criticalPersistenceAvailable()` is false, with the save-failure message.
- Acceptance test: gui.composer_pauses_on_save_failure: inject a save failure (SaveTracker failed), start a provider
  composer session with tools off on a mock adapter: mock call count 0 and the status names the save failure; fails now
  (requests sent).
- Dedup: new

### F5-07 [major] Run controls "Promote draft" replaces main with the draft and silently drops edits made on main since the draft forked
- Impact: in an autonomous or collaborative session the person keeps editing main, then promotes the draft. Main's head
  becomes exactly the draft; the person's later main edits disappear from the current song (they survive only in history).
  The confirmation dialog does not mention this. The CLI `promote` and Edit > Merge from branch do a three-way merge with
  conflicts for the same intent.
- Reproduction (trace): src/gui/studio_shell.cpp:985-1007 → `AutonomousMode::promote` / `CollaborativeMode::promote` →
  `promoteDraft` (src/orchestration/collaborative_mode.cpp:212-228): `req.baseToken = mainPerson.token()` (current main,
  so never stale) and `req.proposed = draft.value().envelope` (the whole draft); `WorkspaceService::commit` stores the
  proposed envelope for kind Merge without any merge (src/workspace/service.cpp:471-500). Dialog text:
  src/gui/session_controls_bar.cpp:143 "Main gets exactly one new version equal to the draft". Compare
  `midigenesis_ws promote p1 --candidate ... --into main --json` → staged merge with `ancestor_revision`, `taken`,
  `conflicts` (run on a compose result in out/rp178/area5/p1).
- Expected: promotion merges the draft into main against their common ancestor (as `stagePromotion` does), reports
  conflicts, or at least refuses / warns when main moved since the draft's fork point.
- Actual: last-writer-wins overwrite of main.
- Location: src/orchestration/collaborative_mode.cpp:222
- Fix: build the promotion with the MG-654 staged merge (`stagePromotion` + `commitPromotion`) and show its conflicts in
  the Run controls; if kept as replace, check `main head == draft fork revision` and otherwise ask with the count of
  main changes that would be dropped.
- Acceptance test: core.promote_draft_keeps_main_edits: fork a draft, edit main (add a note), promote: the note is in main
  after promotion or the promotion is refused as a conflict; fails now (note gone).
- Dedup: new (MG-654 covers the CLI and MCP route only)

### F5-08 [major] Approving any composer-session change records the session's provider as its author, even for offline-made changes
- Impact: provenance in history and badges is wrong: a change made by the offline engine (provider budget spent, role
  fell back, parallel analysis roles that always run offline, step-budget skips) is recorded as authored by Claude or the
  local model when the person approves it. Research and the person read "real model" provenance that is not real.
- Reproduction (trace): `ComposerSessionService::approveRow` calls `doc_->approve(..., providerProfile_,
  providerModel_)` (src/gui/composer_session.cpp:407) with the session-wide values set in `chooseProvider` (:226-245),
  regardless of the proposal's role provenance. Per-role provenance exists (`StepOutput.provenance`, consumed only by
  `Coordinator::account`, coordinator.cpp:464-481) but is not carried into `SessionProposal`.
- Expected: each approved version records the provider/model of the role run that produced the proposal, "offline" when
  the role ran offline.
- Actual: one provider label for every approval in the session.
- Location: src/gui/composer_session.cpp:407
- Fix: store the role's `Provenance` (source, provider, model, mock) on `SessionProposal` in `Coordinator::collect`, and
  pass that to `doc_->approve`.
- Acceptance test: gui.composer_approval_provenance: mock provider session with providerCallsPerSession = 1 so later roles
  run offline; approve a proposal from an offline role: the new revision's provider ref is offline; fails now (mock
  provider profile recorded).
- Dedup: new

### F5-09 [major] `midigenesis_ws compose --rounds N` never runs a revision round; the reason is hidden
- Impact: the person asks for 1-3 critique/revision rounds and gets the same song with "critique stop: no_candidate", exit
  0, and no review draft. Nothing says why or that zero rounds ran.
- Reproduction (run): `midigenesis_ws create p1 --title Area5; midigenesis_ws compose p1 --rounds 2 --seed 7 --json` →
  observed: `"critique_stop": "no_candidate"`, stage `review` with `"jobs": 0, "merged": 0, "draft_branch": ""`. Same with
  `--rounds 3 --seed 1|2|3 --preset pop` (text: `5 stages (critique stop: no_candidate)`). The stored event
  `critique.stopped` (workspace.sqlite, q1) holds the reason that is never shown: `"detail":"orch.revision.infeasible: no
  variant reduced a finding without a regression or a change outside its window","final_findings":64,"rounds":0`.
- Expected: either at least one round proposes a revision on a default song, or the CLI says "0 of N rounds ran: no
  revision reduced a finding without a regression (64 findings)" and exits with a distinct outcome.
- Actual: option has no effect in every tried case; only an internal code is printed.
- Location: src/cli_ws/ws_cli.cpp:1390 (text) and :1385 (JSON); src/orchestration/full_song_workflow.cpp:437;
  src/orchestration/revision_specialist.cpp:330
- Fix: print `stopDetail` and the rounds run in both outputs (add `critique_detail`, `rounds_run` to
  mg.fullsong.report/1); investigate why all 64 findings are infeasible on the reference study (likely the
  section-boundary or regression guard) and add a fixture where a round succeeds.
- Acceptance test: cli.compose_rounds_effective: `compose --rounds 2 --seed 7` on a fresh workspace reports `rounds_run
  >= 1` or prints the infeasibility detail; tests/scripts/compose_cli_check.py asserts the detail is present; fails now.
- Dedup: new (MG-720 exposes critique-loop ablation settings, not this product message)

### F5-10 [minor] AI flow treats refusal, malformed output and timeout alike as "AI planning is not available ... fix the connection"
- Impact: a model refusal or an unreadable answer tells the person to fix the connection; a timeout or server error,
  which may already have been charged, invites "ask again" without the duplicate-charge warning the core already writes.
- Reproduction (trace): `ProviderFailed` → `announceFallback(tr("the plan request failed (%1, %2)").arg(failureKind,
  failureCode))` (src/gui/ai_song_flow.cpp:245) → status "AI planning is not available: ... You can continue offline ...,
  or fix the connection and ask again." (:82-84). `ai::adviseFailure` (src/ai/resilience.cpp:74-117) has per-kind titles
  and remedies (e.g. Timeout: "may already have processed the request ... Retry it yourself") but is not used here.
- Expected: the advice text of the failure kind, with the possible-charge sentence for timeout, server error and
  network-after-send.
- Actual: one generic message with raw codes such as `(timeout, provider.timeout)`.
- Location: src/gui/ai_song_flow.cpp:245
- Fix: store the failure kind and use `adviseFailure` title + remediation in `announceFallback`; keep the code in a
  details line.
- Acceptance test: gui.ai_flow_failure_advice: scripted mock returns Timeout: status contains "may already have" and not
  "fix the connection"; fails now.
- Dedup: new

### F5-11 [minor] Composer session headline names the provider when the roles actually ran offline
- Impact: "Session completed (claude ...): 5 change(s) await your approval." is shown even when every provider call failed
  (key rejected, refusal, malformed) or the provider budget ran out after the first role; the fallback is only in the run
  log ("provider suggestion not used (...); offline plan", "provider budget spent ...; later roles run offline").
- Reproduction (trace): `finishRefresh` (src/gui/composer_session.cpp:496-501) formats `providerMode_` for Completed and
  BudgetExhausted; `Coordinator::contextFor` logs the spent provider budget once and returns an offline context
  (coordinator.cpp:410-416) without setting `budgetHit_`, so the status is `completed`, not `budget_exhausted`.
- Expected: headline counts provider-made vs offline role steps, e.g. "3 roles used Claude, 6 ran offline (provider
  budget spent after 4 calls)".
- Actual: provider name only.
- Location: src/gui/composer_session.cpp:500
- Fix: count provenance sources in `Coordinator::account` and include them in the status; mark provider-budget
  exhaustion as `budget_exhausted` (or a separate "provider budget spent" flag).
- Acceptance test: gui.composer_status_counts_fallback: mock provider with providerCallsPerSession = 1: status names the
  offline role count; fails now.
- Dedup: new

### F5-12 [minor] Session token usage undercounts unreported usage and hides "(not reported)" once any call reported
- Impact: the Budget usage line ("output tokens X/8192") and the session token budget ignore calls whose usage the
  provider did not report (single-request path), so the session can spend past `outputTokensPerSession`, and the
  "(not reported)" hint disappears as soon as one call reported.
- Reproduction (trace): `Coordinator::account` adds tokens only `if (p.usage.reported)` and sets `tokensReported = true`
  on the first reported call (src/orchestration/coordinator.cpp:470-475); `askProvider` single path records usage only
  when reported (role.cpp:392-397), unlike `LoopBudgetGuard`, which charges the whole allowance (role.cpp:61-63). Display:
  src/gui/composer_session.cpp:1048-1055.
- Expected: unreported usage counts as the request's max output tokens (as the loop guard and BudgetedProvider do) and the
  line says "including N call(s) without reported usage".
- Actual: counted as 0; hint hidden.
- Location: src/orchestration/coordinator.cpp:470
- Fix: in `askProvider`, when `!resp.usage.reported` and the call was sent, charge `req.maxTokens`; keep a count of
  unreported calls in `SessionUsage` and show it.
- Acceptance test: core.coord_unreported_usage_charged: scripted provider without usage, maxTokens 1024, two roles:
  `usage().outputTokens == 2048`; fails now (0).
- Dedup: new

### F5-13 [polish] compose output points to the studio for approval although `promote` exists, and the default title names seven tracks for a five-track song
- Impact: CLI users are sent to the studio for a step the same CLI can do; `--preset pop` songs are titled
  "Five-minute seven-track study" with 5 tracks and 112 bars.
- Reproduction (run): `midigenesis_ws compose q1 --rounds 3 --seed 1 --preset pop` → observed: `composed "Five-minute
  seven-track study" offline: 5 tracks, 112 bars ... approve it in the studio to make it main`.
- Expected: "make it main with: midigenesis_ws promote DIR --candidate REV --hash HASH --into main [--apply]" (with the
  real values), and a title that does not state a track count or length that the chosen preset changes.
- Actual: as observed.
- Location: src/cli_ws/ws_cli.cpp:1386 and :1393; orch::referenceStudyRequest title
- Fix: print the ready promote command; when `--preset` is given without `--title`, derive the title from the preset.
- Acceptance test: cli.compose_next_step_promote: compose text output contains "midigenesis_ws promote"; fails now.
- Dedup: new

## Leads

### L5-01 Tool proposals staged by a tool loop that then fails still go to review
- Suspicion: `Coordinator::run` takes `ctx.tools->takeProposals()` after every role step (coordinator.cpp:782) even when
  `askProvider` returned "tool loop failed" or "the model refused"; those model-made proposals join review while the
  role's provenance says it fell back offline.
- Why not verified: needs a scripted tool-loop provider in a Qt or core test; no build allowed.
- What would verify it: core test with a mock that calls `song_propose_change` then refuses; check the session proposals
  and their provenance label.

### L5-02 Offline compose candidates are authored "agent:lead"
- Suspicion: `promote` preview of an offline `compose` result shows `"author": "agent:lead"` while `provider_calls` is 0;
  `badgeForRevisionAuthor` may present it as an agent/model rather than the algorithmic engine.
- Why not verified: the badge text is only visible in the studio window.
- What would verify it: offscreen studio test opening a composed workspace and reading the candidate badge text.

## Environment notes
- Programs from out/rp178/bin with the Qt bin dir on PATH, scratch profile under out/rp178/area5/profile, every run
  under `timeout 120`; mg_studio_tests runs offscreen (`-platform offscreen`). Its console output is not captured by a
  pipe; use `-o FILE,txt` to read results.
- Baseline offscreen runs passed: test_ai_song_flow (4 passed), test_composer_session, test_composer_role_tools,
  test_composer_resume_run, test_session_controls_bar (exit 0).
- Not exercisable without building or a provider: in-flight cancel, slow answers, save-failure injection in the studio,
  and the Run controls promotion; these are file:line traces. No provider, local server or network was used.
