# RP-177 opportunities, theme B: LLM agents, tool use, verification, reliability and cost

Tree read: 9299b8e3 (research/paper worktree; src/ and include/ identical to 8bd65cb9, checked with git diff --stat)
RP-176 reread files read: none present (docs/lab/paper/archive/reread-audit/ held only manifest.json when read, 2026-12-04)
Literature queries: none run; all sources are counted corpus works read from the hash-verified cache listed in docs/lab/paper/archive/reread-audit/manifest.json (pdftotext -layout; 2026-12-04)

Dedup base: docs/lab/round6/ledger-proposal.json (184 features; scopes and acceptance of R6-032, 033, 037, 043, 044,
045, 046, 063, 091-097, 113, 117, 159, 161, 172, 175, 220, 222 read in full) and docs/lab/round6/round6-plan.md
(searched for idempotency, prompt caching, cascade, claim contract, constraint load: no hit beyond MGL formatter
idempotence R6-168).

## B-01 Exactly-once mutating tools: idempotency keys and replayed replies for every state-changing MCP and studio tool

- Theme: B
- Novelty: the experiment backlog handles provider-side retries (R6-045 keeps automatic resend only for rate limits; R6-063 forbids
  resending uncertain provider requests) and stale-base refusal (R6-225), but nothing covers the reverse direction: an
  agent host (Claude Code over MCP, the studio CLI, the in-app tool loop) retrying a tool call whose reply was lost.
  Li 2026 shows that verification alone cannot be exactly-once under late commits and that offering keys cut
  duplicates from 28% to 4%; the second Li study shows idempotentHint-style annotations are descriptions, not a
  deduplication protocol. No experiment-backlog feature adds an operation identity to workspace mutations.
- Sources:
  - arxiv:2609.29095 | p.1 abstract; p.4 Proposition 2; p.19 harness instruction list | C:/GIT/MidiGenesis/docs/lab/pdf/arxiv-2609.29095.pdf | counted | "agents reported success in 90% of the episodes in which they had duplicated"
  - arxiv:2611.23307 | p.1 section 1; p.2 section 2.1 (idempotentHint is a description, not a ledger) | C:/GIT/MidiGenesis/docs/lab/pdf/arxiv-2611.23307.pdf | counted | "Reusing an object identifier has not created an operation-deduplication protocol."
- Code gap: `src/mcp/song_workspace_tools.cpp:106` (9299b8e3) - song.propose takes no operation id; a retried call with
  the same base and score after a lost reply stores a second candidate on a new draft branch.
- Code gap: `src/workspace/workbench_bridge.cpp:69` (9299b8e3) - saveCandidate reuses only an empty leftover draft
  (MG-560); a committed duplicate is not detected.
- Code gap: `src/mcp/tool_registry.cpp:65` (9299b8e3) - idempotentHint is false for every mutating tool and nothing
  backs a retry; (orchestration candidate_store.cpp:87 dedups by result hash inside one task only).
- Change: add an optional `operation_key` (client-chosen, 16..64 chars) to every state-changing MCP tool, studio CLI
  command and in-app tool-loop call that writes to the Song Workspace Service. The service records key -> (argument
  digest, result) in the same transaction as the effect; a repeat with the same key and digest returns the stored
  result with `replayed: true` and changes nothing; the same key with a different digest is refused
  (`ws.op.key_conflict`). The in-app tool loop and the studio CLI attach keys automatically; MCP tool descriptions
  say to reuse the key on retry. Keys live in the workspace (no credentials, no transcripts).
- Acceptance test: an offline MCP stdio harness calls each mutating tool twice with the same key (simulating a lost
  reply) and once more after a planted late delivery of the first request: exactly one new revision/branch/candidate
  per key (event-count delta 1), byte-identical replies apart from `replayed`, 0 duplicates over all mutating tools;
  a key reused with different arguments exits with `ws.op.key_conflict`; the same calls without a key are reported
  as a duplicate census (expected > 0 today, documenting the gap); a kill between effect and reply followed by a keyed
  retry yields one effect (journal replay).
- Size: L (parts: P1 key table in the workspace schema plus service API and kill test, <= 3 h; P2 MCP tool schemas,
  CLI and tool-loop auto-keys, duplicate census harness, <= 3 h)
