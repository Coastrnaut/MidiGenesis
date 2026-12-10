# Round 8 amendment notes for the 400 USD study: MG-1044, MG-1079, MG-1109

Status: research proposal for the lead's next amendment window, sent through the PM, 2026-12-09 (EST). Research
edits no spec, no ledger, no plan and no src/ file. It allocates no id. Every test named here runs on a mock
provider, a transport spy or offline fixtures. **Zero paid calls.** No run output was read. out/, the holdout, its
backup and MidiGenesis-out were not opened or searched.

## 0. Sources and pins

Plan rows, read only with `git show round8/integ:<path>` at e8fadff6d (local branch; origin/round8/integ is at
8e42fb39e):
- `docs/lab/engineering/rounds/round8/round8-plan.md`: MG-1044 (lines 209-211), MG-1079 (365-367), MG-1109
  (509-511), and the neighbours MG-1043, MG-1078, MG-1080, MG-1081;
- `docs/lab/engineering/rounds/round8/planning/fold-register.md`: S-8 fields (line 30), "MG-1044 protocol clauses"
  (69-76), "400 USD study staging" (88-102), "MG-1109 specify input" (104-111);
- `docs/lab/engineering/rounds/round8/round8-master-plan.md`: R8F32-AC01..AC06 (1004-1009), R8F39-AC01..AC06
  (938-943).

Research inputs on research/paper (file sha256 of the committed blob):

| File (docs/lab/research-review-audit/) | Last commit | sha256 |
|---|---|---|
| t4-refusal-code-check.md | f7dbb4411 | 1cd2b93898ce136569ca4c0719b47f72394afc1c741a79b342f1cd89a3f65721 |
| design-gap-routes.md | f7dbb4411 | d79d3a3ddc7171a7edb48143cdd7964f24faeaf952f702ad75dc337941228dbf |
| option3-400-redteam.md | 315f27e97 | 18115f930d12f73d006dbcd98899bb1220fad7e4a4b5a6bea5c2cb3f6ef50bbe |
| rc1-supplement-spend-plan.md | 943095e2f | 0802454d5c0908be43799b7a33c52a4121a757398ef99d519c87bdc109174205 |
| study400-funding-triggers.md (adopted, sealed) | aa9786350 | 2473eaf43e3e1dfbc513907f6d7c4702b04a907cab9a2a119f75d6e7dc171851 |

Product code read on research/paper (read only): `tests/tools/real_validation.h:8-26`,
`tests/tools/real_validation.cpp:28-48, 400-440, 4731-4890`, `include/midigenesis/ai/key_ring.h:31-40`,
`src/ai/key_ring.cpp:278, 369`, `src/cli/studio_keys.cpp:193`, `tests/r6/multikey/multikey_check.cpp:412`.

Why now: the adopted funding note makes T4 and T5 depend on these three rows. T4 is "unknown" (counted as not met)
if the refusal code is not a recorded field. T5 needs MG-1078, MG-1079 and the paid-route id (MG-1109) recorded pass
on the qualified release. An unknown T4 drops S-nolock; a failed T5 releases the whole paid family.

**Held, not proposed here:** the arm-D planner path (design-gap-routes.md route A, template T_D,
`declared_context`) and the independent continuity oracle (proposed MG-1111 in the funding note). Both stay held with
no id until the A5 pilot, as the fold register already says. Nothing below needs them. Where a proposal touches D, it
only keeps the door open (no hash or field that D would later have to change).

## 1. MG-1044: typed refusal code on the attempt record

### 1.1 Current row (round8-plan.md lines 209-211)

> **Dependency:** MG-1025, MG-1043. **Scope:** attempt lineage, artifact integrity, sanitized view, atomicity,
> curated collection, replay with no model call; reuses manifest/journal/index.csv. ... Start: PRE (additive;
> registered-run rules in runner_checks.cpp, freeze.cpp, build_record.cpp unchanged until X06). Files:
> tools/evidence/kit/records. Shared files: S9. **Acceptance:** R8F32-AC01..AC06.

