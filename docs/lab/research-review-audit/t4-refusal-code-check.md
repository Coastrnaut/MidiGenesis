# T4 check: does the planned attempt record carry the refusal code?

Date: 2026-12-09 (EST). Author: research. Read-only check. No run output was read. No build or test was run.

Trigger: [study400-funding-triggers.md](study400-funding-triggers.md) at aa9786350, T4. T4 needs, for each first S
pilot cell, `status` and the refusal code the workspace returned. T4 is unknown if the code is not recorded with the
attempt.

Sources read: `round8/integ` at e8fadff6d (`docs/lab/engineering/rounds/round8/round8-plan.md`,
`round8-master-plan.md`, `planning/fold-register.md`); product code on research/paper (git grep, read only);
research files [s9-s11-protocol-clauses.md](s9-s11-protocol-clauses.md) at 297361a3a and
[design-gap-routes.md](design-gap-routes.md) at d00a009aa.

## 1. Answer

No, not as planned today. The MG-1044 plan does not name a refusal-code field. The rule exists in research's S9-7
clause, but S9-7 is not in MG-1044's folded specify input. Today no paid route can produce `ws.service.locked` at all.
A paid S attempt could surface the code only once MG-1109 sends S through the workspace plan path, and only if
MG-1044 records the code as a field. Without an amendment, T4 risks being "unknown" by its own rule.

## 2. What the round8/integ plan says

- **round8-plan.md, MG-1044 (line 209-211).** Scope: attempt lineage, artifact integrity, sanitized view, atomicity,
  curated collection, replay; reuses manifest, journal and index.csv. Acceptance R8F32-AC01..AC06. No refusal code.
- **round8-master-plan.md, line 320.** The minimal attempt record is: ID, parent, unit, arm, seed,
  build/model/version, status, cost known/uncertain, **reason**. "Reason" is a free field. It is not a typed code.
- **round8-master-plan.md, R8F32-AC01..AC06 (lines 1004-1009).** Lineage, integrity, privacy, atomicity, curated
  set, replay. None checks a refusal code.
- **fold-register.md, line 30.** MG-1044 takes the S-8 fidelity fields: lock-table hash, request-template hash,
  endpoint host. No refusal code.
- **fold-register.md, "MG-1044 protocol clauses" (line 69 on).** The specify input is s9-s11-protocol-clauses.md at
  297361a3a, clauses **S9-12a, S9-12b and S9-5** only. Fields named: `route`, `context_sha256`,
  `regen_scope_sha256` and the brief-manifest hashes. Failure codes named: route_mismatch, context_mismatch,
  context_empty, context_given, pair_differs, scope_not_whole. `refusal_code_missing` is not named.
- **fold-register.md, line 101, and the MG-1109 section.** MG-1044 also takes the first-request hash and the
  `request_differs` check. No refusal code.

So the code is required in research text, but no folded engineering input carries it for arm S:

- S9-7 (arm S, M1) says "Every lock refusal carries `ws.service.locked`. Code `refusal_code_missing`." S9-7 is not
  in the MG-1044 fold.
- S9-12a says the same for C and D (M7). S9-12a is folded, but its paid case is arm D, which is held with no id.
- The S9-13 checker test lists `refusal_code_missing` among its codes (s9-s11-protocol-clauses.md line 202). S9-13
  is not named in the MG-1044 fold either.
- design-gap-routes.md section 3.4 item 6 has a planted "refusal without `ws.service.locked`" record, but that is
  route A (arm D). The S route's record fields in section 2 do not name a refusal-code field.

## 3. Where the code is produced today

`ws.service.locked` is produced in the workspace and CLI layers:

- `src/cli/studio_plan.cpp:283`: the plan path refuses a plan that would change locked material with
  `ws.service.locked`, naming the lock; nothing is written. This is the path the S route would use
  (design-gap-routes.md section 2.2).
- `src/workspace/service.cpp:555` and `:586`: the service refuses lock changes and edits to locked material.
- `src/workspace/workbench_bridge.cpp:68`, `src/cli/studio_edit.cpp:118`: candidate and edit refusals.
- `src/cli/studio_core.cpp:171`: the code maps to the refused exit code (7); the CLI's JSON error carries it as
  `error.code` (tests/cli/studio/plan/studio_plan_core_check.cpp:353).
- `src/mcp/authoring_tools.cpp:156` renames it to `mcp.compile.locked` on the MCP path. A route through MCP would not
  surface the literal code.

The only paid route today is the whole-song bench (`src/evolution/comparative_benchmark.cpp`). It has no lock set
and never calls the workspace plan path. Its cell record has `status` ("ok" or "failed") and a free `error` string
(`:824`), written as "code: message" or a bare code (`:265`, `:567`, `:581`, `:607`). So:

- A paid S attempt cannot surface `ws.service.locked` on any route that exists now.
- On MG-1109's route, the code would come back as the `Result` error code from the plan path. Whether it reaches the
  attempt record as a typed field depends on MG-1044 and MG-1109. Today only a free "reason" or "error" string is
  planned, and a string prefix is not the field T4 asks for.

## 4. Proposed amendment note for MG-1044 (for the PM and the lead; next amendment window)

Proposed text, to be added to fold-register.md beside "MG-1044 protocol clauses":

> **T4 refusal code (research, 2026-12-09).** Source: `docs/lab/research-review-audit/study400-funding-triggers.md`
> at aa9786350, T4; `s9-s11-protocol-clauses.md` at 297361a3a, clause S9-7 (arm S) and the S9-13 checker codes.
> MG-1044 adds a typed `refusal_code` field to the attempt record, separate from the free `reason`. It holds the
> workspace error code verbatim (for a lock refusal `ws.service.locked`; never the MCP rename). It is empty unless
> `status` is `refused`. The fidelity checker fails `refusal_code_missing` when a refused S, S-nolock or D attempt
> has no code, and `field_missing` when the field itself is absent from the record. A repair attempt carries its own
> code; T4 reads the first attempt only. MG-1109 writes the code from the plan-path result.
> Acceptance: planted records on mock transport only (zero paid calls): (1) S lock refusal with
> `refusal_code` = `ws.service.locked` passes; (2) the same record with the field removed fails `field_missing`;
> (3) status `refused` with an empty code fails `refusal_code_missing`; (4) a compile failure is not recorded as a
> lock refusal. The bench route stays byte-unchanged.

This changes no FR of the run of record. It adds one field and one planted-record family to a Round 8 feature that
has not been specified yet. Placement: MG-1044 (record and checker), with MG-1109 as the writer.

## 5. Side note (no edit made)

design-gap-routes.md section 3.4 item 5 and section 6.4 still state the withdrawn rule "a refused S keeps the base,
P = |L|/|L|, E = N_scope". The REV-14 draft now uses the uniform no-output rule as the primary (P = 0/|L|,
E = E_max), with "base kept" only as a labelled sensitivity. Those two lines should be brought in line before
MG-1109 is specified.