- Placement: feature backlog proposal
- Dedup: inspected R6-045, R6-063, R6-113, R6-115, R6-225, R6-026 -> new (the experiment backlog covers provider resend and stale bases;
  none gives a tool call an operation identity or tests a lost-reply retry of a workspace write)
- Constraints: C1 ok (no model); C2 ok (MCP stays the Claude Code path); C3 ok (service and schema change, no Qt or network in core); C4 ok (no connection added; fewer accidental writes); C5 ok (no musical content); C6 ok (fully offline harness)
- Risks: schema migration of the workspace store (needs a migration test); key retention growth (bound by age or
  count); agents that change the key on retry still duplicate (Li 2026 reports this as the residual case), so the
  census must keep counting unkeyed duplicates.

## B-02 Constraint-load cap for LLM requests: move engine-enforceable brief constraints out of the model's joint obligation

- Theme: B
- Novelty: two independent read works show that joint satisfaction of k constraints collapses multiplicatively
  (Vasileva 2026: 41% per constraint at k=8 gives 5.7% all-satisfied; pre-generation planning does not move the
  threshold) and that the same holds for musical constraints (Liu and Tang 2026: 0.630 at k=1, 0.044 at k=4). The
  product today asks the model for the whole MGL plan, including tempo, metre, key and section lengths, in one
  request and then announces divergences. The experiment backlog re-checks constraints after the fact (R6-017) and repairs them
  offline (R6-037, R6-091); no feature reduces what the model must satisfy jointly. The proposed lever is the only one
  both papers leave open without training: enforce some constraints outside the model.
- Sources:
  - arxiv:2608.12426 | p.1 abstract (k=8: 41% per constraint, 5.7% all); p.9 deployment implications (90% target: most models 1-2 constraints) | C:/GIT/MidiGenesis/docs/lab/pdf/arxiv-2608.12426.pdf | counted | "pre-generation planning does not move the threshold at all"
  - doi:10.48550/arxiv.2609.23665 | p.1 abstract and Figure 1 (all-satisfied rate against k) | C:/GIT/MidiGenesis/docs/lab/pdf/2609.23665.pdf | counted | "satisfies 0.630 of single-constraint items but only 0.044 of four-constraint ones"
- Code gap: `src/orchestration/llm_song_plan.cpp:312` (9299b8e3) - one user turn carries the full brief and asks for
  the complete plan; every stated brief attribute is a model obligation.
- Code gap: `src/orchestration/llm_song_plan.cpp:483` (9299b8e3) - tempo and metre from the model are compared with the
  brief and announced as divergences instead of being fixed before the request.
- Change: an obligation counter classifies each brief attribute as engine-enforceable (tempo, metre, key and mode,
  section order and bar counts, target length, final cadence target) or model-required (melodic idea, harmony
  choice, arrangement character). Engine-enforceable attributes are written into a locked MGL header and section
  skeleton that the request presents as fixed (the model fills only the open slots), and the compiler keeps the
  locked fields when it loads the reply (a reply that changes them is a lint error, not a divergence). The request
  records `open_obligations` (count and list) in the plan record; a policy cap (default 3, configurable) splits a
  plan with more open obligations into sequential section-level requests.
- Acceptance test: offline on the 24 R6-004 briefs: (a) the obligation counter is deterministic and matches a
  hand-built answer key on all 24; (b) every request built carries `open_obligations` <= the cap; (c) with a scripted
  mock reply that ignores every header field, the realised song meets 100% of engine-enforceable brief attributes
  (today: divergence announced), checked by the R6-007 adherence fields; (d) a reply that edits a locked header field
  is rejected with a lint code. Optional non-blocking paid arm (needs an owner cap): all-satisfied rate of Claude and
  Qwen plans with and without the skeleton on the same briefs.
- Size: L (parts: P1 obligation counter, classification table and answer key, <= 2 h; P2 locked skeleton in the plan
  request and compiler lock check, <= 3 h; P3 section-level split above the cap, <= 3 h)
- Placement: feature backlog proposal
- Dedup: inspected R6-017, R6-053, R6-054, R6-091, R6-141, R6-142, R6-229 -> new (those measure or re-check adherence
  after generation; none changes what the model is asked to satisfy or caps it)
