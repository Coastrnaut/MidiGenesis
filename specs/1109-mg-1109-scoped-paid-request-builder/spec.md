# Feature Specification: Scoped paid request builder, modes S, W and S-nolock (MG-1109)

**Feature Branch**: `round8/mg-1042-1110-expkit` (spec folder `specs/1109-mg-1109-scoped-paid-request-builder`)

**Created**: 2026-12-09

**Status**: Draft (pipelined: specify..analyze; implement starts at X06 after MG-1043, MG-1044, MG-1078..MG-1081)

**Input**: User description: "MG-1109: scoped paid request builder with modes S, W and S-nolock on a new paid route
beside the whole-song bench route (which stays byte-unchanged); shared scope-neutral system constant;
mg.scoped.request/1 user turn; template hashes T_S/T_W; first_request_sha256 and scope_stripped_request_sha256;
stored-once requests; lock-free recorded copy never promoted; refusal_code writer from the plan path; 13
mock/zero-transport tests; arm D and continuity oracle held; rule-7 split into slices a, c1, b1, b2, s, c2."

Sources (read on research/paper; the template wording and route rules are taken from these files at implement
time and are not copied here): `docs/lab/research-review-audit/design-gap-routes.md` at f7dbb4411 (sha256
d79d3a3ddc7171a7edb48143cdd7964f24faeaf952f702ad75dc337941228dbf) sections 1, 2, 4 and 6; `docs/lab/research-review-audit/round8-amendments-study400.md`
at f28633904 (sha256 9e26955354882ee2fb83381ef9c5d4def67638a7fb5762874561d2e5a4e77170) section 3;
`option3-400-proposal.md` at f0037281d; `t4-refusal-code-check.md` at f7dbb4411 section 4. Owner decision relayed
by the PM: "i agree, as you recommneded".

## Clarifications

### Session 2026-12-09

- Q: Where do the builder and the arm operations live? → A: The pure request builder (bytes and hashes only) is
  Qt-free in `src/evolution/scoped_request.{h,cpp}` beside the bench route, in mg_core; the S, S-nolock and W apply
  steps are kit operations under `tools/evidence/kit/ops/scoped/` (MG-1043) that `mg_real_run` calls.
- Q: How is the about 16.5 h of work split under cycle-time rule 7? → A: Six slices, each 3 h or less, as study400
  3.6: (a) builder, system constant, T_S golden; (c1) `whole` mode, T_W, scope-stripped hash, tests 2 and 4 (lands
  with a); (b1) stored-once request, S-nolock pairing, test 3; (b2) lock-free copy, no promotion, tests 6-8; (s) S
  operation, `refusal_code`, test 5; (c2) W operation, planted rows, tests 1 and 9-13. They stay one MG id with one
  tasks.md phase per slice; the layout is reported to the PM (no new ids allocated by this agent).
- Q: What is the lock-refusal repair line of T_S? → A: One fixed line naming `ws.service.locked` and the refused
  lock, taken from design-gap-routes.md 2.1 at implement time; it is part of T_S and absent from T_W.
- Q: Where do model id, effort and max tokens come from? → A: From the registered study profile (MG-1079), which
  must equal the bench route's pinned model and effort; a difference is refused before send
  (`model_mismatch`/`effort_mismatch`). The builder does not hard-code them.
- Q: What is the request size limit? → A: `max_request_bytes` in the study profile (default 400000 bytes of
  canonical first request); a larger request is refused before send (`request_too_large`) with its size.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - One builder makes the S request and its template hash (Priority: P1)

