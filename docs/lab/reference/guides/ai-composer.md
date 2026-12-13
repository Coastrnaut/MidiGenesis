# AI composer guide (MG-575)

**Start here (MG-604).** For your first song, follow the AI-first steps of the
[quickstart](../../../guides/quickstart.md#the-ai-first-path) (open, Compose with AI, accept, connect, brief, plan, generate, approve,
edit, review, export); this guide explains the same path in depth and does not repeat those steps.

MidiGenesis composes fully offline with its own native algorithms. You can also let some composer roles ask a model:
a local model server on this computer (for example LM Studio with a Qwen model) or Claude over the internet. This
guide explains what changes when you do that: who receives what, when you are asked, what it costs, what agents may
do in each mode, and exactly what is saved if the work is interrupted.

Since the owner amendment of 2026-12-01 (MG-585) the studio offers AI generation first and falls back to offline. You
are offered AI as the recommended way to compose and offline right next to it; nothing is contacted until you accept,
consent for a cloud provider is still recorded first, and the offline fallback is always announced with its reason. There
is no automatic switch from one provider to another, and a request whose outcome is uncertain is never resent by itself.

**Start screen (MG-586).** When the studio starts with no song open, a start screen offers **Compose with AI
(recommended)**, **Compose offline** and **Open recent** (up to 8 songs), with the connection state in words. Compose with
AI starts the AI connection flow; until a connection flow is installed it says that no AI provider is set up and keeps
Compose offline one key away (Alt+O). Choosing offline is announced and remembered for you (`ai/onlineOffer/choice`);
**Don't show this again** (`ui/startScreen/dontShowAgain`) skips the screen on later starts, and File > Start screen...
brings it back. Escape closes it without choosing anything. Every choice works with the keyboard alone.

For the full reference of every provider layer, see [provider operations](provider-operations.md). For what each
provider says it keeps, see the [provider privacy notice](provider-privacy-notice.md).

## Local or cloud

| | Offline (native algorithms) | Local server on this computer | Claude (Anthropic API) | Approved server on another computer |
|---|---|---|---|---|
| **Where requests go** | Nowhere. No request exists. | The server at a loopback address on this computer, for example `http://127.0.0.1:1234`. | `https://api.anthropic.com`, over the internet. | The HTTPS host you added to the allowlist. |
| **Asked first** | Never needed. | Not by default, because the request does not leave the computer. Tick **Ask before contacting model servers on this computer** in the Models panel (*AI providers > Setup*) to be asked every time. | Always, for that destination and model, before the first request. | Always, for that destination and model. |
| **Money** | None. | None charged by MidiGenesis or the server. Requests and tokens are still counted against your budget limits. | Billed by Anthropic to your account. MidiGenesis estimates cost only from prices you enter; without a price the cost is shown as unknown, never as zero. | Whatever that server's operator charges. MidiGenesis does not know. |
| **Kept by the receiver** | Nothing is sent. | Whatever the server's own settings keep, on this computer. A local server can still forward requests elsewhere; MidiGenesis cannot see that. | What Anthropic states in its own terms (quoted in the privacy notice). MidiGenesis cannot verify it. | Unknown to MidiGenesis. |
| **When it fails** | Native errors only. | The task fails with the reason. A rate or spend limit, or overload, pauses the work until you decide. | Same as local; a rejected key moves to your next key-file account only if you set one up. | Same as local. |
| **Saved by MidiGenesis** | The musical work in your workspace project. | The same, plus counts, fingerprints and outcomes of every request (no prompt or answer text unless you switch transcripts on). | The same as local. | The same as local. |

What is the same for all of them: requests go through one shared pipeline (validation, audit, privacy redaction,
budget, consent, guarded transport). There is no silent switch from one provider to another, and when a provider cannot
be used the studio continues offline only with a message that says so and why (never silently). Model answers are not reproducible: sending the same request again can give a
different answer, for Claude and local models alike.

## Two composer surfaces

MidiGenesis has two places where roles compose. They save differently.