- Constraints: C1 ok (no training; deterministic enforcement); C2 ok (same official API and loopback Qwen paths); C3 ok (counter and skeleton in Qt-free orchestration and MGL); C4 ok (no new connection; offline route unchanged); C5 ok (no reference songs); C6 ok (mock and offline acceptance; paid arm optional)
- Risks: a locked skeleton can narrow musical options the model would have chosen well (record the off-target effect
  with R6-053 metrics); Vasileva 2026 measured text constraints, so the musical transfer rests mainly on Liu and Tang;
  section-level splitting adds requests and cost (count them in the plan record).

## B-03 Cache-stable request layout and explicit prompt-cache breakpoints for Claude role and plan requests

- Theme: B
- Novelty: the audit already stores cache creation and read tokens (R6-043 notes this), but the Claude request
  builder never marks a cache breakpoint, and no feature checks that the static part of a request (tool definitions,
  system prompt, kit text) stays byte-identical across turns and roles. Lumer et al. 2026 measured 41-80% lower cost
  on multi-turn agent sessions with caching and found that placing dynamic content last and excluding dynamic tool
  results gives more consistent gains than caching everything; Kapoor et al. 2024 argue that agent results are not
  interpretable without their cost. This is a cost and latency lever for the multi-turn role tool loop and repair
  turns, not covered by any experiment-backlog id.
- Sources:
  - arxiv:2601.06007 | p.1 abstract (41-80% cost, 13-31% TTFT); p.5 section 5.1 strategic cache boundary control | C:/GIT/MidiGenesis/docs/lab/pdf/arxiv-2601.06007.pdf | counted | "naive full-context caching, which can paradoxically increase latency"
  - arxiv:2407.01502 | p.1-2 contributions 1 and 2 (cost-controlled evaluation; accuracy-cost Pareto) | C:/GIT/MidiGenesis/docs/lab/pdf/arxiv-2407.01502.pdf | counted
- Code gap: `src/qt/claude.cpp:71` (9299b8e3) - buildMessagesBody sends tools, system and messages without any
  cache_control breakpoint.
- Code gap: `src/orchestration/role_context.cpp:97` (9299b8e3) - the role context carries the base revision token and
  content revision; where such volatile fields land in the prompt decides whether the prefix can be reused.
- Change: (1) a request-layout rule for every provider request class: tools (sorted, frozen per role tool-set
  version) -> system (frozen kit text, no ids, dates or revision tokens) -> messages, with all volatile fields
  (revision tokens, brief, song summary, tool results) after the last breakpoint; (2) the Claude request builder sets
  cache breakpoints after the tool list and after the system prompt (at most 4 per request, per the official
  Messages API); (3) a governance check renders every request class from fixtures and fails when the static prefix
  differs between two turns or two sessions; (4) the cost view reports cache read share per request class. Local
  Qwen requests keep the same layout (LM Studio prefix reuse is a free side effect, not a claim).
- Acceptance test: offline: for each request class (plan, plan repair, role tool loop turns 1..n, critic,
  commentary), the bytes of tools+system are identical across all scripted turns and across two sessions with
  different songs (0 differing classes); a planted timestamp in a system prompt makes the governance check fail with
  the class named; the built Claude body carries breakpoints exactly where specified (golden JSON); a report lists,
  per class, the estimated static-prefix token count against the model's minimum cacheable length so classes below it
  are named, not assumed cached. Optional non-blocking paid arm (owner cap): cache_read_input_tokens > 0 from turn 2
  of a role tool loop and the cost difference against the same script without breakpoints.
- Size: M (parts: layout rule plus Claude breakpoints plus prefix-stability governance test, about 3 h)
- Placement: feature backlog proposal
- Dedup: inspected R6-043, R6-044, R6-063, R6-113, R6-117 -> new (R6-043 records cache tokens; none places breakpoints
  or tests prefix stability)
- Constraints: C1 ok (no model work); C2 ok (official Messages API feature); C3 ok (change in src/qt provider layer and Qt-free prompt assembly, no network in core); C4 ok (no new connection; the provider-side cache lifetime must be named in the privacy summary, as src/ai/privacy.cpp:454 already does for schema caching); C5 ok; C6 ok (offline acceptance, paid arm optional)
- Risks: short system prompts may fall under the minimum cacheable length and gain nothing (the report names them);
  caches are model-scoped, so a pinned model change (R6-044) or a cascade (B-05) forfeits reuse; moving volatile
  fields can change prompt behaviour, so prompt version ids must change and stored digests stay comparable.

