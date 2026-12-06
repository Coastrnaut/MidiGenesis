# Feature Specification: E50 diagnostic information and fix effectiveness (MG-806, pre-build)

**Feature Branch**: `feat/mg-797-806-exp-prebuild3`

**Created**: 2026-12-06

**Status**: Draft (pre-build; run of record pending MG-769)

**Input**: MG-806 (R6-175), preregistered entry E50 (docs/lab/round6/experiments-r6.md#e50, entry sha256
`ebefe73b7709a2573f7a56e48994086de963e4a819e0f117957398ff5b628d35`), weight contrast, claim family C05-R3, moves
C05-R3. Pre-build under CLAUDE.md schedule rule 1: the only open predecessor is MG-769 (evidence build R6-230); the
studio MGL commands (MG-751), the fix-its (MG-750) and the validated statistics methods (MG-721) are in this branch.
Question (E50): does richer diagnostic information (locator, message, hint, machine-applicable fix) raise one-turn
repair success of invalid MGL by a frozen mechanical repairer without collateral change?

## Clarifications

### Session 2026-12-06

Answers recorded from the R6-175 Spec Kit prompt (Q1-Q4); nothing asked.

- Q: What does the mock repairer show? -> A: Whether the diagnostic carries enough information for a fixed
  mechanical policy to repair; it is a property of the diagnostics, not of any language model (User Story 1).
- Q: Is the repairer policy frozen? -> A: Yes. Its rules are the product's frozen mechanical repairer
  (src/mgl/repair_turn.cpp, include/midigenesis/mgl/repair_turn.h); the analysis records the sha256 of both files and
  of the item set in the result before the first repair call (FR-010).
- Q: Are recorded repair turns re-scored? -> A: No. E58 part 3 owns the recorded funnel; this entry measures the
  diagnostics with the fixed mechanical policy only.
- Q: Does this feature contact a provider or change offline behaviour? -> A: No. Offline only, zero outbound
  connections, 0 USD; the in-process mock provider only (SC-003).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Paired arm contrast C minus B per diagnostic code (Priority: P1)

The research lead reads the primary: per diagnostic code, the mean one-turn repair success under arm C (code,
locator, message and hint) minus arm B (code, locator and message), averaged over codes, with a code-cluster bootstrap
95% interval and the raw one-sided p of the paired t test on the code-level differences. The repairer is the frozen
mechanical policy of the mock provider; the result is a property of the diagnostics, never of a language model.

**Why this priority**: it is E50's registered primary and the only result that can move C05-R3.

**Independent Test**: `research.r6_e50` runs the analysis on a simulated studio CLI whose repair outcomes are planted
per arm and checks estimate, interval, raw p and outcome.

**Acceptance Scenarios**:

1. **Given** a simulated product where arm C repairs every item and arm B none, over 30 codes, **When** the analysis
   runs, **Then** the estimate is 1.0, the interval is [1, 1], the raw p is below 0.05 and the outcome is `support`.
2. **Given** arms B and C with identical outcomes, **When** the analysis runs, **Then** the estimate is 0 and the
   outcome is `null`.
3. **Given** arm C repairing fewer items than arm B on every code, **When** the analysis runs, **Then** the outcome is
   `contrary` and the codes with a negative difference are named.
4. **Given** fewer than 25 reachable codes, **When** the analysis runs, **Then** the outcome is `not_estimable` with
   the count stated.

---

### User Story 2 - Secondaries: other arm steps, collateral and new errors (Priority: P2)

The lead reads D minus C and B minus A with the same code-level test (raw p with its id), the exact McNemar on items
as a description, success per arm, per stage and per code, the new-error rate per arm, and the collateral-change proxy.

**Independent Test**: planted D and A outcomes appear in the secondary block with their raw p and ids; a planted
`worse` repair counts as a new error.

---

### User Story 3 - Declared item set (Priority: P1)

The lead reads how the items were made: for every error code of the diagnostic registry whose registry example is an
MGL plan, the example itself and the example's body re-seeded into each of the 24 R6-004 songs; an item is kept only
when its first error is the seeded code (checked with `studio mgl validate`); a code is reachable when its bare
example is kept. Codes mined from stored Round 5 plans (the MG-739 taxonomy) are marked.

**Independent Test**: simulated validate replies that report another first code drop the item and the drop is
counted.

---

### User Story 4 - Registered run of record (Priority: P1, open)

After MG-769 (evidence build) passes, the lead runs `python -I scripts/experiments/run_experiment.py E50` on the
evidence build from a clean tree; the result (support, null, contrary, or not_estimable with its reason) with its raw
p is recorded under docs/lab/engineering/rounds/round6/results/E-50/ (result.md, manifest.json, per-code.json). This
task stays open here.

### Edge Cases

- A repair or validate call that crashes (exit 1, no JSON) or times out is a technical exclusion of that item in that
  arm, counted and listed in attempts.jsonl; the item leaves the paired comparison of the arms it is missing from (no
  exclusion based on a metric value).
- A code whose items are all excluded leaves the code-level analysis and is listed.
- Every code-level difference is equal (no variation): the t statistic is undefined; the pre-named fallback, the sign
  test on code-level differences, gives the raw p and the result says so. When the runner's method gate activates the
  fallback, the sign test is used for every comparison.
