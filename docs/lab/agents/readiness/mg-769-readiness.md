# MG-769 scientific-readiness report (draft)

Copied from [freeze-readiness-template.md](../steering/freeze-readiness-template.md) (owner-approved steering
2026-12-06, decision 2B). This is a working report, not a pass, a specification amendment, an experiment entry or an
evidence record; it ticks no spec task. Engineering fills section A; research fills section B; the PM fills section C
and coordinates section D. One file, PM-coordinated writes.

## Header
- Candidate source SHA / main SHA: draft; candidate to be fixed at freeze time. Main at drafting: `60c2814eb`
  (docs(steering) commit on top of `dbee1fec0`; last build-input merge `52ae97bae`).
- Research review SHA / driving tree SHA: (research)
- Date/time Eastern; reviewer roles and identifiers: section A drafted 2026-12-06 evening (EST) by the slot-2
  engineering agent for the engineering lead; not yet signed by the lead.
- MG-769 phase (pre-freeze / already frozen / evidence runs active): pre-freeze (MG-769 `pending` in
  `.autonomy/ledger.json`; no docs/lab/engineering/rounds/round6/evidence-build.json on main).
- Existing evidence-build record path (if present): none yet; it will be
  docs/lab/engineering/rounds/round6/evidence-build.json (binaries under `out/r6-evidence/<commit>/`).
- Registered entry, claim rules, v2 rules and runner provenance references: (research; engineering side: MG-769
  contract specs/769-mg-769-evidence-build-freeze/contracts/evidence-build-cli.md, runner check MG-666).
- Current prior owner decisions and deviation references: steering docs/lab/agents/steering/2026-12-06.md; MG-876
  deferred past Round 6 (ledger blocker); MG-896 held as a deferred merge until the evidence window closes; amendment
  queue classification proposal in docs/lab/engineering/rounds/round6/amendment-queue.md (none proposed
  freeze-critical, PM to record).
- Scope of audit and what was not inspected: section A read the ledger on main, the MG-769 spec/tasks/contract on
  main and on branch `feat/mg-769-evidence-freeze`, the lead's gate logs and roster notes, and `gh run list`. Nothing
  was built or run for this draft; the sealed holdout folder and its backup were not opened, listed or hashed.

## A. Engineering certificate (lead)
| Check | Evidence path / SHA | Verdict (pending/pass/block/NA + reason) |
|---|---|---|
| All MG-769 predecessors and authorized later preconditions actually passed; source revisions ancestor of candidate | `.autonomy/ledger.json` MG-769 `predecessors` (97 ids) and `next_action` (later preconditions MG-890, MG-891, MG-894, MG-895, amendment followups1206b); check command `python -I scripts/experiments/evidence.py build-check after-products` and `build-freeze --check-only` (both on `feat/mg-769-evidence-freeze`, not yet on main) | pending: at `60c2814eb` 90 of 97 predecessors pass; open MG-747, MG-748, MG-749, MG-752, MG-763, MG-767, MG-768 (all in gate BK3 on `52ae97bae`, running at drafting); the four later preconditions MG-890, MG-891, MG-894, MG-895 are `pending` |
| Existing gates/CI, T015 and freeze preconditions; parser decisions recorded per contract | gate log `.claude/worktrees/gate-BK3.log` (gate on `52ae97bae`); CI `gh run list --branch main` (run 47709236069 on `52ae97bae` in progress; 47706496969 failed, fixed by the client-catalog regeneration now on main); MG-769 T015 in specs/769-mg-769-evidence-build-freeze/tasks.md; parser decisions docs/lab/engineering/rounds/round6/parser-inputs.json (key and tempo fixes both `merged`, merge commit `1fe09d72`) | pending: gate BK3 and CI not finished; T015 unticked by design until every precondition holds; parser decisions recorded (`merged`/`merged`), meets the contract's merged-or-excluded rule |
| MG-890/MG-891/MG-894/MG-895 and current amendment list verified; no unresolved blocker/major | ledger entries of the four ids; docs/lab/engineering/rounds/round6/evidence-build-preconditions.json (on `feat/mg-769-evidence-freeze`, MG-769 T002); amendment queue classification section | pending: all four `pending` in the ledger, not yet merged/recorded; red-team blocker/major counts for them to be confirmed by the PM tracker; amendment items (a)-(g) proposed non-freeze-critical, PM disposition outstanding |
| Detached evidence build configurations, compiler version/flags, fixture manifest and actual CLI version fields correct | MG-769 contract `build-freeze` (detached worktree `out/r6-evidence/<commit>/src`, configurations release, core-release, fp-fast-probe); check `evidence.py build-check configurations`; test `governance.r6_evidence_build_configurations`; fixture manifest tests/fixtures/r6/manifest.json | pending: implementation (T007-T012) and planted self-tests (T014, three tests green, live parts `pre_freeze`) are on branch `feat/mg-769-evidence-freeze` head `39e6412a8`, not on main; no record exists to check |
| Runner wrong-build, invalid input, missing method and reuse-key refusal behavior verified | runner check MG-666 (`run_experiment.check_evidence_build`, `not_run: wrong_build`); planted cases in tests/r6/evidence_build/test_evidence_build_configurations.py (branch); reuse checks R6-090/MG-826 match on version fields, never on binary sha256 (MG-769 spec) | pending: wrong-build refusal is covered by planted tests on the branch only; invalid-input, missing-method and reuse-key refusals to be cited from the runner's own tests at the candidate (not re-run for this draft) |
| Evidence path isolation, cache/output separation and sufficient resources | MG-769 contract: build only from a detached worktree into `{main}/out/r6-evidence/<commit>/`; check `built_outside_bin_root` in `build-check configurations`; build token `cmake/build_token.cmake` and gate token share (chore C12) | pending: design verified on paper; C12 (gate token share) not yet merged at drafting; disk space and token availability to be confirmed at freeze time |
| No product or evidence-run inputs change after recorded freeze; existing governance checks in force | `governance.r6_evidence_build_record` (build inputs src/, include/, cmake/, CMakePresets.json, CMakeLists.txt outside tests/) and `governance.r6_evidence_build_after_products`, both on the MG-769 branch; steering decision 9B (no build-input merges to main during the window); MG-896 held | pending: checks exist on the branch only; in force once MG-769 merges; deferred merges (MG-896, MG-876) held per steering |
| Existing registered execution, E26 and R6-090 artifact paths viable | registered run entries via the MG-666 runner `--bin-root {main}/out/r6-evidence/<commit>`; E26/R6-090 reuse checks per MG-769 spec line 238 | pending: no evidence build yet; viability is checked after T016 (freeze) and T019 (live checks `ok`) |
| RP-031 optional paid route dry-run, cap/rollover and approval prerequisites (may remain separate blocker for pilot only) | steering Phase C (RP-031 exploratory, USD 40 research cap, no spend before MG-769 passes, dry-run on the frozen path) | NA for the freeze; separate pilot-only prerequisite, pending after the freeze (no paid run before MG-769 passes) |