## B-04 Measure-then-claim contract: role results state measurable claims that the product checks before showing "done"

- Theme: B
- Novelty: role results carry a free-text summary shown with a disclaimer, and critic diffs carry an `expected` effect
  that is only length-checked; nothing measures whether the claimed effect happened. Rodrigues et al. 2026 show that
  enforcing measure-then-claim cut silent failures from 14.1% to 3.2% and that the claim contract, not the feedback,
  caused it; Advani 2026 shows LLM judges cannot detect false success (AUROC <= 0.65) while state-based checks can.
  R6-159 marks unsupported statements in critique commentary by splitting free text; R6-045 checks requested form
  after a plan; R6-092 checks a finished autonomous loop against state. None gives role tasks a structured claim
  vocabulary that the ingester measures, nor reports claim precision per provider.
- Sources:
  - arxiv:2611.10063 | p.1 abstract (98% claimed completion, 14.1% silently wrong; measure-then-claim 3.2%, claim precision 64% to 96%; ablation attributes it to the claim contract) | C:/GIT/MidiGenesis/docs/lab/pdf/2611.10063.pdf | counted | "attributes the change to the claim contract rather than to the feedback"
  - arxiv:2606.09863 | p.1 abstract and section 1 (judges <= 0.65 AUROC; anchoring on confident closing language) | C:/GIT/MidiGenesis/docs/lab/pdf/arxiv-2606.09863.pdf | counted
  - arxiv:2503.13657 | p.2 Figure 1 taxonomy (3.1 premature termination, 3.2 no or incomplete verification) | C:/GIT/MidiGenesis/docs/lab/pdf/2503.13657.pdf | counted
- Code gap: `src/orchestration/result_ingestion.cpp:259` (9299b8e3) - the role result schema has summary, findings and
  patch only; no claim field.
- Code gap: `src/orchestration/prompt_kit.cpp:610` (9299b8e3) - the critic diff's `expected` effect is checked for
  presence and length, never measured after the change is applied.
- Code gap: `src/orchestration/genre_specialist.cpp:165` (9299b8e3) - an offline met/missed pattern already exists
  for genre targets and can be reused as the claim checker.
- Change: add an optional `claims` array to the role result and critic diff schemas, drawn from a closed vocabulary of
  measurable properties (per track and bar range: note count delta, chord-tone share, register span, density,
  stepwise share, tempo, metre, key, section bars; values as numbers with a direction or interval). The ingester
  applies the patch to a scratch copy, measures each claim with the existing analysis functions and labels it met,
  missed or unmeasurable; the proposal view shows each summary line with its claim status, a task is labelled
  "claimed, not met" instead of done when any claim is missed, and the audit records claim precision per provider and
  role. Free-text summaries without claims are labelled "no measurable claim".
- Acceptance test: offline with scripted mock role results: on a fixture set of 40 planted results (20 truthful, 20
  with one false claim such as "raised chord-tone share in bars 9-16" while the patch lowers it), the checker labels
  all 40 exactly as the answer key (0 false met, 0 false missed); unmeasurable claims are counted, never dropped; a
  result whose claims are all missed is never shown as done; claim precision per provider is computed from the audit
  and matches the fixture count. Optional non-blocking real arm: claim precision of stored MG-612..643 role results read
  through R6-220 (counts only).
- Size: L (parts: P1 claim vocabulary, schema fields and measurement on a scratch copy, <= 3 h; P2 proposal-view
  labels, task status and audit precision counters, <= 3 h)
- Placement: feature backlog proposal
- Dedup: inspected R6-045, R6-092, R6-158, R6-159, R6-161, R6-164 -> new (different observable: structured claims
  measured at ingestion and a task status, not statement-level support of commentary text; strengthens the R6-159
  guard but does not duplicate it)
- Constraints: C1 ok (no model; deterministic measurement); C2 ok (schema works for Claude and Qwen alike); C3 ok (measurement uses Qt-free analysis); C4 ok (no connection); C5 ok; C6 ok (scripted fixtures)
- Risks: the closed vocabulary may miss what roles actually intend (count unmeasurable claims and grow the
  vocabulary from them); strict schemas add tokens and may lower strict-tool compliance (watch R6-119 counts); models
  may learn to claim little; report claim coverage alongside precision.