- Registry examples that are not MGL plans (JSON schema, migrate, patch, transaction, MIDI, AST kinds) are outside
  `studio mgl repair`, which repairs plans; their codes are listed as not seedable.
- No provider other than the in-process mock is ever selected; `studio mgl repair` refuses any other provider.
  Each item and arm sends exactly one repair turn; a failed call is never resent and never switched to another provider
  (no silent fallback, no automatic resend).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The analysis MUST call the product only through `midigenesis_ws studio mgl diagnostics` (registry and
  examples), `studio mgl validate --fixes` and `studio mgl repair --provider mock --info code|locator|hint|fix`
  (runner `ctx.studio`, release configuration), after checking the catalog lists them.
- **FR-002**: Arms map to `--info`: A `code`, B `locator`, C `hint`, D `fix`; every item runs in every arm (paired by
  item). The product's `locator` level sends code, line, column and path without the message; the message is sent
  from `hint` on (measured 2026-12-06), so B is "code and locator" and C adds message and hint.
- **FR-003**: Item set (declared seeding procedure, frozen in the analysis before the run): per registry error code
  with a plan example, item 1 is the example, items 2..25 the example's non-header lines appended to each R6-004 song
  (tests/fixtures/r6/main/songs, sorted); kept only when the first error of `studio mgl validate` is the seeded code;
  the reachable-code count is stated in the result before any repair runs.
- **FR-004**: Success of one item in one arm is `errors_after == 0` (outcome `repaired`). Primary: per code the mean
  success of C minus B; estimate the mean over codes; raw p from the one-sided paired t test on the code-level
  differences (validated `cluster_mean_t`, `p_greater`); interval from the validated two-stage code-cluster bootstrap
  (`cluster_bootstrap_ci`, 10,000 resamples, seed 20261203) of the item-level C minus B differences; MDE d 0.51
  (family level, from the entry) stated with its unit.
- **FR-005**: Outcome on the raw p (Holm runs once in R6-090): `support` when p < 0.05 and the estimate > 0;
  `contrary` when the estimate < 0 and the interval lies below 0 (codes with a negative difference named); `null`
  otherwise; `not_estimable` with a reason when a command is missing or fewer than 25 codes are reachable.
- **FR-006**: Secondaries, each a raw p with an id in `secondaries` (no adjusted value recorded): D minus C and B minus
  A by the same code-level test; exact McNemar on items per step (description); success per arm, per stage and per
  code; new-error rate per arm (`worse` outcomes); collateral-change proxy: share of items with an offered fix whose
  reply equals the example text with the fix applied (sha256 match), per arm.
- **FR-007**: The analysis declares its method notes (DEVIATIONS): the item procedure vs the entry's R6-169/R6-172
  sets, success measured as no remaining error because the CLI returns only the reply's sha256 (collateral change is a
  proxy), and Holm deferred to R6-090.
- **FR-008**: `research.r6_e50` MUST test the analysis on a simulated studio CLI (stories 1-3 with planted outcomes,
  drops, exclusions, fallback), refuse network and process modules in the analysis, and dry-run the real entry with
  the slot binaries bounded to a few codes when `midigenesis_ws` is present (never of record), printing `skip: ...`
  otherwise.
- **FR-010**: The result MUST record the repairer pin (sha256 of src/mgl/repair_turn.cpp and
  include/midigenesis/mgl/repair_turn.h, LF-normalised) and the item-set sha256 (sorted item text hashes).
- **FR-009**: The run-of-record task stays open with a divergence note: pass needs the frozen-build run after MG-769.

### Key Entities

- **Item**: code, stage, origin (example or song id), text sha256, fix offered, fix-applied sha256, mined flag.
- **Attempt**: item, arm, outcome, errors before and after, reply sha256, status.
- **Code row**: code, items, success per arm, differences C-B, D-C, B-A.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On a planted all-or-nothing contrast over 30 codes, the analysis reports estimate 1.0 and a raw p below
  0.05 with outcome support; on identical arms, estimate 0 and outcome null.
- **SC-002**: Each planted fault (too few codes, missing command, excluded call, dropped item) yields the registered
  outcome or count.
- **SC-003**: Offline only: the mock provider at 0 USD, zero outbound connections, no recorded model data re-scored.
- **SC-004**: `ctest --preset windows-msvc-release -R "^(research\.r6_e50)$"` passes.

## Assumptions

- Preregistration mismatches (stated here; the frozen entry is not edited): (1) the R6-169 seeded set lives in the C++
  census (no CLI exporter), so the items come from the registry's examples re-seeded into the R6-004 songs by the
  declared procedure (FR-003), and the R6-172 mined instances are represented by marking mined codes (the taxonomy
  stores codes and counts, not texts); the item count is about 25 per reachable code instead of "about 1,000"; (2)
  the entry's success also requires the AST outside the seeded span unchanged; `studio mgl repair` returns only the
  reply's sha256, so success is "no error remains" and collateral change is the FR-006 proxy; (3) the entry's arm B has the message; the product sends it only from the hint level on (FR-002),
  so the C minus B contrast measures message plus hint; (4) "Holm within the
  entry" for secondaries: the runner records raw p only, so Holm is applied in R6-090.
- MG-721 validated methods (cluster_mean_t, cluster_bootstrap_ci, exact_mcnemar, sign_test) are on main, record
  pending; the analysis uses stats.py as is.
