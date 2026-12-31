# Feature Specification: Parallel role outputs are kept and paid work is budgeted honestly (MG-4723)

**Feature Branch**: `feat/mg-4670-4708-lostwork` (ledger id MG-4723, spec folder `specs/4723-mg-4723-parallel-output-kept-and-budget`)

**Created**: 2026-12-26

**Status**: Draft

**Input**: The parts that moved out of MG-4708 (lead, 2026-12-25, widened MG-4723): User Stories 1 and 2, FR-001..FR-006
and SC-001..SC-004 of specs/4708-mg-4708-parallel-output-kept/spec.md, carried over with their wording, tests and
planted faults. The code is already on this branch (MG-4708's former tasks T002-T011a). MG-4708 keeps only the tool turn
whose answer's record fails (its User Story 3, FR-007, SC-005).

## Background (facts at 3fc1a5524d)

- MG-373's clarification: "When a result conflicts with an earlier merged result, is it still stored? → Yes, as its own
  candidate (so the work is not lost)" (`specs/373-mg-373-parallel-role-execution/spec.md:30-31`); FR-005 and FR-009
  (`:130-140`).
- `runParallelBatch` stores a job's result as a candidate when it overlaps or is context-stale, or when
  `options.storeJobCandidates` is true (`src/orchestration/parallel_roles.cpp:528-533`). A result that is disjoint by
  footprint but does not apply on the combined draft is reported as conflict `merged_draft` (`:549-556`) and is stored
  only through that option.
- Both product callers turn the option off: the full-song workflow's windows (`src/orchestration/full_song_workflow.cpp:866`,
  "the merged draft is the stage's durable result") and both arms of the concurrent realisation
  (`src/orchestration/concurrent_realisation.cpp:217, 243`). A paid, validated `merged_draft` result is reported as a
  conflict and thrown away, with no candidate id in the report.
- `SharedBudgetProvider::send` reserves `inputEstimate + max(0, req.maxTokens)` (`parallel_roles.cpp:235`), so a
  request with no output limit (0) reserves no output, and `SharedBudget::settle` charges whatever usage is reported
  (`:203-213`), with no check of the reported output against the request's limit.
- The workspace budget layer does the same: `PersistentBudgetProvider::reservationFor` reserves
  `worst.outputTokens = max(0, req.maxTokens)` (`src/workspace/provider_budget.cpp:815`), so a request with no output
  limit reserves 0 output tokens, and the cost estimate is made from that request (`:827`).
- Known output limits: the provider settings cap a request at 64000 output tokens (`kMaxRequestOutputTokens`,
  `include/midigenesis/ai/model_parameters.h:99`); the factory allows up to 128000 (`include/midigenesis/ai/factory.h:71`);
  a model's own maximum may be known from its capability fingerprint (`include/midigenesis/ai/capability_fingerprint.h:34`).

## Clarifications

### Session 2026-12-24

Autonomous run: each question is answered with a documented default (lead decision, reversible).

- Q: Which results must be stored whatever the option says? → A: Every validated generation result that is not merged:
  conflicts of every kind (`overlap`, `context_stale`, `merged_draft`). `storeJobCandidates` keeps its meaning only for
  results that are merged (they live in the merged draft).
- Q: What does "cap actual tokens at maxTokens" mean for settle, given usage must never be under-counted? → A
  (superseded by the lead decision 2026-12-25 below): the output part was to be charged at most at the request's limit.
- Q: Does settle cap the reported output? → A (lead decision 2026-12-25, reversible): No. Settle charges the provider's
  reported usage uncapped (input including cache tokens, plus output), so spend is never under-counted and MG-373 FR-007
  ("settled with reported usage") is kept. When the reported output exceeds the request's output limit (for a request
  with no limit: the worst case reserved for it), the excess is recorded as `overreported_tokens` beside the charge, in
  the batch usage and the run report. It is information only: it is already part of the charge and is never subtracted.
- Q: What worst case is reserved for a request with no output limit? → A: The model's maximum output when its capability
  fingerprint reports one; otherwise 128000, the largest output limit any MidiGenesis path allows (factory). Both the
  shared batch budget and the workspace budget layer use it, and the cost reservation is computed from the same figure.
- Q: When must a kept result be stored? → A: Before the batch report lists it (the report is what the person sees), in
  plan order by the single writer, as MG-373 FR-004 requires.
- Q: Do cache-creation and cache-read input tokens count as input for settle? → A: Yes, as today (they are input
  the provider bills); only the output part is capped.