Folds already on it (fold-register.md): S-8 fidelity fields (lock-table hash, request-template hash, endpoint host);
FB-011 planted swap; FB-015 index.csv re-check; S9-12a, S9-12b and the S9-5 table (fields `route`, `context_sha256`,
`regen_scope_sha256`; codes route_mismatch, context_mismatch, context_empty, context_given, pair_differs,
scope_not_whole); the first-request hash and `request_differs`.

Gap: none of these names a refusal code. The master plan's minimal record has a free `reason` field only. S9-7 (arm
S: "Every lock refusal carries `ws.service.locked`. Code `refusal_code_missing`.") and the S9-13 checker codes are
not in the fold.

### 1.2 Proposed change

Add to fold-register.md, beside "MG-1044 protocol clauses" (text as in t4-refusal-code-check.md section 4):

1. A typed field `refusal_code` on every attempt record, separate from the free `reason`. It holds the workspace
   error code verbatim. For a lock refusal that is `ws.service.locked`. Never the MCP rename `mcp.compile.locked`
   (src/mcp/authoring_tools.cpp:156). It is empty unless `status` is `refused`.
2. Fold S9-7 and the S9-13 checker code list (s9-s11-protocol-clauses.md at 297361a3a) into the MG-1044 specify
   input, next to S9-12a and S9-12b.
3. Checker codes: `refusal_code_missing` when a refused S or S-nolock attempt has an empty code (as in the T4 check);
   `field_missing` when the field itself is absent. (D is covered by S9-12a already; it stays held.)
4. A repair attempt carries its own code. The checker and T4 read the first attempt only; lineage (R8F32-AC01) links
   the repair to it.
5. Recommended in the same window: a closed `status` set on the attempt record that covers the funding note's
   values: `ok`, `refused`, `provider_error`, `uncertain`, `invalid_export`, `not_sent`, `not_run`. T2 and T4 read
   these names. A free string would make T2 unknown in the same way.
6. Writer: MG-1109 (section 3) writes the code from the plan-path `Result`. MG-1044 owns the field and the check.

This changes no FR of a run of record. The bench route and its records stay byte-unchanged. MG-1044 is not yet
specified, so the fold goes in before its specify step and needs no re-gate.

### 1.3 Acceptance tests (planted records on mock transport; zero paid calls)

1. Planted S record, `status` `refused`, `refusal_code` = `ws.service.locked`: passes.
2. The same record with the field removed: fails `field_missing`.
3. `status` `refused` with an empty code: fails `refusal_code_missing`.
4. `status` `ok` with a non-empty code: fails (proposed code `refusal_code_unexpected`; name may change at specify).
5. A compile failure (`invalid_export` or an MGL error code) is not recorded as `refused` and never carries
   `ws.service.locked`.
6. A record whose code is `mcp.compile.locked`: fails `refusal_code_missing` (the literal workspace code is
   required).
7. Repair lineage: first attempt refused, repair attempt `ok`. The checker reports the first attempt's code; the
   repair is linked, not a new independent unit (R8F32-AC01 negative).
8. A status outside the closed set: fails at record validation (if item 1.2-5 is taken).
9. Bench route untouched: existing comparative_benchmark tests and goldens pass unchanged.

### 1.4 Files likely touched (read-only check)