- **Composer session panel** (the older dock described in the [composer session guide](tutorial.md#composer-session-panel-mg-221)). It runs
  in memory. Its staged changes live only in the running studio until you approve them; an approval then becomes one
  version of the song. It works without a workspace project.
- **Song session of a workspace project** (Round 3). Everything below in "Modes", "What is saved and when" and
  "Interrupted work" applies here. The plan, tasks, requests, answers, candidates and decisions are stored in the
  project before you see them, and survive closing the app or a crash. You need a workspace project open; features
  that need one (run policy, session controls, cost view, offline fallback, transcripts) say so when none is open.

## Modes

You choose a mode for each song session. The run policy panel shows, before you apply it, exactly what agents may do.

- **Guided.** Every plan and every proposed change needs your approval. No task starts before you approve the plan,
  and a task with a stored candidate is not completed without your decision on it. Only an approved change modifies
  the song, as your own commit against the version the candidate was prepared on.
- **Collaborative.** The session always works on a draft branch, never on main. You approve the plan and a list of
  milestones. Inside an open milestone, a valid result prepared on the current draft version is placed on the draft
  automatically (locks are checked again); anything else waits for you. Main changes only when you merge, after every milestone is approved.
- **Autonomous.** Nothing happens before your explicit start, which records the limits (requests, elapsed time and cost)
  and what happens to results (place valid results on the draft, or hold everything for you). Before every provider
  request the limits are checked; when one is reached, no further task starts. Results go to the draft branch only.
  Main changes only when you promote the draft.

In every mode locks always apply, agents never write main, and nothing is sent without consent where consent is
required. Changing the run policy applies to future tasks only: tasks already running, waiting for review or uncertain
keep the policy they started under. Applying a policy never sends a request, starts a task or changes the song.

The session controls are **Start**, **Pause**, **Resume**, **Cancel run** and **Save & close**, each reachable by keyboard
(Alt plus the underlined letter) and with an accessible name. Each one tells you when it is
not available and why. Save & close stops new work, saves a checkpoint of the session branch and records what was
still open. Reopening never starts or resumes anything by itself: you resume explicitly.

## Routing roles to providers

Each of the 20 composer roles can run offline or use a provider profile (a saved choice of provider, server and model,
with an opaque id such as `pp_1a2b3c4d5e6f7a8b`; it never contains a key, e-mail address or path).

- **Precedence:** a per-task choice wins over a per-role choice, which wins over the default.
- **Offline-only roles:** the revision specialist, the reviewer and the coordinator never consult a model. Routing one
  of them to a provider is refused (`routing.role_offline_only`).
  The revision specialist's patches are deterministic seeded regenerations of the flagged bars with the track's own
  engine, kept only when a re-measure shows the finding shrank; it does not edit notes directly (see the
  [design record](https://github.com/Coastrnaut/MidiGenesis/blob/4dfaf356b78affcf3ca07da1acbfccd75ec0a216/docs/lab/design/orchestration/revision-specialist.md)).
- **No substitution:** if the chosen profile is missing or unavailable, the task fails with the reason
  (`routing.profile_missing`, `routing.profile_unavailable`). Nothing is sent and no other provider, remote or offline,
  is used instead.
- **Recorded:** every dispatch records the profile, the requested model and the model the provider reported.

**Tools a model may call.** When a role uses Claude or a local Qwen model, it can be offered a small, curated set of
MidiGenesis musical tools for that role, never the whole registry. The table currently gives each role at most 16
tools, and the provider bridge refuses more than 20 strict tools in any request. Tools are only of three kinds:
read the song, analyze it, or propose a change. A proposal is stored as a candidate on a new draft branch for you to
review; it never changes the song by itself. There are no shell, file, network or code tools. Roles that never consult
a model get no tools.

**Tool sets by kind of role (MG-611).** Generation roles (melody, harmony, rhythm, bass, percussion, counterpoint,
orchestrator, expression, transition, music theorist) read the part they work on, draft material with the generation
tools of their domain and stage a change with the propose tool; planning roles (lead composer, form, genre) use the
arrangement and MGL tools and propose plan revisions; analysis roles (critic and the analysts) read and measure and
never propose. Every provider role gets a draft check that applies the same validation the session will. In a composer
session, including the AI song flow, a role whose provider supports tools works through a short tool loop (at most 4
provider calls per role, within the session budget) when "Let the AI use musical tools" is ticked (the default); this
makes more requests, about twice the cost. Switch it off for the session, or per role in the Roles panel. The full
table with the reason for each role is in [Role tool sets](../../../../tests/resources/generated/engineering/rounds/round4/role-toolsets.md).

**Using the tools, step by step (MG-611).**

- **When tools are used.** Only with a provider that supports tool use: Claude, or a local model that reports tool use
  (LM Studio states this per model when the studio detects it; the provider parameters show it as "Tool use"). With
  any other provider, or offline, roles answer with a single request as before, and the switches below change nothing.
- **AI song flow.** "Compose with AI steps" uses tools whenever the connected model supports them. Before the roles
  start, the step says so with its request budget: up to 32 provider calls for the generation, shared fairly between the roles that may use the provider, with the cost note
  "more requests, about 2x the cost". The spend limit of your connection still applies.
- **Composer session.** The Composer session panel (AI composer, Session tab) has "Let the AI use musical tools" in
  "Budgets and provider", ticked by default; it only matters when "Use the selected provider" is ticked too. Every tool
  turn counts against "Provider calls".
- **Roles panel.** In Role settings (View > Roles > Role settings, or the AI roles group of the Panels tab), each role
  has "Offer the role's curated musical tools (propose only)". It is ticked when you pick a provider that supports
  tools and unticked for offline; the note under it repeats the cost (about 2x). Untick it and choose "Save for this
  song" to switch tools off for that role in every session of the song.
- **The draft check.** Before a role gives its answer or stages a change, it is told to check the draft with the draft
  check tool and fix every issue reported. The check runs the same MGL dry run and lock check as the session (and, if
  asked, compares a metric family with and without the change); it stores and changes nothing.
- **Proposals and locks.** The propose tool only stages the change: it waits for your approval (in the Approvals tab or
  the session's staged changes) like any other candidate. A change that touches a locked track, chord or note is
  refused and nothing is staged. Analysis roles are never offered the propose tool.

## Task map

A song session's plan is a dependency graph of tasks, not 20 separate chats. Each task has a kind, a region (the whole
song or one section's bars) and the role that performs it:

| Stage | Task kind | Role | Waits for (when regions overlap) |
|---|---|---|---|
| Lead plan | form | form specialist | nothing |
| Foundation | harmony | harmony specialist | form |
| Foundation | motif | melody specialist | form, harmony |
| Track and section work | bass | bass specialist | harmony, motif |
| Track and section work | rhythm | rhythm specialist | form |
| Orchestration | orchestration | orchestrator | harmony, motif, bass, rhythm |
| Expression | expression | expression specialist | orchestration |
| Review | review | reviewer (offline only) | expression |

Form, harmony and motif cover the whole song; bass, rhythm, orchestration and expression get one task per section;
review covers the whole song. A task becomes ready only when all its prerequisites have succeeded. A graph that would
contain a cycle is refused. The progress map shows each task's real state; no progress is invented.

This table is the plan of a song session. "Compose with AI steps" adopts the plan and then runs its own list of 13 roles, in
which the harmony, percussion, counterpoint and expression specialists are not included (MG-3517). Its last message names them.

## Consent

- **When you are asked:** before the first request to Claude or to any server on another computer, and also to a local
  server if you ticked **Ask before contacting model servers on this computer**. Status checks and model lists count
  as requests too.
- **What you allow:** one destination and one model, for this session (forgotten when MidiGenesis closes) or
  persistently. The consent dialog defaults to deny.
- **Revoking:** the request in flight is cancelled and queued requests never start. Granting again does not restart the
  refused work; you start it again yourself.
- **Never on your behalf:** reopening a project, resuming a task, switching a task to another provider or choosing
  "retry" never grants consent. Only your answer in the consent dialog does. A request chain for a provider that
  needs consent but has no way to ask is refused before anything is sent (`factory.consent_missing`).
- **Seeing the payload:** in the provider studio, **Show the payload before sending** shows the exact bytes. **Send this
  payload** approves those bytes for one request only; if anything differs at the moment of sending, nothing is sent
  (`payload.mismatch`).

## Cost

- **Prices are yours.** MidiGenesis ships no prices. Enter per-million-token prices from your provider's pricing page.
  Without a price, cost is shown as unknown. With a cost limit set in a workspace project, a request with an unknown
  price is refused; the older in-memory budget asks for your approval instead.
- **No price, no silent send.** A request to a billable model (Claude, or a compatible server that is not on this
  computer) whose model has no input and output price is refused before sending with `budget.price_missing`; nothing is
  sent and nothing is retried. Tick "Send to a billable model without a price" in Provider studio (Cost and budget) to
  allow such requests on purpose; the setting is saved, off by default, and each request it lets through is marked
  `approved-unpriced` with an unknown cost. A local LM Studio server on this computer is not billable.
- **The check before sending is an estimate.** Limits are checked against a preflight estimate: an input estimate from
  the length of the text (about one token per two characters, not a count from the provider), the full output limit
  and, with a price, the cost of both. The provider can count more input tokens than the estimate (up to about 20 % more
  in the recorded MG-286 Claude run), so a limit can be passed by that much.
- **Reserve before sending.** With a workspace project, every attempt first reserves its preflight estimate (one
  request, the input estimate, the full output limit and, with a price, the estimated cost) in the project, in one save.
  If any session or role limit could be crossed, the attempt is not sent (`budget.persistent_refused`). If the
  reservation cannot be saved, nothing is sent either (`budget.persistent_unavailable`).
- **Settle after the answer.** The recorded spend uses the usage the provider reports, priced with your prices; it
  replaces the reservation. Without reported usage, an attempt that was sent stays charged at its reservation.
- **Cost and token view.** It lists every attempt of a budget period with where each number comes from (reported by the
  provider, or the reservation as an estimate) and the remaining caps per session, role and provider. Totals that
  include an unknown cost are lower bounds. Restarting the app or switching provider does not reset it; only an
  explicit renewal opens a new period, and the old period stays listed.
- **Estimates only.** Your provider's own console is the authoritative bill.

## What is saved and when

This is the actual behaviour of a song session in a workspace project.

| Moment | What is stored in the project | What you see |
|---|---|---|
| You assign a task to a role and provider | The assignment, in the task's assignment history | The task with its provider profile |
| Before a request is sent | The request intent, its budget reservation and a journal entry, in one save; if saving fails, new requests pause (`ws.journal.persistence`) | Nothing is sent until this save succeeds |
| The request is sent | A dispatch mark, saved before the request leaves | The task is running |
| A tool-loop turn | A record before every model turn and after every answer; each tool call is bracketed by start and result records | Progress of the tool loop |
| A valid answer arrives | The candidate (the complete proposed version), the proposal, usage and the task's waiting-for-review state, in one save | The candidate appears only after this save |
| An answer fails validation | The failure code and usage only; no answer text | The task failed with the code |
| You approve, reject or revise | One decision record and event; an approved change is your commit against the candidate's base version, refused if the song changed meanwhile (`ws.service.stale`) or a lock is touched | The new version, or the reason it was refused |
| Every 10 seconds while there are unsaved changes | A checkpoint (default interval; 2 to 60 seconds) | Nothing; work survives a crash up to the last checkpoint |
| Save & close | New work paused, a close checkpoint, and the list of open tasks | The session closed |
| The app stops while a request is out | Nothing more; on reopen the dispatched request is marked uncertain and stays charged at its reservation | See "Interrupted work" |
| You reopen the project | Recovery marks running tasks interrupted or uncertain; it sends, retries and resumes nothing | The resume overview |

Prompt and answer text is not stored unless you switch encrypted transcripts on (Tools > Transcripts, off by default).
Deleting transcripts never deletes musical work, versions, candidates or the audit record of each request.

## Interrupted work

When you reopen a project with unfinished provider work, nothing is sent. The resume overview lists, each with the
choices that apply:

- **Requests with an unknown outcome** (sent, but no answer was saved). The provider may already have processed and
  billed it. You can retry it only after confirming the possible duplicate charge (`ws.toolloop.confirmation` refuses a
  retry without that confirmation), or abandon it. A retried request is a new answer that may differ from the lost one.
  Agents cannot decide this for you (`ws.toolloop.not_permitted`).
- **Interrupted tool loops.** They resume from their last saved step. Saved answers and tool results are reused, so only
  turns that were never answered are requested again. A tool that can change the project (propose) is never run
  twice; if its result was lost, the model is told so instead.
- **Provider pauses** (rate limit, spend limit, overload). The pause is stored and stays pending until you choose: wait
  and retry with the same provider (a new, counted attempt), continue offline, switch to another provider (after its
  consent), or cancel. Only you can resolve a pause, once.
- **Continue offline.** After a provider failure, the composer offers to continue unfinished tasks with the native
  algorithms. It is an offer only, blocked while a request of that task has an unknown outcome.
- **Provider handoff.** You can move a role's unfinished tasks to another provider or offline. The preview shows what
  the new provider would work from (the stored task context, never an earlier provider conversation), which tasks stay
  (done, in progress, unknown outcome, offline-only role) and the remaining budget. Applying rechecks consent and
  budget. Nothing is sent and no task is restarted by the handoff itself.
- **Exhausted budget.** Renewing opens a new budget period with limits you set; earlier spending stays visible.

## What real runs have shown

These are the recorded real provider runs through this pipeline on 2026-12-01, with the owner's approval and a hard
spending cap. They are pipeline checks, not quality evaluations.

- **Smoke run (MG-496).** One request plan per provider: Claude (`claude-opus-5-5`) needed one repair turn and was then
  accepted; the local `qwen/qwen3.8-27b` server was accepted on the first request. Both plans were validated, composed
  to MIDI, and an offline replay of the recorded answers reproduced the MIDI byte for byte. One fixed brief, one run per
  provider. Evidence: `.autonomy/evidence/MG-496/real-notes.md`.
- **Crash and resume (MG-494).** A bass specialist tool loop was killed twice on purpose, with each provider. After
  reopening, nothing was sent until a person retried the unknown turn with the duplicate-charge acknowledgement; an
  agent's attempt to decide was refused. The resumed loop reused the saved first turn and tool result and re-sent only
  the lost turn. Neither model called the propose tool, so the "lost proposal" path was not exercised by a real model.
  Evidence: `.autonomy/evidence/MG-494/real-notes.md`.
- **Plan only versus tool use (MG-375).** A reduced comparison: 7 of the 140 windows of a five-minute study went to the
  provider, the rest were composed natively. Claude made 0 tool calls when offered three read-only evaluation tools
  (the definitions added about 630 input tokens per request); Qwen made 13 tool calls in 15 requests. Because so few
  windows came from the provider, the metric differences do not isolate an effect of tool use. Evidence:
  `.autonomy/evidence/MG-375/real-notes.md`.

Mock providers in tests are labelled "protocol test, not a real model" and are never reported as model results.

## Limitations

- The guide describes main as of 2026-12-01. Per-edit undo changes (MG-342 amendment) are not covered here.
- Cost figures are local estimates from your prices; MidiGenesis cannot see your provider's bill.
- What a provider or a local server keeps is outside MidiGenesis's control; the privacy notice quotes the providers'
  own statements and says what is unknown.
- The real runs above are single, small runs; they show that the pipeline works with both providers, not how good the
  music is.

## Related guides

- [Provider operations](provider-operations.md): every pipeline layer, budgets, failover, audit, transcripts and resume
  in reference depth, including [resume after an interruption](provider-operations.md#resume-after-an-interruption-mg-494).
- [Provider privacy notice](provider-privacy-notice.md): recipients and what each provider says it keeps.
- [Composer session panel](tutorial.md#composer-session-panel-mg-221): the older in-memory session dock.
- [Workspace command line](workspace-cli.md): workspace projects from the command line.
- [API and MCP setup](../mcp/host-configuration.md#api-and-mcp-setup): enabling providers and the MCP tool server.

## Source facts

Each row names where the statement is implemented and a test that covers it (checked by
`mg_repo_check guide-facts --guide ai-composer`, CTest `docs.guide_ai_composer`).

| Claim | File | Symbol | Test | Code |
|---|---|---|---|---|
| One rule decides whether consent is required | `include/midigenesis/ai/consent_policy.h` | `consentRequired` | `tests/unit/test_consent_policy.cpp::ruleTable` | - |
| Loopback servers are exempt by default and can be required | `include/midigenesis/ai/consent_policy.h` | `LoopbackConsent` | `tests/qt/test_consent_gate.cpp::defaultPolicyKeepsLoopbackExemption` | - |
| The Models panel offers the local consent setting | `src/gui/panels.cpp` | `Ask before contacting model servers on this computer` | `tests/qt/test_consent_gate.cpp::policyPersistsAndCapabilitiesAgree` | - |
| A chain needing consent without a way to ask is refused | `src/qt/provider_factory.cpp` | `factory.consent_missing` | `tests/qt/test_provider_factory.cpp::realClaudeWithoutConsentSourceIsRefused` | `factory.consent_missing` |
| Revocation is final; regranting does not restart work | `include/midigenesis/qt/consent.h` | `class ConsentGatedProvider` | `tests/qt/test_consent_gate.cpp::revocationIsFinalEvenAfterRegrant` | - |
| Resuming never grants consent | `include/midigenesis/orchestration/resume_routing.h` | `ResumeRouter` | `tests/qt/test_consent_gate.cpp::resumeNeverReauthorizes` | `orch.resume.consent` |
| The consent dialog defaults to deny | `src/gui/consentdialog.cpp` | `ConsentDialog::ConsentDialog` | `tests/gui/test_consent_dialog.cpp::showsEverythingAndDefaultsToDeny` | - |
| An approved payload is sent byte for byte; a changed one is refused | `src/qt/payload.cpp` | `payload.mismatch` | `tests/qt/test_payload_inspector.cpp::changedPayloadIsRefused` | `payload.mismatch`, `payload.not_approved` |
| Every request passes one factory pipeline | `include/midigenesis/qt/provider_factory.h` | `validation -> audit` | `tests/qt/test_provider_factory.cpp::layerOrderClaudeFullChain` | - |
| Guided mode needs plan and patch approval | `include/midigenesis/orchestration/guided_mode.h` | `class GuidedMode` | `core.guided_mode` | - |
| Collaborative mode works on a draft with milestones | `include/midigenesis/orchestration/collaborative_mode.h` | `class CollaborativeMode` | `core.collaborative_mode` | - |
| Autonomous mode records limits at an explicit start | `include/midigenesis/orchestration/autonomous_mode.h` | `AutonomyLimits` | `core.autonomous_mode` | `orch.auto.not_started`, `orch.auto.limit` |
| Autonomous result handling: stage valid or hold all | `include/midigenesis/orchestration/autonomous_mode.h` | `AcceptancePolicy` | `test_autonomous_sqlite` | - |
| Run policy changes apply to future tasks only | `include/midigenesis/orchestration/run_policy.h` | `class RunPolicyService` | `tests/gui/test_run_policy_panel.cpp::boundariesMilestonesFutureOnlyReopen` | - |
| Session controls and save & close | `include/midigenesis/orchestration/session_controls.h` | `saveAndClose` | `tests/gui/test_session_controls_bar.cpp::lifecycleCloseReopen` | - |
| Routing precedence task > role > default | `include/midigenesis/orchestration/routing.h` | `enum class RouteSource { Default, Role, Task }` | `tests/unit/test_role_routing.cpp::precedenceAndSources` | - |
| Offline-only roles cannot be routed to a provider | `src/orchestration/routing.cpp` | `mayUseProvider` | `tests/unit/test_role_routing.cpp::defaultAppliesOnlyToProviderRoles` | `routing.role_offline_only` |
| A missing or unavailable profile fails without substitution | `src/orchestration/routing.cpp` | `routing.profile_missing` | `tests/unit/test_role_routing.cpp::unavailableFailsSafelyWithoutSubstitution` | `routing.profile_missing`, `routing.profile_unavailable` |
| Revision specialist, reviewer and coordinator never consult a model | `src/orchestration/roles/role.cpp` | `"coordinator", "Coordinator"` | `tests/unit/test_role_routing.cpp::tableValidation` | - |
| At most 16 tools per role in the curated table | `include/midigenesis/orchestration/role_tools.h` | `kMaxRoleTools = 16` | `core.role_tools` | - |
| A tool-capable provider runs a role through a bounded tool loop | `src/orchestration/roles/role.cpp` | `class LoopBudgetGuard` | `core.role_tool_use` | - |
| A tool loop makes at most 4 provider calls per role by default | `include/midigenesis/orchestration/role_tool_session.h` | `kDefaultRoleToolTurns = 4` | `core.role_tool_use` | - |
| At most 20 strict tools per request | `include/midigenesis/ai/toolloop.h` | `kMaxStrictTools = 20` | `tests/unit/test_mcp_role_tools.cpp::allRoleSetsValidate` | - |
| Tool classes are read, analyze and propose; propose only stages | `include/midigenesis/mcp/role_tools.h` | `classifyTool` | `tests/unit/test_mcp_role_tools.cpp::toolLoopStagesProposalOnly` | - |
| A tool not offered never runs | `include/midigenesis/mcp/role_tools.h` | `buildRoleClientTools` | `tests/unit/test_mcp_role_tools.cpp::notOfferedToolNeverRuns` | - |
| The composer session's tools switch is on by default with its cost note | `src/gui/composer_session.cpp` | `Let the AI use musical tools` | `tests/gui/test_composer_role_tools.cpp::toolsSwitchDefaultsOn` | - |
| Switched off, a session sends no tools | `src/gui/composer_session.cpp` | `params_.useTools` | `tests/gui/test_composer_role_tools.cpp::switchedOffSendsNoTools` | - |
| The Roles panel switch follows the provider and shows the cost note | `src/gui/role_config_panel.cpp` | `Offer the role's curated musical tools (propose only)` | `tests/gui/test_composer_role_tools.cpp::rolesPanelDefaultsAndNote` | - |
| The draft check validates and lock-checks without storing anything | `src/orchestration/song_tools.cpp` | `song.check_draft` | `core.role_tool_use` | - |
| A proposal touching locked material is refused and nothing is staged | `src/orchestration/song_tools.cpp` | `touching locked material` | `core.role_tool_use` | - |
| Task kinds map to roles | `src/orchestration/tasks/task_dag.cpp` | `roleForTaskKind` | `core.orchestration_tasks` | - |
| Prerequisite kinds of each task kind | `src/orchestration/tasks/task_dag.cpp` | `prerequisiteKinds` | `core.orchestration_tasks` | - |
| The song plan per section | `include/midigenesis/orchestration/task_dag.h` | `planSongDag` | `core.orchestration_tasks` | - |
| Budget reservation refused before sending | `src/workspace/provider_budget.cpp` | `budget.persistent_refused` | `tests/workspace_qt/test_provider_budget_sqlite.cpp::twoHandlesCannotOverspend` | `budget.persistent_refused` |
| A billable request without a price is refused unless the person allows it | `src/ai/keys/budget.cpp` | `kPriceMissingCode` | `core.budget_price_missing_admission` | `budget.price_missing` |
| The spend preflight is an estimate, not a provider count | `include/midigenesis/ai/budget.h` | `kPreflightEstimateLabel` | `core.budget_estimate_vs_recorded` | - |
| No send when the reservation cannot be saved | `src/workspace/provider_budget.cpp` | `budget.persistent_unavailable` | `core.provider_budget_standalone` | `budget.persistent_unavailable` |
| Renewal opens a new budget period | `include/midigenesis/workspace/provider_budget.h` | `renewSession` | `tests/workspace_qt/test_resume_routing_sqlite.cpp::retryChainAndRenewalOnFile` | - |
| The cost and token view reads stored rows only | `include/midigenesis/workspace/cost_token_view.h` | `costTokenView` | `core.cost_token_view` | - |
| The cost view survives reopening | `src/gui/cost_token_panel.h` | `class CostTokenPanel` | `tests/gui/test_cost_token_panel.cpp::showsLedgerAcrossReopen` | - |
| Request intent and reservation saved before sending | `include/midigenesis/workspace/request_journal.h` | `recordIntent` | `core.workspace_intent_standalone` | `ws.journal.persistence` |
| A result is available only after its receipt is saved | `include/midigenesis/workspace/request_journal.h` | `recordReceipt` | `core.workspace_receipt_standalone` | - |
| Recovery marks dispatched requests uncertain and sends nothing | `include/midigenesis/workspace/request_journal.h` | `recover()` | `core.workspace_inflight_standalone` | - |
| Interrupted attempts stay charged after restart | `include/midigenesis/workspace/provider_budget.h` | `class ProviderBudgetLedger` | `tests/workspace_qt/test_provider_budget_sqlite.cpp::interruptedAttemptsRecoverAsUncertain` | - |
| Durable tool loop records every step | `include/midigenesis/workspace/durable_tool_loop.h` | `runDurableToolLoop` | `tests/workspace_qt/test_resume_routing_sqlite.cpp::toolLoopResumesAfterReopenAtEveryPoint` | - |
| An unknown turn needs the person and the charge acknowledgement | `include/midigenesis/workspace/durable_tool_loop.h` | `resolveUnknownTurn` | `core.resume_routing_standalone` | `ws.toolloop.confirmation`, `ws.toolloop.not_permitted` |
| Checkpoint every 10 seconds by default | `include/midigenesis/workspace/checkpoint_scheduler.h` | `kDefaultCheckpointIntervalMs = 10000` | `core.workspace_checkpoint_standalone` | - |
| Approval is a commit against the base version; stale is refused | `include/midigenesis/workspace/document_bridge.h` | `approve(` | `core.workspace_document_bridge_standalone` | `ws.service.stale` |
| The resume overview is read-only | `include/midigenesis/orchestration/resume_routing.h` | `resumeOverview` | `core.resume_routing_standalone` | - |
| Provider pauses are stored and resolved by the person | `include/midigenesis/workspace/provider_pause.h` | `class ProviderPauseLog` | `tests/workspace_qt/test_provider_budget_sqlite.cpp::pendingPauseSurvivesRestart` | `ws.pause.not_authorized` |
| Continue offline is an offer chosen by the person | `include/midigenesis/orchestration/offline_fallback.h` | `chooseOffline` | `tests/gui/test_offline_fallback_panel.cpp::listChooseAndReopen` | - |
| Provider handoff previews then applies with consent and budget rechecks | `include/midigenesis/orchestration/provider_handoff.h` | `applyHandoff` | `tests/gui/test_provider_handoff_dialog.cpp::previewConsentApplyReopen` | `orch.handoff.consent`, `orch.handoff.budget` |
| Failover pauses on rate and spend limits | `include/midigenesis/ai/failover_policy.h` | `decideFailover` | `core.failover_policy_standalone` | - |
| The legacy composer panel stages in memory until approval | `src/gui/composer_session.h` | `class ComposerSessionService` | `tests/gui/test_composer_session.cpp::offlineJourneyFromPlan` | - |
| Transcripts are off by default and deletion keeps music | `src/gui/transcript_controls.h` | `class TranscriptControlsDialog` | `tests/gui/test_transcript_controls.cpp::deletionKeepsSongCandidateHistoryAndAudit` | - |