For each brief of a registered 400 USD study, the builder makes the first request of arm S: one system turn (a new
shared, scope-neutral constant with the `mgl::modelReference()` tail and the no-imitation sentence) and one user
turn, a canonical JSON object `mg.scoped.request/1` (sorted keys, compact, LF, UTF-8) with `schema`, `prompt`,
`description`, `hints`, `base_plan`, `scope` (the MG-453 region payload of the brief's scope, built from the locked
base, its version label the brief's `base_sha256`), `reply` = `revised_plan` and a fixed `instruction`. It returns
the request bytes, `first_request_sha256`, `request_template_sha256` (slots blanked) and, for S,
`scope_stripped_request_sha256`.

**Why this priority**: every other mode and test rests on it (slice a).

**Independent Test**: build S for two dev briefs; compare the blanked bytes with the checked-in T_S golden; build
twice; build on two workspace branches of the same base.

**Acceptance Scenarios**:

1. **Given** a dev brief, **When** S is built, **Then** the blanked bytes equal the T_S golden and its sha256 is T_S.
2. **Given** the same brief built twice, **When** compared, **Then** `first_request_sha256` is equal (determinism).
3. **Given** two workspace branches of the same base, **When** S is built on each, **Then** the bytes are equal.
4. **Given** the built request, **When** the bench route's template hash is computed, **Then** it differs from T_S,
   and a record carrying it fails `template_mismatch`.

---

### User Story 2 - W is S without the scope member (Priority: P1)

W is the builder in scope mode `whole`: the same system turn and the same user-turn members as the paired S request,
with the `scope` member absent (not blanked). W's `first_request_sha256` must equal S's
`scope_stripped_request_sha256`.

**Why this priority**: "S and W differ only in scope" must be a record check (slice c1).

**Independent Test**: build S and W for two dev briefs; diff the canonical user turns; plant changes in W.

**Acceptance Scenarios**:

1. **Given** S and W of a brief, **When** compared, **Then** the system turns are byte-equal and the user turns
   differ in exactly the `scope` member; W's `first_request_sha256` = S's `scope_stripped_request_sha256`.
2. **Given** blanked W bytes, **When** compared with the T_S golden minus its `"scope":""` member, **Then** they are
   byte-equal (T_W golden).
3. **Given** W planted with a different `instruction`, a dropped `base_plan`, a changed `hints` value or a different
   system turn, **When** checked, **Then** each fails `request_differs`; a W built with a scope fails
   `template_mismatch`.

---

### User Story 3 - S-nolock sends S's stored bytes and applies to a lock-free copy (Priority: P1)

The S request of a brief is built once and stored before any arm of the brief is dispatched. S-nolock sends the
stored bytes unchanged (same `first_request_sha256`, `paired_attempt_id` = the S attempt). Its reply is applied over a
recorded copy of the base head whose lock table is empty (L0). The copy lives only in the cell's own workspace, is
never promoted, merged or offered as a candidate. Scoring uses the brief manifest's lock set L.

**Why this priority**: slices b1 and b2.

**Independent Test**: mock provider; planted S send failure; a mock reply that changes one locked note.

**Acceptance Scenarios**:

1. **Given** a stored S request, **When** S-nolock is dispatched, **Then** its first request is byte-equal; a planted
   one-byte change fails `request_differs`.
2. **Given** a planted S send failure, **When** S-nolock runs, **Then** its stored bytes and hash are unchanged.
3. **Given** a mock reply changing one locked note, **When** S-nolock applies it, **Then** it compiles and applies
   (no `ws.service.locked`), and D_lock = 2 against L, equal in the product and the MG-1102 oracle.
4. **Given** a finished cell, **When** the workspace is read, **Then** the base revision and every person-facing
   branch are unchanged and the lock-free copy is not listed as a candidate.

---

### User Story 4 - S applies with locks and writes the typed refusal code (Priority: P1)

S applies the returned plan through the studio plan path over the base head with lock table L. A change to locked
material is refused with `ws.service.locked`; the attempt record gets `status` `refused` and `refusal_code` =
`ws.service.locked` verbatim (from the plan-path result, never via MCP, where it is renamed). Exactly one repair turn
follows; a second refusal or failed compile ends the cell with no output: P = 0/|L|, E = E_max.

**Why this priority**: slice s; funding rule T4.

**Independent Test**: mock replies: one lock-changing, then one again; and one compile error.

**Acceptance Scenarios**:

1. **Given** a mock reply that changes a locked note, **When** S applies it, **Then** the record has `refused` and
   `refusal_code` `ws.service.locked`; one repair follows (spy delta 2).
2. **Given** a second refusal, **When** the cell ends, **Then** there is no output and P = 0/|L|, E = E_max.
3. **Given** a compile error in W or S-nolock, **When** repaired, **Then** exactly one repair turn with the bench
   compile-error text follows, `repairs` = 1, and no lock-refusal line appears.

---

### User Story 5 - Safe by construction: zero transport, mock is never a result, bench untouched (Priority: P1)

Every test runs on a mock provider or zero transport. Under `--dry-run` the spy counters (`attempts`,
`hostLookups`, `networkObjects`) show delta 0 and every attempt record is `not_sent` with its pre-dispatch fields.
The route runs only inside `mg_real_run` (MG-1081), never from CTest and never through `cmdBench`. The bench route
(`realArmSystemPrompt()`, `realArmUserText()`) is not called and its tests and goldens pass unchanged.

**Why this priority**: slice c2; no paid call is ever a test.

**Independent Test**: dry-run S, W and S-nolock on two dev briefs; planted records; reserve, uncertain, consent and
leak cases from MG-1078/1079/1080.

**Acceptance Scenarios**:

1. **Given** dry-run on two dev briefs, **When** run, **Then** spy deltas are 0, `sent` = 0 and each cell has a
   `worst_usd`.
2. **Given** planted fidelity records for S (S9-7), W (S9-8) and S-nolock (S9-9), **When** the MG-1044 checker
   runs, **Then** the pass record passes and each one-field change fails with its code (`template_mismatch`,
   `lock_applied`, `context_given`, `route_mismatch`, `scope_not_whole`, `request_differs`, `model_mismatch`,
   `effort_mismatch`, `repair_limit`, `resend_uncertain`, `seed_mismatch`, `field_missing`).
3. **Given** a registered mode, **When** a mock provider answers, **Then** the attempt is marked `mock` and any
   report or promotion that cites it as a result is refused (mock is never a result); a reserve shortfall refuses before send (spy 0); an uncertain attempt is charged and not resent
   after a simulated restart; consent denied sends nothing and writes no substitute; a planted secret and private
   path in a dev brief appear in no log, record or manifest.
4. **Given** the CTest list, **When** scanned, **Then** no test runs the paid route.

### Edge Cases

- A brief without a stored base plan (base not an MGL plan compiled at the brief seed) is refused at build time
  (`base_plan_missing`); the `transaction` reply kind is not built here.
- An arm D request, `declared_context` member or T_D template is never built under this feature (held until A5).
- A failed S cell is never replaced by an S-nolock, W, E0, bench or Qwen output (no silent switch).
- A request whose canonical bytes exceed the study profile's `max_request_bytes` (default 400000) is refused
  before send (`request_too_large`) with the measured size.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A Qt-free builder MUST make the first request for modes `S`, `S_nolock` and `W` from a brief
  manifest entry (prompt, description, hints, base plan with sha256, scope, lock set) per US1-US3.
- **FR-002**: The system turn MUST be one shared constant whose wording is the scope-neutral text of
  design-gap-routes.md 6.1, with the `mgl::modelReference()` tail and the no-imitation sentence; its sha256 is
  recorded per run.
- **FR-003**: The user turn MUST be canonical `mg.scoped.request/1` JSON; `scope` is built once from the locked base
  with the `base_sha256` version label; W omits `scope`.
- **FR-004**: The builder MUST return `first_request_sha256`, `request_template_sha256` (every slot replaced by the
  empty string; slots as design-gap-routes.md 2.1) and, for S, `scope_stripped_request_sha256`.
- **FR-005**: T_S and T_W goldens MUST be checked in. Line 1 of T_W (the blanked first request) equals line 1 of T_S
  with the bytes `,"scope":""` removed, byte for byte; the repair lines follow line 1: T_S carries the compile-error
  line and then the lock-refusal line, T_W carries only the compile-error line, byte-equal to T_S's. (Wording note,
  research rulings 2026-12-10 section 21, a5 item 6a: the earlier "T_W = T_S minus its `"scope":""` member byte for
  byte" was literally false for the whole template file; no FR or SC id changes.)
- **FR-006**: Requests MUST be built and stored once per brief before any arm of that brief is dispatched;
  S-nolock sends S's stored bytes; W's `first_request_sha256` must equal S's `scope_stripped_request_sha256`
  (`request_differs`).
- **FR-007**: S MUST apply through the studio plan path with lock table L and write `refusal_code` verbatim from the
  plan-path result; at most one repair; second failure → no output, P = 0/|L|, E = E_max.
- **FR-008**: S-nolock and W MUST apply over a recorded lock-free copy (L0) that is never promoted, merged or listed
  as a candidate; scoring uses the manifest's L.
- **FR-009**: The repair turn MUST reuse the bench compile-error text byte for byte; the lock-refusal line (S only)
  is part of T_S's registered template.
- **FR-010**: Each attempt record MUST carry `route` `paid`, `lock_table_sha256`, `request_template_sha256`,
  `context_sha256` (K0), `regen_scope_sha256` (X for S and S-nolock, G for W), `first_request_sha256`,
  `paired_attempt_id` (S-nolock, W), `reply_kind` `revised_plan`, `refusal_code` when refused.
- **FR-011**: The bench route (comparative_benchmark.cpp :425, :441) and `cmdBench` MUST stay byte-unchanged; the new
  route reuses only `mgl::modelReference()`, `extractMgl()` and the repair text.
- **FR-012**: The route MUST run only from `mg_real_run` (MG-1081) with MG-1078 consent and dry-run, MG-1079 reserve
  and study profile and MG-1080 leak scan; no CTest entry may run it.
- **FR-013**: The 13 tests of study400 3.3 MUST exist and run on a mock provider or zero transport only.
- **FR-014**: No arm D path, `declared_context`, T_D, `transaction` reply or continuity oracle is built (held until A5);
  the system constant does not mention context, so a later T_D changes neither T_S nor T_W.

### Key Entities

- **Scoped request**: system bytes, user bytes, mode, hashes (first, template, scope-stripped).
- **Stored request record**: brief id, mode, bytes path, hashes, stored-at, built from base sha256.
- **Lock-free copy**: cell id, workspace operation id, lock table L0, never promoted.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 13 of 13 tests of study400 3.3 pass on mock or zero transport; total real sends 0.
- **SC-002**: T_S and T_W goldens match; S-W differ in exactly one member on 2 of 2 dev briefs.
- **SC-003**: Every planted one-field record fails with its code (12 codes) and the pass record passes.
- **SC-004**: Existing bench tests and goldens pass unchanged; the bench source files have no diff.

## Assumptions

- Dependencies: MG-1043, MG-1044, MG-1078, MG-1079, MG-1080, MG-1081 (study400 3.5); MG-1059 is not a
  predecessor (no scoped regeneration under `revised_plan`). Consumers: MG-1045 and MG-1102 (scoring), MG-1097 and
  MG-1098 (zero-send rehearsal). The plan entry takes the dependency line in the next amendment window.
- Funding link T5: MG-1109 recorded pass on the qualified release is named in the funding decision record.

- Each brief's base is an MGL plan compiled at the brief seed (0 USD), stored in the manifest with its sha256
  (design-gap-routes 5.1); otherwise `base_plan_missing`.
- Reply kind `revised_plan` for S, S-nolock and W (design-gap-routes 2.2).
- Field names are the research-proposed ones; the protocol uses these engineering names.
- P06 values (T_S, T_W hashes, arm text) are registered by research after this feature records them.

## Out of Scope

- Any paid call, registered run or real provider before X06, the qualified release and the owner's registration.
- Arm D (route A), the continuity oracle, MG-1059 scoped regeneration.