Use the actual MG-769 contract and lead-approved commands. Once implemented, build-freeze --check-only can verify preconditions without building or writing. Do not run a real freeze twice. For an existing record use build-check record/after-products/configurations and actual registered runner checks as authorized. Template does not authorize opening holdout.

## B. Independent scientific certificate (research lead)
| Check | Evidence path / SHA | Verdict (ready/limitation/blocked/NA + reason) |
|---|---|---|
| 42 entry hashes, frozen claim/grade rules, registered primary family size 17, immutable pre-run notes | | |
| No-peek audits current; holdout integrity via committed seal metadata only; no protected content inspection | | |
| Treatments use identical specified inputs and matched settings; actual manipulation check, by-construction labels and scope | | |
| Independent measurement, reference provenance, exposure disclosure, negative/positive/null controls and false positive behavior | | |
| E02 floor; E29 seed sensitivity and tied-pair plan; E43 independent n; no overclaim of power or equivalence | | |
| E17 latest authorized scope, exact-count guard and planted refusal, MG-890 map/census, note identity/seed, cadence definability and separate exploratory variants | | |
| E03 ENERGY tests on allowed separate development fixtures; E51/52 checker/reference status and excluded arm | | |
| E59 parity/headline/control list; E64 card-input-based format-loss rule fixed before arms | | |
| Each outcome category, missingness/failure denominator, independent unit, achieved MDE, effect size/interval and validated method accounted for | | |
| E26/E39 checks and their frozen v2 grading modifiers; no conflation of verification with comparative evidence | | |
| Separate scholarly literature evidence from experiments; fixed narrative claim subset and 20-claim archive | | |
| RP-031 remains optional exploratory, outside Holm family, within existing approved cap and data custody | | |
| No human participant, listening, ratings or subjective quality outcome | | |

Do not create new evaluation datasets or run new treatment arms on R6 inputs to complete this certificate. Audit existing evidence and authorized pre-run checks. Non-estimability and acknowledged low power may be valid outcomes, not blanket freeze blockers. Where a prohibited or unavailable check prevents certification, report limitation or specific blocker honestly.

## C. PM reconciliation
| ID / affected experiment | Finding | Class: freeze blocker / specific run blocker / limitation / future work | Owner | Evidence | Disposition / next action |
|---|---|---|---|---|---|

- Confirm both reviews refer to identical candidate inputs and roles independently signed.
- Verify owner quote and previous approvals; no new consent or spend inferred.
- Resolve freeze blockers using existing governance. Specific run blockers follow registered not_run/not_estimable and escalation semantics; do not waive existing acceptance checks.
- Review changed paths since certificates; repeat impacted checks if needed. Record the actual approved candidate and freeze record after execution.
- If already frozen, do not replace the record; check drift and route exceptions through existing rules.
- Document isolated engineering branch/worktree and build resource allocation without changing active roster merely to satisfy this report.
- Final readiness verdict: pending / ready / blocked, with explanation.
- Engineering sign-off (actual person/role/agent, date, SHA):
- Research sign-off:
- PM reconciliation:
- Owner decisions still required (if any; do not repeat approvals):

## D. During and after runs
Maintain actual counts by support, null, contrary, not_estimable, not_run, check/census/reanalysis and by-construction. Record valid effect/CI/MDE, raw/adjusted p where applicable, all missing arms and deviations. Reproduce pack and report mismatch rather than overwriting. Apply frozen v2 rules even if six-reason goal is missed. Keep exploratory results separate. Independent-host reproduction is separately documented; no change to original run of record. A readiness certificate cannot guarantee favorable scientific results.