- Q: Which golden reports change? → A: Only full-song or concurrent-realisation reports that contain a `merged_draft`
  window, which gain a candidate id and the `overreported_tokens` field (0 unless a reply overreports); the part lists
  them before it joins.
- Q: Does the durable workspace ledger also record overreported tokens? → A: No change to its record format in this id;
  the settle of the workspace layer keeps charging what is reported, which matches the batch settle after the lead
  decision 2026-12-25 (both uncapped). Only its reservation changes (FR-005).
- Q: Where does the model maximum for the worst case come from in the batch budget? → A (lead decision 2026-12-25,
  reversible): from a new optional `fingerprintMax` argument of the `SharedBudgetProvider` constructor (absent = unknown,
  so 128000). Callers that know the model's capability hints (`CapabilityHints::maxOutputTokens`) pass that maximum. The workspace
  layer holds no fingerprint today (`provider_budget.cpp:805-807`), so `PersistentBudgetProvider` gets the same optional
  `fingerprintMax` constructor argument (absent = 128000). Today's product callers (full-song windows,
  concurrent realisation) always set an output limit (`full_song_workflow.cpp:752`, `options.maxOutputTokens`, at least
  1, default 4096; `concurrent_realisation.cpp:81`, 4096), so the 128000 worst case never applies to them and never
  refuses them; a test keeps it so.
- Q: How is a job's role share (MG-3523) charged? → A (lead decision 2026-12-25, follows the uncapped settle): the share
  is charged the same uncapped reported figure as the batch usage; its overreported output is part of the batch
  `overreported_tokens` count.

### Session 2026-12-26

- Q: Where does the person find a paid answer that was kept as a conflict candidate? → A: In Edit > Candidate
  decisions..., listed like every stored candidate (keep, accept a part of, reject, restore or export it); the batch and
  stage reports name its candidate id. No new window (default; judge 2026-12-26).
- Q: Are paid answers that were already merged lost when the song moves on during a batch, and is that fixed here? → A:
  That case is MG-5162 (lead 2026-12-26) and is out of scope here; MG-4723 keeps only results that did not join the merged
  draft.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A paid answer that cannot join the merged draft is kept (Priority: P1)

A full-song run or a concurrent realisation sends several role windows. One answer is valid but does not apply on the
merged draft. It is stored as its own candidate, the report names its candidate id, and the person can review it later.

**Why this priority**: the answer was paid for and validated; throwing it away is lost work and lost money.

**Independent Test**: a batch with candidates off and a job whose patch is disjoint by footprint but not
applicable on the merged draft → outcome conflict `merged_draft` with a candidate record hash, and the candidate loads.

**Acceptance Scenarios**:

1. **Given** a batch with candidates off and a `merged_draft` conflict, **When** the batch ends, **Then** the job's
   candidate is stored and its id is in the report.
2. **Given** a full-song window run where one window ends `merged_draft`, **When** the stage ends, **Then** the window's
   answer is stored as a candidate and named in the stage report.
3. **Given** a merged (accepted) result with candidates off, **When** the batch ends, **Then** no extra candidate is
   stored for it (unchanged; it lives in the merged draft).

---

### User Story 2 - Budgets reserve the worst case and settle honestly (Priority: P1)

A request with no output limit reserves the model's maximum output (or 128000) in both the batch budget and the
workspace budget. When usage comes back, the reported usage is charged in full, and any reported output above the
request's limit is also recorded as overreported, so the person can see it.

**Why this priority**: a reservation of 0 output tokens lets a batch or a song budget go past its limit before anything
refuses.

**Independent Test**: a request with `maxTokens = 0` reserves 128000 output tokens (or the fingerprint figure); a fake
reply reporting output above the request's limit is charged in full and the excess is in `overreported_tokens`.

**Acceptance Scenarios**:

1. **Given** a shared batch budget of 100000 tokens and a request with no output limit, **When** it is reserved,
   **Then** it is refused for exceeding the budget (worst case 128000 + input) and nothing is sent.
2. **Given** the workspace budget layer and a request with no output limit, **When** the reservation is built, **Then**
   its output tokens equal the model maximum (or 128000) and its cost reflects them.
3. **Given** a request with limit 1000 and a reply reporting 5000 output tokens, **When** it settles, **Then** 5000 output
   tokens are charged and 4000 are recorded as overreported beside the charge.
4. **Given** a full-song window run with default options, **When** each window request is reserved, **Then** it carries
   an output limit (4096 by default), so its reservation is input plus that limit, not the 128000 worst case.

### Edge Cases