## B-05 Verifier-gated local-first cascade: Qwen drafts, deterministic checks decide, Claude is offered only on failure

- Theme: B
- Novelty: routing today maps each role to one fixed target (offline or one provider profile), and the failover
  policy offers a provider switch only on rate limits, spend limits or overload. Chen et al. 2023 (FrugalGPT) show a
  cascade with an acceptance scorer can match the best single model at far lower cost; Ding et al. 2024 send up to 40%
  fewer calls to the large model without quality loss. Both learn their scorer or router; MidiGenesis already has
  deterministic acceptance checks (MGL lint, adherence, recurrence, seams), so the scorer needs no training. No experiment-backlog id
  routes by verifier outcome.
- Sources:
  - arxiv:2305.05176 | p.1 abstract (up to 98% cost reduction); section 3, Strategy 3 LLM cascade (generation scoring function plus sequential APIs) | C:/GIT/MidiGenesis/docs/lab/pdf/arxiv-2305.05176.pdf | counted
  - arxiv:2404.14618 | p.1 abstract (up to 40% fewer large-model calls); p.2 cost advantage definition and Llama-2 13b case | C:/GIT/MidiGenesis/docs/lab/pdf/arxiv-2404.14618.pdf | counted | "make up to 40% fewer calls to the large model"
- Code gap: `src/orchestration/routing.cpp:26` (9299b8e3) - a route target is offline or one provider profile; there is
  no ordered list with an acceptance gate.
- Code gap: `src/ai/failover_policy.cpp:78` (9299b8e3) - SwitchProvider is offered only as a pause choice on
  rate/spend/overload, never on a failed check.
- Change: a per-role cascade policy (opt-in, stored in the workspace): ordered targets, for example offline engine ->
  loopback Qwen -> Claude, each step gated by the deterministic acceptance checks the role already has. When a step's
  output fails, the next step is never called automatically: the studio shows an escalation proposal with the failed
  checks, the estimated cost of the next step and the provider name, and the person accepts or declines (consent for
  that provider must already be recorded; autonomous mode queues the proposal and stops). Every escalation is logged
  with its reason; the cost view reports cost per accepted output per cascade (see B-06).
- Acceptance test: offline with two scripted mock providers (a "local" mock whose replies pass the checks on a frozen
  subset of the 24 R6-004 briefs and a "remote" mock that passes on more): the cascade reaches the remote-only
  acceptance count while the number of remote calls equals exactly the number of local failures; 0 remote calls
  without a recorded approval; 0 silent switches (each escalation has an announcement record); declined escalations
  leave the local result as a labelled candidate. Mechanism result only; mocks never count as model results. Optional
  non-blocking real arm (owner cap): acceptance rate and spend of loopback Qwen-first vs Claude-only on the same briefs.
- Size: L (parts: P1 cascade policy type, storage and router step, <= 3 h; P2 escalation proposal, approval record,
  autonomous-mode queueing and mock-pair test, <= 3 h)
- Placement: owner decision (a second paid step per role touches the no-silent-switch rule even when approved per
  escalation)
- Dedup: inspected R6-063, R6-091, R6-092, R6-095, R6-097 -> new (R6-063 forbids switching; R6-097 compares loop vs
  best-of-N on offline engines; none routes between providers by verifier outcome)
- Constraints: C1 ok (no learned router; deterministic checks); C2 ok (official API and loopback Qwen only); C3 ok (policy in Qt-free orchestration); C4 ok (no automatic remote call; every escalation person-approved and announced); C5 ok; C6 ok (scripted mocks; real arm optional)
- Risks: when the local model is much weaker the cascade adds latency and cost (Ding et al. report this regime as a
  router challenge); prompt caches are model-scoped, so cascades lose cache reuse (B-03); the official API guidance
  suggests measuring the strongest model at lower effort before building a cascade, which B-06 makes measurable.

## B-06 Cost per accepted output: report spend per approved candidate, per role, provider and effort

