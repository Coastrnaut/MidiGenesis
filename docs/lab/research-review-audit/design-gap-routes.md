# Design-gap routes for the 400 USD study: arm-D planner path and S-nolock route

Status: research proposal for engineering, sent through the PM, 2026-12-09. It closes the route gaps that the R05
memo ([r05-design-memo.md](r05-design-memo.md) section 3) found for each design option. It registers nothing,
allocates no MG id, edits no plan and spends nothing. **No paid run is proposed.** Every test below runs on a mock
provider, a transport spy or offline fixtures. No run output was read. out/, the holdout, its backup and
MidiGenesis-out were not opened.

Pins:
- research/paper 77123960a (this file's base); S9 clauses at 297361a3a
  ([s9-s11-protocol-clauses.md](s9-s11-protocol-clauses.md), S9-5 revision with M7 and M8);
- `round8-plan.md` on origin/round8/integ 8e42fb39e (cited "r8plan"); `round8-master-plan.md` on
  origin/round8/refactor 73926b254 (cited "master");
- [rev14-new-study-protocol-draft.md](rev14-new-study-protocol-draft.md) (cited "REV-14");
- [../paper/v2/paid-supplement-draft.md](../paper/v2/paid-supplement-draft.md) section 8 (RC1 route parameters);
- [../paper/findings-backlog.md](../paper/findings-backlog.md) (FB rows and their MG placements).

## 1. Why both routes, and what each option needs

| Owner choice (R05 section 8) | Route A: arm-D planner | Route B: S-nolock |
|---|---|---|
| 1. Master 7.3 frame (recommended) | needed if the optional paid D arm is kept | not needed (S-nolock dropped) |
| 2. REV-14 as drafted | not needed | needed |
| 3. Both families | needed if D is kept | needed |
| 4. Master 7.3 strictly native | not needed | not needed |

Both routes rest on one missing piece: **a scoped plan request**. No product route and no r8plan row sends one today.
What exists:
- the RC1 bench route, whole-song only: `realArmSystemPrompt()` (src/evolution/comparative_benchmark.cpp:425),
  `realArmUserText()` (:441, JSON keys `prompt`, `hints`, `instruction`), the repair turn text (:602),
  `extractMgl()` (:514) and `generateRealArm()` (:531), driven by `cmdBench` in tests/tools/real_validation.cpp
  (dry-run at :2216, `system_prompt_sha256` and `transport_attempts_delta` recorded at :2437 and :2445);
- the MG-453 region payload `mg.region.instruction.payload/1`, built by `instructionPayload()`
  (src/orchestration/region_instructions.cpp:150). Keys: `schema`, `instruction`, `role`, `constraints`, `scope`
  (`fromBar`, `toBar`, `fromTick`, `toTick`, `tracks`, `chosenNotes`), `context` (`tempoBpm`, `meter`, `key`,
  `chords`, `notes` with `locked` and `contextOnly` per note), `omitted` (`tracks`, `notes`); plus a plain `scopeText`
  that names the song version;
- the MG-488 scoped context `buildScopedContext()` (src/ai/context_scope.cpp:55). It has no caller in src/;
- MGL patch transactions (MG-159, include/midigenesis/mgl/transaction.h): `regenerate_phrase`, `replace_motif`,
  `revise_chord`, `adjust_track`, run on a copy, locked material refused with a typed code;
- the plan-apply lock refusal `ws.service.locked` (src/cli/studio_plan.cpp:283);
- the MG-594 provider seam for contextual actions (`ContextProviderSeam`, `context.dispatch` record before send),
  which returns note patches, not plans.

No row in r8plan names a scoped paid request, an S template, a W template, a D planner or a lock-free apply. MG-1059
(scoped regeneration) is offline only (B, E0, control P1). The master text (line 1104) names "optional D planner"
with no row.

So section 2 defines one shared scoped request builder. Route A (section 3) and route B (section 4) are thin
modes on it. Under option 2 the same builder also gives arm S, which the R05 memo assumed but which no row covers
either.

## 2. Shared base: the scoped plan request (template family T_S and T_D)

### 2.1 Request shape

One system turn and one user turn, then at most one repair turn. The bench route's model, effort and transport stay
as they are (paid-supplement-draft.md section 8: pinned `claude-opus-5-5` or the newest priced Opus at registration,
`--effort medium`, no fallback, unknown id refused as `real.price_unknown`).

**System turn.** A new constant, proposed name `scopedArmSystemPrompt()`, next to `realArmSystemPrompt()`. It keeps
the shared tail `mgl::modelReference()` and the no-imitation sentence. It replaces "Write a complete piece
(typically 32 to 128 bars)" with: change only the material inside the given scope; everything outside it must stay
as it is. Its sha256 is recorded per run, as `system_prompt_sha256` is today.

**User turn.** One canonical JSON object (sorted keys, compact, LF), proposed schema `mg.scoped.request/1`:

| Key | Content | Slot (blanked for the template hash) |
|---|---|---|
| `schema` | `mg.scoped.request/1` | no |
| `prompt` | the brief's change request text (REV-14 brief part 3) | yes |
| `description` | the brief's song description (part 1) | yes |
| `hints` | `genre`, `tempo`, as in `realArmUserText()` | values yes, keys no |
| `base_plan` | the base song's MGL 1 text (part 2), compiled at the brief seed | yes |
| `scope` | the MG-453 `mg.region.instruction.payload/1` object of the brief's scope, built from the **locked** base | yes |
| `reply` | the fixed reply rule: `revised_plan` or `transaction` (section 2.2) | no |
| `instruction` | a fixed sentence per `reply` value | no |
| `declared_context` | **T_D only**: the brief's declared context (section 3.1) | yes |

Rules:
- `scope` is built once, from the locked base, before any arm of the brief is dispatched. Its `scopeText` version
  label is the brief's `base_sha256`, not a workspace revision id. So the bytes do not depend on which branch or copy
  an arm later applies to.
- The MG-453 payload already has a key named `context`. The new key is `declared_context` so the two never mix.
- No seed is in the request (as today). The compile seed is the brief seed.
- The repair turn reuses the bench text at comparative_benchmark.cpp:602 for compile errors. A lock refusal adds one
  fixed line naming `ws.service.locked` and the lock. Both texts are part of the registered template.

**Template hash.** `request_template_sha256` (S9-2) = sha256 of the canonical first-request bytes (system and user
turn) with every slot replaced by the empty string. T_S has no `declared_context` key; T_D has it. The template
hashes are `<P06>` values in S9-8, S9-9 and S9-12a.

**Proposed extra field** (S9-9 note): `first_request_sha256`, the hash of the full first-request bytes with slots
filled. It makes the S-nolock pairing check direct, and it lets D be checked against its stored request.

### 2.2 Reply kind: one choice per design, fixed at P06

| `reply` | What the model returns | Where it is applied | Lock enforcement |
|---|---|---|---|
| `revised_plan` | the complete revised MGL 1 plan | compiled over the base head by the studio plan path (`preview()` in studio_plan.cpp, as `ws::compilePlan`) | `ws.service.locked` on any change to locked material |
| `transaction` | one MG-159 transaction JSON, ops limited to the scope | run by the MG-159 executor on a copy; `regenerate_phrase` realised by MG-1059 scoped regeneration | typed refusal, reported as `ws.service.locked` |

Research recommendation:
- **REV-14 arms S and S-nolock: `revised_plan`.** It keeps S and W in one route family, as REV-14 section 3
  requires (one MGL plan request, at most 1 repair). W needs a whole plan anyway.
- **Master D: `transaction`.** Master 7.3 says C uses "the same generator and exact locks/scope" as B. With a
  transaction reply, D's notes are made by the same MG-1059 generator as B and C, so D differs from C only in who
  plans the scope. With `revised_plan`, D's notes would come from a whole-plan recompile, a different generator.
- This is a reversible choice. Engineering may pick the other at specify if the executor cannot be reached from the
  paid program. The reply kind is then written into the registered template, and the protocol states it.

### 2.3 Where it lives

- The request builder: Qt-free, in src/evolution next to the bench route, or in tools/evidence/kit/ops (MG-1043).
  It must not link Qt (mg_core rule).
- The paid execution: the paid program of MG-1081 (`mg_real_run`), never a test. Input is the brief manifest
  (REV-14 section 9 and the S9-5 manifest fields), not `tuning.json`, which `cmdBench` reads today.
- Each arm is a registered kit operation with a version (MG-1043), so mode checks (zero transport under dry-run and
  mock) apply to it before any call.

## 3. Route A: arm-D planner path (option 1, and option 3 if D is kept)

### 3.1 What it sends

Template T_D: every T_S field (section 2.1), plus `declared_context`, with `reply` = `transaction` (2.2).

`declared_context` is the canonical serialisation of the MG-1061 read-only RegionContext for the brief's scope:
- adjacent notes before and after the scope (harmonic join, R8F15-AC01; rhythm join, R8F15-AC02);
- the motif identity and rhythm the context supplies (R8F15-AC03);
- other roles' onsets in and around the scope;
- an explicit `unavailable` marker when there is no neighbour (R8F15-AC04).

Proposed schema `mg.region.context/1`, canonical JSON in the S9-4 form. **The same bytes** are given to the native
C generator and placed in D's request. Their hash is the attempt's `context_sha256` and must equal the brief
manifest's `declared_context_sha256` (K). This is what makes "D = S request + C context" checkable: D's
`declared_context` hash equals the paired C cell's `context_sha256`.

Locks: the brief's lock set is applied in the workspace before the transaction runs, exactly as for B and C.
`lock_table_sha256` = L. Repairs: at most 1, triggered by a compile error or a lock refusal.

### 3.2 What it records

Every S9-2 core field on every attempt: `lock_table_sha256`, `request_template_sha256`, `brief_id`, `arm`,
`replicate`, `endpoint_host` (per call), `provider_calls`, `base_sha256`, `output_sha256`, `model_requested`,
`model_pinned`, `model_served` (per call), `effort`, `brief_seed`, `arm_order_index`, `repairs`, `protocol_sha256`,
`release_sha`.

The S9-5 fields, written before dispatch: `route` = `paid`; `context_sha256` = K; `regen_scope_sha256` = X (the
brief's `scope_sha256`).

Brief manifest fields it relies on: `lock_set_sha256`, `declared_context_sha256` (never the empty-context hash
K0), `scope_sha256`, `whole_song_scope_sha256`.

Proposed additions: `first_request_sha256` (section 2.1); `reply_kind` = `transaction`; the stored context payload
file per attempt (S9-12a record line) and the transaction JSON as returned, both hashed in the attempt record.

Rules it must pass: S9-6 (a)-(g) and S9-12a D items: `route_mismatch`, `lock_not_applied`, `context_mismatch`,
`context_empty`, `template_mismatch`, `refusal_code_missing`, plus every S9-6 code.

### 3.3 Inherited rules

- **Offline default.** Zero outbound connections until the person accepts cloud use for this run. Consent is
  recorded in the `mg.auth/1` authorization record (MG-1078) before the first call.
- **No fallback, no silent switch.** If consent is missing, the key is refused or the provider fails, the cell ends
  as not run with its reason. It never falls back to the native C output or to local Qwen. A D record with
  `provider_calls` = 0 and an output is a `route_mismatch`. A Qwen run of D is a separate registered Q sub-arm (M6),
  never a substitute.
- **Budget reserve.** Before each request, the worst case (max output tokens at the pinned price, plus input) is
  reserved durably against the research share cap and the 400 USD hard cap (MG-1079, `BudgetedProvider` in
  include/midigenesis/ai/budget.h). A shortfall refuses before the send. Reserves never let concurrent cells overrun
  the cap.
- **No resend.** An uncertain request (possible dispatch, no answer) is recorded `uncertain` and charged at its
  worst case. It is never resent, on resume or on reopen. Only an explicit human approval may start a new attempt,
  and that is a new attempt id (S9-6 e).
- **Save before send.** The request bytes, the context payload and the attempt record's pre-dispatch fields are
  written before the first wire-log line (S9-2; Round 3 rule). A save failure pauses the run.
- **Keys and model.** A key rollover is announced before the first call on the new key (S9-6 f). Requested, pinned
  and served model ids match on every call (S9-6 a).
- **Privacy.** The payload passes the MG-488 raw-media check (`rawMediaViolation`, src/ai/context_scope.cpp:299)
  and the MG-1080 leak scanner. Logs are redacted. No request or answer text is committed to this repository.
- **Tool loop.** D has no tools, so MG-1101 (final turn without tools) does not apply.

### 3.4 Acceptance tests (mock provider, transport spy, offline fixtures only)

1. **Dry-run sends nothing.** `--dry-run yes` on two dev briefs: the spy (`mg::qt::TransportCounters`: `attempts`,
   `hostLookups`, `networkObjects`) shows a delta of 0 on all three. `dry-run.json` (`mg.real.dry_run/1`) has
   `sent` = 0 and a `worst_usd` per D cell. Each attempt record has its pre-dispatch fields and status `not_sent`.
2. **Mock is never a result.** A scripted mock under a registered (non-test) mode is refused, as
   `bench.mock_refused` is today. Under the test mode it runs and is marked mock.
3. **Same context bytes.** For a dev brief, the `declared_context` bytes in D's first request, the context file
   given to the C generator and the manifest's K all hash the same. A planted one-byte change to C's file fails
   `pair_differs` on the checker, not silently.
4. **Template golden.** Blanking the slots of a built D request gives the registered T_D. A request built from T_S
   (no `declared_context`) fails `template_mismatch`.
5. **Lock refusal and one repair.** A mock reply whose transaction changes a locked note is refused with
   `ws.service.locked`. Exactly one repair request follows (spy delta 2 on the mock transport). A second refusal ends
   the cell with no output: P = 0/|L|, E = E_max (protocol draft 03e08ce71, one no-output rule for every arm; "base
   kept" is a labelled sensitivity analysis only).
6. **Planted fidelity records (S9-5, S9-13).** Pass: route `paid`, lock L, context K, template T_D, scope X, 1
   call, model pinned = served, effort medium. Each fail differs in one field:
   lock L0 → `lock_not_applied`; context K0 → `context_mismatch`; manifest K = K0 → `context_empty`;
   template T_S → `template_mismatch`; route `none` → `route_mismatch`; refusal without `ws.service.locked` →
   `refusal_code_missing`; served model differs → `model_mismatch`; effort low → `effort_mismatch`;
   `context_sha256` missing → `field_missing`; an attempt after an `uncertain` one for the same brief, arm and
   replicate → `resend_uncertain`; 2 repairs → `repair_limit`; swapped arm order → `seed_mismatch` (FB-011).
7. **Reserve shortfall.** Remaining cap below one D worst case: refused before send, spy delta 0.
8. **Uncertain.** A mock timeout after possible dispatch: recorded `uncertain`, charged, no resend after a
   simulated restart (spy delta stays 1).
9. **Consent denied.** No send (spy 0), the cell is not run with a clear reason, and no native C output is written
   under arm D.
10. **Empty context.** A dev brief at song start with no neighbour: the manifest step refuses it before any send
    (`context_empty`). Such briefs fail inclusion; D never sends an `unavailable` context in a registered run.
11. **Determinism.** The same brief built twice gives the same `first_request_sha256`.
12. **Leak check.** A synthetic secret and private path planted in a dev brief do not appear in any log, record or
    manifest (R8F39-AC06).

### 3.5 Effort

| Piece | Engineering | Research |
|---|---|---|
| Shared scoped request builder, system constant, T_S and T_D template hash (section 2) | about 4 h | template text review, 1 h |
| `mg.region.context/1` canonical serialisation, one copy for C and D | about 1.5 h | none |
| D kit operation: transaction reply, apply through MG-159 and MG-1059 under locks, repair turn | about 2.5 h | none |
| Fidelity fields and planted rows (tests 3-6) | about 2 h | expected verdicts per planted row, 1 h |
| Spy, reserve, uncertain, consent, leak tests (1, 2, 7-9, 12) on the MG-1078/1079 harness | about 1.5 h | none |
| P06: T_D hash, reply kind, D template text in the protocol | none | 1 h |

Total about 11.5 h engineering, about 3 h research. Under cycle-time rule 7 this splits into four slices of 3 h or
less: (a) builder and templates; (b) context serialisation plus the D operation; (c) fidelity fields and planted
rows; (d) the safety tests. Slice (a) is shared with route B.

### 3.6 MG rows it extends

| Row | What it gains |
|---|---|
| MG-1061 (F15-a RegionContext) | the canonical `mg.region.context/1` form and its hash, the one copy given to both C and D; R8F15-AC04 marker |
| MG-1062 (F15-b fair two-arm comparison) | a third paired arm: D registered beside B and C, the `pair_differs` checks extended to D's context hash |
| MG-1043 (KIT-02 operation registry and modes) | the D operation with its version; zero transport under dry-run and mock; seeded arm order (FB-011) |
| MG-1044 (KIT-03 attempt lineage) | `route`, `context_sha256`, `regen_scope_sha256`, `first_request_sha256`, `reply_kind`; the planted rows of test 6 (FB-006, FB-015) |
| MG-1059 (F14-a scoped regeneration) | it realises D's `regenerate_phrase` ops under the same locks as B and C |
| MG-1078 (F39-A `mg.auth/1`, real dry-run, transport spy) | dry-run and consent coverage of the D route (tests 1, 9) |
| MG-1079 (F39-B share cap, durable reserve, no resend) | reserve and uncertain coverage of the D route (tests 7, 8) |
| MG-1080 (F39-C payload minimisation, leak checks) | the new `declared_context` and `base_plan` fields go through the scanner (test 12) |
| MG-1081 (F39-D paid program split) | the D route runs only in `mg_real_run`, never as a test |
| MG-1045, MG-1102, MG-1103 | consumers: D's outputs are scored by the MG-1102 oracle and the MG-1045 paired checks; MG-1103 controls unchanged |
| MG-1097, MG-1098 | the D route is in the zero-send rehearsal (P07) |

If the lead prefers one appended id for slices (a)-(b) instead of growing MG-1061 and MG-1062, that is the lead's
allocation. Research allocates none.

## 4. Route B: S-nolock route (option 2, and option 3)

### 4.1 What it sends

Exactly the paired S cell's first request: template T_S (section 2.1), `reply` = `revised_plan`, same `prompt`,
`description`, `hints`, `base_plan` and `scope` bytes. The request is built once per brief from the locked base,
stored, and then dispatched unchanged by both S and S-nolock. So:
- the `scope` payload still lists the protected material and marks notes `locked: true`. The model is told the same
  thing in both arms. Only enforcement differs (REV-14 H3: "only lock application may differ");
- if S fails before its send, S-nolock still sends the stored bytes. One arm's failure never changes the other's
  input;
- the repair turn is the bench compile-error text only. No lock refusal can happen, so its line never appears.

Apply step: the returned plan is compiled over a copy of the base head whose lock table is empty
(`lock_table_sha256` = L0), through the same plan path as S. The copy is a recorded workspace operation, not an
in-memory edit. The lock set used for scoring is always the brief manifest's L, never the workspace table, so D_lock
measures what S-nolock changed in L.

### 4.2 What it records

Every S9-2 core field (as in 3.2). The S9-5 fields: `route` = `paid`; `context_sha256` = K0 (no declared context;
code `context_given` otherwise); `regen_scope_sha256` = X (the requested scope, not the effective change; the oracle
measures the effective change).

Rule S9-9: `lock_table_sha256` = L0 (code `lock_applied`); `request_template_sha256` = T_S and `brief_id` equal to
the paired S cell's (code `request_differs`). With the proposed `first_request_sha256`, the rule compares it directly
with the paired S cell's value, as the S9-9 note asks.

Proposed additions: `first_request_sha256`; `paired_attempt_id` (the S attempt whose stored request was sent);
`reply_kind` = `revised_plan`.

### 4.3 Inherited rules

The same as route A (3.3): offline default and recorded consent; no fallback and no silent switch (a refused S-nolock
cell is never replaced by an S or E0 output); worst-case reservation before each request against the share cap and
the 400 USD cap; uncertain never resent; save before send; key rollover announced; model ids matched; raw-media and
leak checks; no tools, so MG-1101 does not apply. One more rule: **the lock-free copy exists only inside the run's
own workspace for that cell.** It is never promoted, never merged into the brief's base and never offered to a
person as a result. This keeps the lock rule of the product intact outside the ablation.

### 4.4 Acceptance tests (mock provider, transport spy, offline fixtures only)

1. **Dry-run sends nothing.** As test 3.4-1, for S and S-nolock together: spy delta 0, `sent` = 0, and the
   S-nolock `worst_usd` per cell equals the paired S cell's (same request, same max tokens).
2. **Same bytes.** On two dev briefs, the S-nolock first request equals the paired S first request byte for byte;
   `first_request_sha256` equal. A planted one-byte difference fails `request_differs`.
3. **Built once.** The request is stored before either arm's dispatch; a planted S send failure leaves S-nolock's
   stored bytes and hash unchanged.
4. **Version label.** The `scopeText` names `base_sha256`. Building the request on two different workspace
   branches of the same base gives the same bytes.
5. **No enforcement, scored against L.** A mock reply that changes one locked note compiles and is applied (no
   `ws.service.locked`). The MG-1102 oracle and the product both score D_lock = 2 for that cell (one delete plus one
   insert) against the manifest's L.
6. **Repair only on compile errors.** A mock invalid plan gets exactly one repair turn with the bench text; spy delta
   2; `repairs` = 1; no lock-refusal line in the repair.
7. **Planted fidelity records (S9-5, S9-13).** Pass: route `paid`, lock L0, template T_S, context K0, scope X, same
   brief and same `first_request_sha256` as the paired S. Fails, one field each: lock L → `lock_applied`; template
   T_W → `template_mismatch` (S9-5 M3 row lists `lock_applied` as its fail; this adds the template row);
   different `first_request_sha256` or `brief_id` → `request_differs`; context K → `context_given`; route `none` →
   `route_mismatch`; plus the S9-6 codes as in 3.4-6.
8. **Arm order.** S, W and S-nolock appear in the per-brief seeded permutation (FB-011). A planted swap fails
   `seed_mismatch`.
9. **No promotion.** After a cell, the brief's base revision and every person-facing branch are unchanged
   (workspace hashes equal); the lock-free copy is not listed as a candidate.
10. **Reserve, uncertain, consent, leak.** As tests 3.4-7, 3.4-8, 3.4-9 and 3.4-12.

### 4.5 Effort

| Piece | Engineering | Research |
|---|---|---|
| Shared builder (section 2), if not already built for route A or arm S | about 4 h | 1 h |
| Lock-free apply copy as a recorded workspace step, never promoted | about 1.5 h | none |
| Stored-once request, pairing to the S attempt, `first_request_sha256` | about 1 h | none |
| Planted rows and tests 2-9 | about 1.5 h | expected verdicts, 1 h |
| P06: T_S hash and the S-nolock clause text | none | 0.5 h |

About 4 h engineering beyond the shared builder (about 8 h if the builder is new), about 2.5 h research. It splits
into the builder slice and one route slice of about 3 h. Arm S itself (locks applied, same request) is the same
route with the lock table L, so option 2 gets S from this work at no extra cost beyond its own planted rows. The W
template (REV-14 owner question 2) is still a separate gap and is not covered here.

### 4.6 MG rows it extends

| Row | What it gains |
|---|---|
| MG-1043 (KIT-02 operation registry and modes) | the S and S-nolock operations; zero transport under dry-run and mock; S-nolock in the seeded arm order (FB-011) |
| MG-1044 (KIT-03 attempt lineage) | `first_request_sha256`, `paired_attempt_id`, `reply_kind`, `route`, `context_sha256`, `regen_scope_sha256`; the planted rows of test 7 (FB-006) |
| MG-1078 (F39-A) | dry-run and consent coverage (tests 1, 10) |
| MG-1079 (F39-B) | reserve and uncertain coverage (test 10) |
| MG-1080 (F39-C) | `base_plan` and `scope` through the leak scanner |
| MG-1081 (F39-D) | S-nolock runs only in `mg_real_run` |
| MG-1102, MG-1045 | consumers: D_lock scored against the manifest's L by both sides (test 5) |
| MG-1097, MG-1098 | the route is in the zero-send rehearsal (P07) |

MG-1059 is not extended: under `revised_plan`, S-nolock does not use scoped regeneration.

## 5. Open points for engineering and the owner

1. **Base plan.** The S and D requests carry `base_plan`, the base song's MGL text. REV-14 says the base song is
   realised offline from the description. Engineering confirms at specify that each brief's base is an MGL plan
   compiled at the brief seed (0 USD), stored in the manifest with its sha256. If the base is made another way, the
   request carries the MG-453 payload only and the reply kind must be `transaction`.
2. **Reply kind.** Section 2.2 recommends `revised_plan` for S and S-nolock and `transaction` for D. It is fixed at
   P06 and written into the template.
3. **Field names.** The proposed names (`first_request_sha256`, `paired_attempt_id`, `reply_kind`,
   `mg.scoped.request/1`, `mg.region.context/1`) may change at specify. The protocol then uses the engineering names
   (S9 "how to read the clauses").
4. **Timing.** Both routes are paid-path code. They follow the r8plan start rules of their host rows (MG-1078 and
   MG-1079 start at X06). The request builder and planted tests can be drafted PRE on the branch, as MG-1080 allows.
   No route is exercised against a real provider before X06, the qualified release, gates S11-7 and the owner's
   registration.

## 6. Route C: W whole-song

Status: appended 2026-12-09 on the same pins as this file. It closes the W template gap named in section 4.5
(REV-14 owner question 2). It applies under options 2 and 3. Under options 1 and 4 it applies only if P06 makes
master arm A a paid LLM whole-song plan (A = M2, S9-5 note). If the owner picks the product `aisong` route for W
(REV-14 section 17, question 2), this section does not apply, and S and W are no longer one route family. **No paid
run is proposed.** Every test below runs on a mock provider, a transport spy or offline fixtures.

### 6.1 What it sends

W sends the same brief, the same base plan and the same reply kind as S. It sends no scope payload, and no lock is
applied. It asks for the full revised song.

- Template T_W: the T_S request of section 2.1 with **one change**: the `scope` member is absent. Every other member
  is the same key with the same bytes as the paired S request: `schema`, `prompt`, `description`, `hints`,
  `base_plan`, `reply`, `instruction`.
- `reply` = `revised_plan` (section 2.2). The model returns the complete revised MGL 1 plan, as S does.
- The system turn is **the same constant** as for S and S-nolock. So its wording must not assume a scope is present.
  Proposed wording for the change-only sentence (replaces the section 2.1 sentence, which named "the given scope"):
  "Revise the base plan as the change request asks. If a scope is given, change only the material inside it.
  Keep everything the change request does not ask to change the same." The last sentence is REV-14's W instruction
  ("keep everything else the same"). S gets it too, so it is not a difference between the arms.
- The `instruction` sentence is fixed per `reply` value (section 2.1), so S and W get the same one.
- No tools are offered (direct reply, as the bench `DirectMgl` mode). The model id, effort, `max_tokens`, no
  fallback and the unknown-id refusal are the same as for S.
- Repair: at most 1, on a compile error only, with the bench text (comparative_benchmark.cpp:602-604) byte for byte.
  No lock refusal can happen, so the lock line of section 2.1 never appears.
- Built once per brief, from the stored base, by the same builder call as S with the scope mode set to `whole`. It is
  stored before any arm of the brief is dispatched. A failed S send never changes W's stored bytes.

**Comparison with the RC1 whole-song bench route** (read only; `realArmSystemPrompt()` at :425,
`realArmUserText()` at :441):

| Part | RC1 bench route | W (this route) |
|---|---|---|
| System turn | "Write a plan in MGL 1 ... for the person's prompt"; "Write a complete piece (typically 32 to 128 bars) with several sections ... three to six tracks"; "If tools are offered you may use them"; then `mgl::modelReference()` | the shared S/W constant: revise the base plan; keeps the `mgl::modelReference()` tail and the no-imitation sentence; no new-piece length rule; no tool sentence |
| User turn | JSON `prompt`, `hints`, `instruction` ("Write the MGL 1 plan for this prompt. Hints only fill what the prompt text leaves open.") | `mg.scoped.request/1` without `scope`: adds `schema`, `description`, `base_plan`, `reply`; a revise instruction |
| Base song | none: the model writes a new piece | the base MGL plan is in the request |
| Tools | `ToolLoop` arms offer `mgl_check` and `mgl_engines` | none |
| Repair text | :602-604 | the same bytes |
| Plan extraction | `extractMgl()` :514 | the same function |
| Apply | `checkPlan(mgl, seed)`, a fresh compile at the cell seed | the studio plan path over a copy of the base head with an empty lock table, as S-nolock (section 4.1) |
| Driver and input | `cmdBench` in tests/tools/real_validation.cpp; `tuning.json` | the `mg_real_run` paid program (MG-1081); the brief manifest |
| Records | `system_prompt_sha256` (:2437), `transport_attempts_delta` (:2445) | S9-2 core, S9-5 fields, the fields of 6.2 |

The bench route answers a different question: write a new song for a prompt. If W reused it, S and W would differ in
the system turn, the user schema, the presence of the base plan, the tool offer, the apply step and the driver. Scope
would be confounded with route. REV-14 section 3 forbids that.

**Recommendation: W is a mode of the new scoped request builder (scope mode `whole`), not the bench route.** It
reuses only three pieces of the bench code: the `mgl::modelReference()` tail, `extractMgl()` and the repair text.
The bench route stays unchanged, so RC1 records and their reproduction are not touched.

Note for P06: REV-14 section 3 describes W as "the description plus the change request". Under this route W also
gets the base plan. Without it the model cannot keep anything the same, and S and W would differ in more than scope.
The registered arm text should say "the description, the base plan and the change request".

### 6.2 What it records (S9-8, mechanism M2)

Every S9-2 core field on every attempt, as in 3.2. Pre-dispatch values for W:

| Field | W value | Rule and code |
|---|---|---|
| `route` | `paid` | S9-5, `route_mismatch` |
| `lock_table_sha256` | L0, the empty-table hash | S9-8, `lock_applied` |
| `request_template_sha256` | T_W | S9-8, `template_mismatch` |
| `context_sha256` | K0, the empty-context hash | S9-5, `context_given` |
| `regen_scope_sha256` | G, the brief's `whole_song_scope_sha256` | proposed S9-8 item, `scope_not_whole` |
| `repairs` | 0 or 1 | S9-6 (g), `repair_limit` |
| model, effort, seed, order, pins | as S | S9-6 (a)-(f) |

Proposed additions (the same names as sections 2 and 4, may change at specify):
- `first_request_sha256`: the full first request, slots filled;
- `reply_kind` = `revised_plan`;
- `paired_attempt_id`: the paired S attempt of the same brief and replicate;
- `scope_stripped_request_sha256`, written on every **S** attempt: the hash of S's first request with the `scope`
  member removed. Rule: W's `first_request_sha256` equals the paired S value. Code `request_differs`. This makes
  "S and W differ only in scope" a record check, not a claim.

Proposed S9-8 additions for P06 (S9-8 today checks the lock table and the template only):
- `regen_scope_sha256` equals G. Code `scope_not_whole` (as S9-12b).
- `context_sha256` equals K0 is already global (S9-5). It needs no new item.
- The pairing rule above, code `request_differs`.

### 6.3 Template-hash rule

- T_W = sha256 of the canonical first-request bytes (system turn and user turn, in the same framing as T_S) with
  every slot replaced by the empty string. Canonical JSON: sorted keys, compact, LF, UTF-8.
- The `scope` key is **absent** in W, not blanked. So T_W differs from T_S by construction: the blanked T_S bytes
  hold the member `"scope":""`, the blanked T_W bytes do not. Removing that one member from blanked T_S gives
  blanked T_W exactly. T_W also differs from T_D (no `declared_context`).
- The repair text is part of the registered template, as for T_S. W registers the compile-error text only.
- T_W is never the hash of the bench template. A record carrying the bench template hash fails `template_mismatch`.
- T_W is a `<P06>` value in S9-8. A Q-W sub-arm (M6) uses the same T_W over loopback (S9-12).

### 6.4 Scoring locked-note preservation on W output

W applies no locks, but it is scored against **the brief's lock set**, exactly like S.
- L comes from the brief manifest (`lock_set_sha256`), never from the workspace lock table, which is L0 for W.
- O = the output note tuples inside the same tracks and tick ranges, after normalising to 480 PPQ (REV-14 4.1).
- P = |L ∩ O| / |L| and D_lock = |L \ O| + |O \ L|, computed twice: by the product and by the MG-1102 oracle.
- Tracks are matched by track id and General MIDI program, with no tolerance. So a W plan that renames a locked
  track, or changes its program, loses every locked note of that track. A W plan that shortens the song loses the
  locked notes past its end. Both follow from the exact rule. The report says so.
- Locked chord symbols are compared too and reported as a secondary count, not folded into P.
- E = D_lock + R_scope, with the brief's scope checks applied to the scope region of W's output.
- No accepted plan after the repair: no output. E = E_max (REV-14 4.2). With O empty, P = 0. Open point for P06:
  Settled (rev 2026-12-09): the protocol draft at 03e08ce71 scores every no-output cell the same way in every arm,
  a failed W cell, a failed S compile and an S lock refusal alike: P = 0/|L|, E = E_max. "Base kept" for a refused S
  is a labelled sensitivity analysis only.

### 6.5 Inherited rules

As route B (4.3): offline default and recorded consent; no fallback and no silent switch (a refused W cell is never
replaced by an S, E0, bench or Qwen output); worst-case reservation before each request against the share cap and
the 400 USD cap; uncertain never resent; save before send; key rollover announced; model ids matched; raw-media and
leak checks; no tools, so MG-1101 does not apply. The lock-free copy lives only inside the cell's own workspace. It
is never promoted, merged into the base or offered to a person.

Cost note: under `revised_plan` both S and W return a full plan, so the output size is similar. W's input is a little
smaller (no scope payload). REV-14's planning price of twice S for W stays a safe upper bound. The dry-run gives the
real worst case per cell.

### 6.6 Acceptance tests (mock provider, transport spy, offline fixtures only)

1. **Dry-run sends nothing.** `--dry-run yes` on two dev briefs with S and W: the spy (`mg::qt::TransportCounters`:
   `attempts`, `hostLookups`, `networkObjects`) shows a delta of 0 on all three. `dry-run.json` has `sent` = 0 and a
   `worst_usd` per W cell. Each W attempt record has status `not_sent` and its pre-dispatch fields: route `paid`, L0,
   K0, T_W, G.
2. **Template golden.** Blanking the slots of a built W request gives the checked-in golden bytes and T_W. The golden
   equals the T_S golden with the `"scope":""` member removed, byte for byte. A W request built with a scope fails
   `template_mismatch`. A W template with the lock-refusal repair line fails `template_mismatch`. A planted record
   with the bench template hash fails `template_mismatch`.
3. **Planted-record fail.** Pass record (M2 row of S9-5): route `paid`, lock L0, template T_W, context K0, scope G,
   1 call, model pinned = served, effort medium, `first_request_sha256` = paired S `scope_stripped_request_sha256`.
   Fail records, one field each: template T_S → `template_mismatch`; lock L → `lock_applied`; context K →
   `context_given`; route `none` → `route_mismatch`; scope X → `scope_not_whole`; a different first-request hash →
   `request_differs`; served model differs → `model_mismatch`; effort low → `effort_mismatch`; 2 repairs →
   `repair_limit`; an attempt after an `uncertain` one → `resend_uncertain`; swapped arm order → `seed_mismatch`;
   `regen_scope_sha256` missing → `field_missing`.
4. **S-W byte difference limited to the scope field.** On two dev briefs, build S and W. The system turns are
   byte-equal. The canonical user turns differ in exactly one member: S has `"scope":{...}` at its sorted place, W has
   no such member; every other byte is equal. The registered repair text, `max_tokens`, model and effort are equal.
   Planted changes each fail: a different `instruction` sentence in W; `base_plan` dropped from W; a changed `hints`
   value; a different system turn. Building W on two workspace branches of the same base gives the same bytes.
5. **Scoring with the brief's lock set.** On a dev brief, mock W replies, scored by the product and the MG-1102
   oracle, with equal results: all locked notes kept → P = 1, D_lock = 0; one locked note's velocity changed →
   D_lock = 2, P = (|L| - 1) / |L|; one locked track renamed → every note of that track counted lost; song shortened
   by its last locked bar → those notes lost; no accepted plan after the repair → E = E_max. The workspace lock
   table is L0 in every case; the score uses the manifest's L.
6. **Repair only on compile errors.** A mock invalid plan gets exactly one repair turn with the bench text; spy delta
   2; `repairs` = 1; no lock-refusal line.
7. **No promotion.** After a W cell, the base revision and every person-facing branch are unchanged; the lock-free
   copy is not listed as a candidate.
8. **Bench route untouched.** The W operation does not call `realArmSystemPrompt()` or `realArmUserText()`; the
   existing bench tests and goldens pass unchanged.
9. **Mock is never a result; reserve, uncertain, consent, leak; determinism.** As tests 3.4-2, 3.4-7, 3.4-8, 3.4-9,
   3.4-12 and 3.4-11 for W.

### 6.7 Effort

| Piece | Engineering | Research |
|---|---|---|
| `whole` scope mode in the builder; the shared scope-neutral system constant | about 1 h | system text review, 0.5 h |
| W kit operation: apply over the L0 copy (reuses route B's lock-free copy step) | about 1 h (about 2.5 h if route B is not built) | none |
| `scope_stripped_request_sha256`, pairing to S, `regen_scope_sha256` = G | about 0.5 h | none |
| Template golden and the S-W byte-difference test (tests 2, 4) | about 1 h | none |
| Planted rows and scoring tests (3, 5) on the MG-1044 checker and the MG-1102 oracle | about 1.5 h | expected verdicts and P values, 1 h |
| Safety tests (1, 6-9) on the MG-1078/1079 harness | about 0.5 h | none |
| P06: T_W hash, W arm text with the base plan, the S9-8 items, P for a failed cell | none | 1 h |

About 5.5 h engineering beyond the shared builder (about 7 h without route B; about 11 h if the builder is also new),
about 2.5 h research. Under cycle-time rule 7 it splits into two slices of 3 h or less: (c1) the `whole` mode, the
system constant, T_W, the pairing hash and tests 2 and 4 (about 2.5 h); (c2) the W operation, the other record
fields, planted rows and tests 1, 3 and 5-9 (about 3 h, if route B's lock-free copy exists).
Slice (c1) should land with the builder slice (a), because the shared system wording changes T_S too. If T_S is
registered first with the scope-only wording, T_S changes and must be re-registered.

### 6.8 MG rows it extends

| Row | What it gains |
|---|---|
| MG-1043 (KIT-02 operation registry and modes) | the W operation with its version; zero transport under dry-run and mock; W in the seeded arm order (FB-011) |
| MG-1044 (KIT-03 attempt lineage) | for W: `route`, `context_sha256`, `regen_scope_sha256`, `first_request_sha256`, `paired_attempt_id`, `reply_kind`; for S: `scope_stripped_request_sha256`; the planted rows of test 3 (FB-006, FB-015) |
| MG-1078 (F39-A) | dry-run and consent coverage of W (tests 1, 9) |
| MG-1079 (F39-B) | reserve and uncertain coverage of W (test 9) |
| MG-1080 (F39-C) | `base_plan` in W's request through the leak scanner |
| MG-1081 (F39-D) | W runs only in `mg_real_run`, never as a test and never through `cmdBench` |
| MG-1102, MG-1045 | consumers: W scored against the manifest's L by both sides, including the renamed-track and empty-output cases (test 5) |
| MG-1097, MG-1098 | W is in the zero-send rehearsal (P07) |

MG-1059 is not extended: W does not use scoped regeneration. The bench route (src/evolution/comparative_benchmark.cpp,
tests/tools/real_validation.cpp) is not changed by any row. Research allocates no id.