- A kept conflict candidate is found in Edit > Candidate decisions... and named by id in the batch and stage reports.
- Paid answers that were merged before the song moved during the batch: out of scope (MG-5162).

- A reply without reported usage: charged the whole reservation, as today; nothing is recorded as overreported.
- A reply that reports more output than the limit pushes the batch's usage past its token budget: the charge stands
  (spend is never under-counted), the next reservation is refused as today, and the excess is visible in
  `overreported_tokens`.
- A model whose fingerprint reports a maximum above 128000: that maximum is used.
- A conflict result whose candidate store fails: the batch fails with the store error (as overlap conflicts do today),
  never reports the job without its candidate.
- Quarantined and failed jobs: unchanged (nothing valid to keep).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A `merged_draft` conflict result MUST be stored as a candidate before the batch report lists it, whatever
  the batch's candidate option says. Given a batch with candidates off and a `merged_draft` result, When the batch ends, Then the
  job has a candidate record hash and the candidate loads. Planted-fault test: restoring the option condition turns the
  merged-draft case of `core.parallel_roles_standalone` red.
- **FR-002**: The full-song workflow and the concurrent realisation MUST name the stored candidate of every conflict
  window in their reports. Given a window that ends `merged_draft`, When the stage ends, Then the stage report names its
  candidate. Planted-fault test: dropping the candidate from the window record turns the full-song workflow case red.
- **FR-003**: The shared batch budget MUST reserve the worst-case output (model maximum, else 128000) for a request with no
  output limit. Given a 100000-token batch budget, When a no-limit request is reserved, Then it is refused and nothing is
  sent. Planted-fault test: reserving only the request's own output limit (zero when it has none) again turns this case
  red.
- **FR-004**: Settling a reply in the shared batch budget MUST charge the reported usage uncapped (as MG-373 FR-007 requires) and record
  the reported output above the request's output limit (or its worst case) as `overreported_tokens` beside the charge,
  in the batch usage and report. Given limit 1000 and 5000 reported, When it settles, Then 5000 output is charged and
  4000 recorded as overreported. Planted-fault test: capping the charge at the limit turns the settle case red; dropping
  the overreport count turns it red too.
- **FR-005**: The workspace budget layer's reservation MUST use the same worst-case output for a request with no output
  limit, and its cost reservation MUST be computed from it. Given a no-limit request, When the reservation is built,
  Then output tokens equal the worst case and the cost is not lower than that output priced. Planted-fault test:
  reserving only the request's own output limit (zero when it has none) again turns the new provider-budget case red.
- **FR-006**: The full-song workflow and the concurrent realisation MUST set an output limit on every window request,
  so the worst case for unlimited requests never refuses them. Given default options, When a window request is
  reserved, Then its output limit is the configured one (at least 1). Planted-fault test: sending a window request with
  no output limit turns the full-song reservation case red.


### Key Entities

- **Kept conflict candidate**: a stored, validated result not in the merged draft; id, kind of conflict, job key.
- **Worst-case output**: the model's output maximum from its capability hints when known, else 128000.
- **Overreported tokens**: reported output above the request's limit; charged (the charge is uncapped) and also counted
  separately so it is visible.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of validated, unmerged results in tested batches are stored and named in the report.
- **SC-002**: No tested reservation for a request without an output limit reserves fewer output tokens than the worst
  case.
- **SC-003**: Every tested settle charges the full reported usage and records any output above the limit as
  overreported.
- **SC-004**: Every tested full-song and concurrent window request carries an output limit.


## Assumptions

- Stored conflict candidates use the existing candidate store and record format (MG-363); no new format.
- `overreported_tokens` is a new machine-readable report field (JSON key); this id adds no new person-visible text
  for it, so no owner wording is needed.
- No change to what is sent, when, or to whom: the feature adds no provider call, no resend and no provider switch; a
  refused reservation sends nothing and is reported, never retried silently on another provider.
- Overlaps: MG-373 (parallel role execution: conflicts kept, FR-004 single writer, FR-007 reported usage, FR-010
  determinism, all kept); MG-363 (candidate store, reused unchanged); MG-485 (workspace provider-budget ledger: its
  reservation changes, its settle and record format do not); MG-3523 (role shares, charged the uncapped figure);
  MG-4314 (`refusalBeforeSend` still runs before any reservation, so a refused request reserves nothing).
- Evidence: the CTest output of the tests named in the FRs (from the part's targeted run and the batch gate's run
  folder) and the planted-fault outcomes recorded in the implementing commit messages.
- Golden reports of full-song runs that include a `merged_draft` window gain a candidate id; the part names these
  golden-state changes before it joins (decision 446).