- Theme: B
- Novelty: the cost view sums attempts, caps and provider shares, and R6-043 exports per-call cost; R6-092 records an
  anytime curve for the offline loop (mock and replay priced at 0). No view relates real spend to what the person
  kept. Kapoor et al. 2024 argue agent evaluations must be cost-controlled and read as accuracy-cost Pareto curves;
  the Holistic Agent Leaderboard reports such frontiers and found higher reasoning effort lowering accuracy in most
  runs, so effort settings need a per-outcome cost signal rather than a per-call one.
- Sources:
  - arxiv:2407.01502 | p.1 contribution 1 (cost-controlled evaluation); p.2 contribution 2 (joint accuracy-cost optimisation) | C:/GIT/MidiGenesis/docs/lab/pdf/arxiv-2407.01502.pdf | counted | "AI agent evaluations must be cost-controlled"
  - arxiv:2510.11977 | p.1 abstract (higher reasoning effort reducing accuracy in most runs); p.3 Pareto frontiers of accuracy versus dollar and token cost | C:/GIT/MidiGenesis/docs/lab/pdf/arxiv-2510.11977.pdf | counted
- Code gap: `include/midigenesis/workspace/cost_token_view.h:56` (9299b8e3) - the view has attempts, totals, caps and
  provider shares; no link from spend to approved candidates.
- Code gap: `src/ai/model_parameters.cpp:66` (9299b8e3) - effort levels are discovered per model, but nothing records
  which effort produced which accepted output.
- Change: attribute every settled attempt (including repairs, refusals and rejected candidates) to its task and role,
  join with the person's approvals, and report per role x provider x model x effort: spend, approved candidates,
  spend per approved candidate, and tasks with spend but no approval. Expose it in the cost view, `studio budget show
  --per-outcome --json` (R6-061 envelope) and the audit export. No new provider call.
- Acceptance test: offline on a hand-built workspace fixture with synthetic audit records priced by a test price table
  (known answer: 3 roles, 2 providers, 2 effort levels, one task with spend and no approval): every cell of the report
  matches the answer key exactly; unknown-cost attempts make the known spend a lower bound, labelled as such (corrected 2026-12-12, RP-417: this line said
  "upper bound"); spend per approved output is undefined when nothing was approved, and an approval is not an applied edit; two runs give
  byte-identical JSON; mock and replay attempts stay at 0 USD and are labelled.
- Size: M (parts: attribution join and report type, CLI and view surface, fixture test; about 3 h)
- Placement: feature backlog proposal
- Dedup: inspected R6-043, R6-045, R6-063, R6-092, R6-096 -> new (per-call export and offline anytime curves exist;
  spend per approved output does not)
- Constraints: C1 ok; C2 ok; C3 ok (accounting in Qt-free workspace code); C4 ok (no connection); C5 ok; C6 ok (synthetic fixture)
- Risks: approval is a coarse outcome (a person may approve a weak candidate); small real samples make per-cell
  numbers noisy, so the report shows counts next to ratios and makes no ranking claim.

## Rejected candidates
| Title | Source | Failed check | Note |
|---|---|---|---|
| Self-critique revision loop without an external verifier | arxiv:2310.01798 p.8 section 6 (models struggle to self-correct without external feedback) | duplicate | R6-037 already removed self-critique; Huang et al. support keeping it removed |
| LLM repair vs resample for failed plans | arxiv:2608.25920 p.1 | duplicate | R6-037 and R6-097 compare located repair and resample at matched budget |
| Artifact-exclusive role communication (AECP) | arxiv:2610.06481 p.1 abstract | duplicate | role context is already artifact-only (src/orchestration/role_context.cpp:90-135); commitment screening overlaps R6-017 re-check |
| Learned small/large router for role requests | arxiv:2404.14618 p.2 (trains a router) | C1 | training a router is out of active scope; replaced by the verifier-gated cascade B-05 |
| Automatic provider drift canary on a paid probe set | arxiv:2307.09009 p.1 (behaviour of the same service changes substantially) | C4 | would contact providers without a person's request; pinned-model records are R6-044 |
| Tool-call budget and denial-of-wallet guards | arxiv:2609.28585 p.1 | duplicate | R6-117 probes loop limits, call fan-out and spend past reservation |
| LLM judge as completion monitor | arxiv:2606.09863 p.1 abstract (judges <= 0.65 AUROC) | C6 | needs paid judge calls to run and the source shows it fails; B-04 uses deterministic measurement instead |