- tools/evidence/kit/records (the row's own folder; it is not on research/paper and not in
  round8/integ's tree at e8fadff6d, so it is created by the kit rows);
- the checker's planted-record fixtures beside it;
- no change in src/cli/studio_plan.cpp (:283 already returns `ws.service.locked`), src/workspace/service.cpp
  (:555, :586) or src/cli/studio_core.cpp (:171 maps it to exit 7).

### 1.5 Dependencies

Unchanged: MG-1025, MG-1043. Consumer: MG-1109 (writer). No new predecessor.

### 1.6 Effort

About 1.5 h engineering (one field, two codes, one planted family, the status set). Research: about 0.5 h for the
expected verdict per planted record. Fits inside MG-1044's own slice; no split needed.

## 2. MG-1079: configurable cap, shares, end date and opening balance

### 2.1 Current row (round8-plan.md lines 365-367)

> **Dependency:** MG-1078. **Scope:** cumulative share cap vs per-attempt allowance, durable reserve, uncertain
> requests never resent, deadlines, truncation (album bible 4096 at :3304). Handle F39-B; group G18 (Wave 4). Start:
> X06. Files: src/ai/budget.cpp, key_ring.cpp, src/workspace/provider_budget.cpp, provider_pause.cpp,
> provider_audit.cpp. **Acceptance:** R8F39-AC02, AC03, AC05.

Gap (option3-400-redteam.md RT-04; rc1-supplement-spend-plan.md section 0): the money limits are compile-time
constants.
- `tests/tools/real_validation.h:21-23`: shares research 500, engineering 400, reserve 100 ("owner-only and no flag
  selects it"); `:26` opening seed 91.711733, outside the combined cap.
- `include/midigenesis/ai/key_ring.h:33`: combined cap 1000 USD (`kCombinedCapMicros`); `:39` hard stop
  `2026-12-13T04:59:00.000Z` (2026-12-12 23:59 EST); `:32` 200 USD per key.
- `--cap` is clamped to the share. The 100 reserve cannot be selected. Changing any of this needs a build change.

So the frozen build cannot run the 400 USD study at all: its ring is the RC1 ring, its end date is 2026-12-12, and
its opening balance sits outside the cap. The spend plan confirms the 100 reserve is unselectable on the frozen
build. None of this is a fault of the frozen build. It is the reason the next build needs a profile.

### 2.2 Proposed change

Add to the MG-1079 scope (fold-register text for the amendment window):

1. **Budget profile.** A canonical JSON file, proposed schema `mg.budget_profile/1` (name may change at specify),
   parsed in the Qt-free core next to key_ring (no Qt, no network). Fields: `profile_id`; `combined_cap_usd`;
   `per_key_cap_usd`; `shares[]` (each `name`, `amount_usd`, `selectable`: true, or false = owner-only);
   `hard_stop_utc`; `opening_balance` (`amount_usd`, `inside_cap`: true or false); `key_labels[]` (the keys
   this profile may use); `ledger` (its own key-ring ledger path).
2. **Default profile = today's constants.** With no profile given, the program behaves exactly as the frozen build:
   1000 combined, research 500, engineering 400, reserve 100 owner-only, stop 2026-12-12 23:59 EST, opening balance
   outside the cap. RC1 reproduction stays byte-identical.
3. **Study profile rules** (a profile whose `profile_id` is a study, not the RC1 default):
   - the combined cap is counted over every key and every process (the existing cross-process spend lock);
   - no opening balance outside the cap: `inside_cap` must be true or the amount 0;
   - its own `hard_stop_utc`, its own ledger, so RC1 spend never counts toward it and it never counts toward RC1;
   - only the listed `key_labels`; a key label already present in another profile's ledger is refused (dedicated
     study keys).
4. **Owner-only shares** stay unselectable by any flag. A profile may open one only by an appended ledger entry that
   quotes the owner (the same pattern as the opening-balance file), never by a flag. Example for the study: the
   80 USD reserve and the main block open only after the funding decision record; the 28 USD pilot share (amendment 001, 35c4038c3) is the only
   one open before it (funding note sections 7-8). The amounts are set by the protocol at P06 and P08, not here.
5. **Profile pin.** The profile's sha256 is recorded in result.json, in every wire dispatch line and in the attempt
   record. A changed profile after the first dispatch of a run refuses before the next send.
6. **Second guard, documented.** The study runbook (one section in the existing privacy and security guide, no new
   doc, keeping the 39-document cap) says: the study uses fresh keys made only for it; each key's provider console
   limit is set by the owner; the console limits sum to at most the study cap (400). The program cannot check the
   console. So `--preflight yes` under a study profile prints the reminder and is blocked until the ledger holds an
   appended owner attestation entry (date, key labels, the summed console limit). Research suggests this; the lead
   may keep it as documentation only.
7. **Block start rule support (small).** `--preflight yes --block-worst <usd>` reports ready only if the remaining
   cap under `--cap` covers the block's dry-run worst case. This serves RT-04's "replicates in blocks of 10" without a
   paid call. Optional; it can also live in MG-1078's dry-run.

### 2.3 Acceptance tests (mock keys, mock clock, transport spy; zero paid calls)

1. **Default golden.** No profile: `spend-total` and `--preflight yes` output equal the frozen build's fixtures byte
   for byte. tests/r6/multikey/multikey_check.cpp (:412 hard-stop literal) and
   tests/qt/test_real_validation_connect.cpp pass unchanged.
2. **Study cap 400.** Planted study ledger: spent 385, reserved 0. A request with worst case 16: refused before send
   (`real.cap` or `keyring.combined_cap`), spy delta 0.
3. **Dry-run proof of `--cap 390`.** Committed + in flight + worst > 390 refuses; the same request at 389.99 total
   passes; spy delta 0 in both.
4. **Across keys.** Five mock keys with announced rollover: spend on keys 1 and 2 counts toward one 400 total;
   rollover does not reset it.
5. **Across processes.** Two concurrent mock runs under the spend lock: the sum of reserved and spent never passes
   400 (no overflow on concurrent reservations, R8F39-AC02 negative).
6. **Opening balance.** Study profile with `inside_cap` true and 10 USD: room is 390. Study profile with
   `inside_cap` false and a non-zero amount: profile refused at load (proposed code `budget.opening_outside_cap`).
7. **End date.** Mock clock 1 ms before the profile's stop: allowed. At the stop: refused `keyring.hard_stop`. The
   default profile still stops at 2026-12-13T04:59:00.000Z.
8. **Shares.** `--share` naming an owner-only share: usage exit, nothing sent. `--cap` above the share is clamped.
   An owner-quoted ledger entry opens the share; a flag never does.
9. **Dedicated keys.** A key label found in the RC1 ledger: refused under the study profile (proposed code
   `keyring.key_not_dedicated`). A key not in `key_labels`: refused.
10. **Profile pin.** Profile edited after the first dispatch: next request refused (proposed code
    `budget.profile_changed`); the profile sha256 is on every dispatch line.
11. **Attestation.** Study preflight with no owner attestation entry: blocked (exit 3), reminder printed; with one:
    ready.
12. **Existing items stay.** R8F39-AC02 (budget), AC03 (uncertain, no resend), AC05 (truncation) pass under both
    profiles.

### 2.4 Files likely touched (read-only check)

- include/midigenesis/ai/key_ring.h (:31-40 constants become the default profile), src/ai/key_ring.cpp (:278 legacy
  cap mapping, :369 hard-stop compare);
- include/midigenesis/ai/budget.h, src/ai/budget.cpp (row's own files);
- tests/tools/real_validation.h (:21-26), tests/tools/real_validation.cpp (:28-48 help text, :400-440 guard,
  :4731-4890 spend-total and preflight), or their new home in `mg_real_run` after MG-1081;
- src/cli/studio_keys.cpp (:193 message names the combined cap);
- src/workspace/provider_budget.cpp, provider_pause.cpp, provider_audit.cpp (row's own files);
- tests/r6/multikey/multikey_check.cpp, tests/qt/test_real_validation_connect.cpp (default goldens);
- the privacy and security guide (one runbook section).

### 2.5 Dependencies

Keep MG-1078. Add a later-id ordering note (kept out of the Dependency line, as the plan does elsewhere): MG-1081,
because it moves real_validation into `mg_real_run`. Either MG-1079 lands its real_validation edits after MG-1081, or
it keeps them to the core profile type and a small call site that moves with the file. MG-1109 depends on MG-1079
(section 3).

### 2.6 Effort

About 5.5 h engineering in two slices of 3 h or less (cycle-time rule 7): (a) profile type, parser, default profile
and its golden, study rules in the core (about 2.5-3 h); (b) wiring into the guard, spend-total and preflight, the
attestation and block-worst checks, tests 2-11 (about 2.5 h). Plus about 0.5 h for the runbook section. Research:
about 0.5 h to check the study profile's numbers against the funding note.

## 3. MG-1109: scoped paid request builder, modes S, W and S-nolock

### 3.1 Current row (round8-plan.md lines 509-511)

> **Dependency:** MG-1044. **Scope:** a scoped paid request builder ...: the S, W and S-nolock request templates on a
> new paid route. ... Held with no ids until the A5 pilot shows the need: the arm-D planner path and the independent
> continuity oracle. ... Start: X06. Files: a new scoped request route beside
> src/evolution/comparative_benchmark.cpp (the bench route stays byte-unchanged), its templates and mock-transport
> tests. Shared files: S9. Draft predecessors: MG-1044 (first-request hash and lineage fields), MG-1043 (eight-arm
> seeded order). Effort about 4-6 h. **Acceptance:** ... design-gap-routes.md sections 1, 2, 4 and 6 (research/paper
> at d00a009aa) and option3-400-proposal.md (f0037281d) ...

Fold register "MG-1109 specify input": W is a mode (scope `whole`) of the builder; S records
`scope_stripped_request_sha256`; W's first-request hash must equal it (`request_differs`, checked in MG-1044);
"About 16.5 h: MG-1109 is split at its specify step".

The owner approved MG-1109 as a Round 8 feature now, through the PM ("i agree, as you recommneded").

### 3.2 Proposed change

1. **Dependency line (RT-07).** Today: MG-1044 only. Proposed: MG-1043, MG-1044, MG-1078, MG-1079, MG-1080,
   MG-1081. Keep MG-1059 out, and say so in the row: S, W and S-nolock use the `revised_plan` reply through the
   studio plan path, not scoped regeneration (design-gap-routes.md 4.6, 6.8). Reasons: MG-1043 registers the S, W
   and S-nolock operations and their modes; MG-1078 gives dry-run, consent and the transport spy; MG-1079 gives the
   reserve and the study profile (section 2); MG-1080 scans `base_plan` and `scope` for leaks; MG-1081 gives
   `mg_real_run`, the only program the route may run in. All six ids are lower than 1109, so no later-id note is
   needed.
2. **Effort line.** The row says "about 4-6 h"; the fold register says about 16.5 h. Use the fold-register figure
   and name the slices (3.6).
3. **Re-pin the specify input** from d00a009aa to f7dbb4411 (design-gap-routes.md sha256 above). The only change is
   the no-output rule: a second lock refusal or failed compile ends the cell with no output, P = 0/|L|, E = E_max, in
   every arm; "base kept" is a labelled sensitivity only (tests 3.4-5 and section 6.4). The old pin still states the
   withdrawn rule.
4. **Refusal code writer.** MG-1109 writes `refusal_code` (section 1) from the plan-path `Result`
   (src/cli/studio_plan.cpp:283), and never routes S through MCP, where the code is renamed.
5. **Modes on one builder.** S: scope payload, lock table L. S-nolock: the same stored first-request bytes as the
   paired S cell, applied to a recorded lock-free copy (L0), never promoted. W: scope mode `whole`, no `scope`
   member, L0, the base plan included. The bench route (comparative_benchmark.cpp :425, :441) stays byte-unchanged.
6. **Keep D addable without a re-registration.** The shared system constant uses the scope-neutral wording of
   design-gap-routes.md 6.1 and does not mention context. T_S has no `declared_context` key. So a later T_D (if A5
   funds D) adds a key and a template but changes neither T_S nor T_W. No T_D code, `declared_context` field or D
   operation is built under MG-1109.
7. **Funding link.** T5 of the adopted funding note needs MG-1109 recorded pass on the qualified release, with the
   allocated id named in the decision record.

### 3.3 Acceptance tests (mock provider, transport spy, offline dev fixtures; zero paid calls)

From design-gap-routes.md at f7dbb4411, sections 4.4 and 6.6, plus the S items:
1. **Dry-run sends nothing.** S, W and S-nolock on two dev briefs: spy delta 0 on `attempts`, `hostLookups` and
   `networkObjects`; `sent` = 0; a `worst_usd` per cell; every attempt record `not_sent` with its pre-dispatch fields.
2. **Template goldens.** Blanked built requests equal the checked-in T_S and T_W goldens. T_W equals T_S with the
   `"scope":""` member removed, byte for byte. The bench template hash fails `template_mismatch`.
3. **S-nolock byte-equal to S.** Same `first_request_sha256`; a planted one-byte change fails `request_differs`.
   The request is stored once before either dispatch; a planted S send failure leaves S-nolock's bytes unchanged.
4. **S-W difference is the scope member only.** System turns equal; user turns differ only in `scope`; W's
   `first_request_sha256` equals S's `scope_stripped_request_sha256`. Planted changes (instruction, dropped
   `base_plan`, hints, system turn) each fail.
5. **S lock refusal.** A mock reply that changes a locked note: refused with `ws.service.locked`; the attempt
   record has `status` `refused` and `refusal_code` = `ws.service.locked`; exactly one repair follows (spy delta 2);
   a second refusal ends the cell with no output, P = 0/|L|, E = E_max.
6. **S-nolock without enforcement.** The same mock reply compiles and applies; D_lock = 2 against the manifest's L,
   equal in the product and the MG-1102 oracle.
7. **Repair only on compile errors** for W and S-nolock: one repair with the bench text, no lock line.
8. **No promotion.** Base revision and person-facing branches unchanged; the lock-free copy is not a candidate.
9. **Planted fidelity records** for S (S9-7), W (S9-8) and S-nolock (S9-9) on the MG-1044 checker, one failing
   field each, as listed in design-gap-routes.md 4.4-7 and 6.6-3.
10. **Mock never a result** under a registered mode; **reserve shortfall** refuses before send under a study
    profile (spy 0); **uncertain** is charged and not resent after a simulated restart; **consent denied** sends
    nothing and writes no substitute output; **leak**: a planted secret and private path in a dev brief appear in no
    log, record or manifest.
11. **Determinism.** The same brief built twice gives the same `first_request_sha256`.
12. **Bench route untouched.** Existing bench tests and goldens pass unchanged; the new route never calls
    `realArmSystemPrompt()` or `realArmUserText()`.
13. **Never a test.** No CTest entry runs the paid route; the route is reachable only from `mg_real_run`.

### 3.4 Files likely touched (read-only check)

- new Qt-free builder beside src/evolution/comparative_benchmark.cpp (for example
  src/evolution/scoped_request.cpp and include/midigenesis/evolution/scoped_request.h; names at specify), or under
  tools/evidence/kit/ops (MG-1043);
- reused read-only: src/orchestration/region_instructions.cpp (:150 `instructionPayload()`),
  src/cli/studio_plan.cpp (`preview()`, :283), `extractMgl()` and the repair text in comparative_benchmark.cpp
  (:514, :602);
- the lock-free copy step in the workspace layer (src/workspace/service.cpp or a kit operation), recorded, never
  promoted;
- `mg_real_run` (MG-1081) for dispatch; tools/evidence/kit/records (MG-1044) for the record fields;
- new template goldens and planted records under tests/fixtures, and one standalone check test.

### 3.5 Dependencies

Proposed Dependency line: MG-1043, MG-1044, MG-1078, MG-1079, MG-1080, MG-1081. Not MG-1059. Consumers: MG-1045 and
MG-1102 (scoring), MG-1097 and MG-1098 (zero-send rehearsal, P07). Held: route A (arm D) and the continuity oracle,
until A5.

### 3.6 Effort

About 13.5-16.5 h engineering (fold register: about 16.5 h), research about 4 h (template text review, expected
verdicts, P06 text). Split under cycle-time rule 7, each slice 3 h or less:
- (a) builder, scope-neutral system constant, T_S hash and golden (about 3 h);
- (c1) `whole` mode, T_W, `scope_stripped_request_sha256`, tests 2 and 4 (about 2.5 h). Lands with (a), because the
  shared system wording fixes T_S too;
- (b1) stored-once request, S-nolock pairing, `first_request_sha256`, test 3 (about 2 h);
- (b2) lock-free copy step, no promotion, tests 6-8 (about 2.5 h);
- (s) S operation with the plan-path apply, `refusal_code` writing, test 5 (about 2.5 h);
- (c2) W operation, planted rows and safety tests 1 and 9-13 (about 3 h).

## 4. Order for the amendment window

1. MG-1044: fold the refusal code and S9-7 before its specify step (no gate impact).
2. MG-1079: fold the budget profile before its specify step (it starts at X06).
3. MG-1109: fix the Dependency line, the effort line and the specify pin in one plan edit. No FR or SC id changes,
   so a wording note may be enough if a gate has already covered the row (cycle-time rule 4).

All three are plan and fold-register text only. Research makes none of these edits.
