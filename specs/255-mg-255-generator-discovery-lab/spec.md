# Feature Specification: MG-255 Generator discovery lab

**Feature Branch**: `worktree-agent-a4396ff705c70cfd1` (spec directory `255-mg-255-generator-discovery-lab`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-255 Generator discovery lab: research -> independent implementation -> tests -> candidate batch -> review -> promotion with explicit isolation. A bounded, seeded, offline discovery lab: a research cycle starts from a declarative brief (question, hypothesis, metric targets from the metric registry either explicit bands or MG-273 calibrated style bands, a search space over registered strategies filtered by category/role, parameter ranges and seeds, an evaluation budget); the lab generates a candidate batch (strategy, params, seed; data only, never code), runs automated checks (valid output, determinism re-run, provenance), computes symbolic metrics, ranks with MG-274 Pareto ranking, keeps a semantically diverse shortlist with the MG-253 descriptor, records an explicit review (automated checks plus a reviewer note, never an invented owner approval) and promotes reviewed candidates only into an isolated lab preset file that never changes the catalog, registry, defaults or fixtures. Claude assistance is optional and outside the core: a brief may be drafted with Claude help but the lab itself never contacts a model or the network. Reports candidates with provenance and never claims quality. Measurable acceptance: at least five documented successful research cycles reproduced exactly by a CTest; no unchecked executable code (briefs and promoted entries are validated data; code-like fields refused)."

## Clarifications

### Session 2026-11-30

Autonomous run: each answer is a documented, reversible default chosen by the implementing agent, not an owner
approval. No genuine blocker found.

- Q: How is a candidate turned into something the metrics can measure? → A: A single-track composition in the catalog fixture context (D minor, 128 BPM, 4/4, i-VI-III-VII harmony) with one section spanning the brief's bars and one track of the candidate's role holding the strategy output; measured with the registered symbolic metrics.
- Q: How are parameters sampled and candidates enumerated? → A: Strategies sorted by id; per strategy, sample 0 = declared defaults, samples 1..k-1 drawn uniformly in the declared range from a stream named by brief id, strategy and sample index (rounded to an integer when min, max and default are all integers); order is strategy, sample, seed; the batch is truncated at the budget and the report states how many combinations were not evaluated.
- Q: When is a cycle successful and how is the shortlist drawn? → A: Successful when at least one valid candidate lies inside every target band (objective value exactly 1 on every target). The shortlist takes candidates in rank order and skips any within the MG-253 near-duplicate distance (0.20) of one already chosen, up to 5.
- Q: Where are documented cycles kept and how is the review recorded? → A: `docs/lab/cycles/<id>/` holds `brief.json`, `report.json`, `report.md` and `review.json`; promoted presets go to `docs/lab/promoted.json`. The committed reviews name the reviewer as "implementing agent (autonomous run, not owner approval)" and give a note per decision.
- Q: What does "no unchecked executable code" mean operationally? → A: Every lab input is validated JSON data with a closed key set; any unknown key is refused, and keys named code, script, command, exec, shell, plugin, url or endpoint get a dedicated error (`lab.code_field`); candidates can only name registered strategies; the lab has no code-loading, process or network path, and the check re-validates every committed brief, review and promotion.

## Baseline (before this feature)

292 catalog strategies each have parameters and seeds, a registry of symbolic metrics (MG-257+), calibrated style
bands (MG-273), multiobjective ranking (MG-274) and a semantic descriptor (MG-253). There is no way to ask "which
strategy, parameters and seed produce material whose measured properties fall inside these bands?", no record of
such an investigation, and no controlled path from an exploratory finding to a reusable, reproducible preset.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Run a research cycle from a brief (Priority: P1)

A developer or composer writes a brief: a question and hypothesis, target bands for a few metrics (stated
explicitly or taken from a calibrated style), a search space (strategies by category and role, parameter
sampling, seeds) and a budget. The lab evaluates a deterministic batch of candidates, ranks them against the
targets and reports a diverse shortlist, each with full provenance (strategy and version, parameters, seed,
fingerprint, metric values, objective values).

**Why this priority**: This is the discovery loop itself.

**Independent Test**: Run a fixture brief twice (identical report), re-generate any shortlisted candidate directly
from its provenance (identical fingerprint), and confirm that ranking and target checks match an independent
recomputation from the reported metric values.

**Acceptance Scenarios**:

1. **Given** a valid brief, **When** the cycle runs twice, **Then** the reports are byte-identical.
2. **Given** a shortlisted candidate, **When** its strategy is run directly with the reported parameters and seed, **Then** the fingerprint matches.
3. **Given** the report, **When** a reader looks for quality statements, **Then** there are none: only measured values, target membership and ranks with an explicit disclaimer.

---

### User Story 2 - Review and promote with explicit isolation (Priority: P1)

After a cycle, a reviewer records a decision. Only candidates that passed every automated check and that the
review names are promoted, into a separate lab preset collection. Promotion never changes catalog strategies,
the registry, defaults, fixtures or the round-1 baseline; promoted presets can be reproduced at any time.

**Why this priority**: Isolation and review are the safety contract of the lab.

**Independent Test**: Promote from a cycle, then verify the catalog fixture hashes are unchanged and every promoted
preset reproduces its fingerprint; try to promote a candidate that failed a check or was not reviewed and get a
typed refusal.

**Acceptance Scenarios**:

1. **Given** a review naming a shortlisted candidate, **When** promoted, **Then** the preset is written to the lab collection with the cycle id, reviewer note and provenance.
2. **Given** a candidate that failed a check or is absent from the review, **When** promotion is requested, **Then** it is refused with a typed error.
3. **Given** any promotion, **Then** catalog fixtures and registry contents are unchanged.

---

### User Story 3 - Documented research cycles (Priority: P1)

The repository holds at least five documented research cycles (brief, report, review, promotions) that a test
reruns from the briefs and compares exactly with the committed reports.

**Why this priority**: The acceptance gate requires five successful documented cycles.

**Independent Test**: The cycle test reruns every committed brief and reports `N cycles reproduced, S successful`.

**Acceptance Scenarios**:

1. **Given** the committed cycles, **When** the check runs, **Then** every report is reproduced exactly and at least five cycles are successful.

---

### User Story 4 - Refuse unsafe or unbounded input (Priority: P2)

Briefs and promotion files are data. Fields that would carry code, unknown keys, unknown strategies or metrics,
out-of-range parameters, budgets above the limit or network-like references are refused with typed errors.

**Independent Test**: A negative table of briefs and promotion files each returns its documented error code.

**Acceptance Scenarios**:

1. **Given** a brief with a `code`/`script`/`command`/`url` field or any unknown key, **When** loaded, **Then** it is refused.
2. **Given** a budget above the limit or an empty search space, **When** loaded, **Then** it is refused.

---

### Edge Cases

- A strategy that refuses the fixture context (typed error): the candidate is recorded as refused, never ranked, and the cycle continues.
- A metric that is unknown for a candidate (e.g. too few notes): it counts as unknown under the ranking's unknown policy, never as 0.
- No candidate meets every target: the cycle is reported as unsuccessful (honestly) and nothing can be promoted from it.
- A calibrated style band that is insufficient for a requested metric: the brief is refused (target cannot be formed).
- Two candidates with near-identical material: only one enters the shortlist (semantic diversity).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The lab MUST accept a declarative research brief (schema `midigenesis.lab.brief`, version 1) with id, question, hypothesis, author statement, targets, search space, seed and budget.
- **FR-002**: Targets MUST reference registered symbolic metrics and be either explicit bands (low/high on the normalized scale, optional weight) or calibrated style bands from the built-in calibration profile.
- **FR-003**: The search space MUST select registered, enabled strategies by explicit ids or by category and role filters, sample parameters within each strategy's declared ranges (sample 0 = defaults) and use listed seeds; candidate enumeration MUST be deterministic for a brief.
- **FR-004**: Each candidate MUST be checked: strategy runs without error, notes valid (positive duration, pitch 0..127, velocity 1..127, inside the span), a second run is identical, and provenance is complete; failures are recorded with a reason.
- **FR-005**: Valid candidates MUST be measured with the registered symbolic metrics and ranked by Pareto fronts against the targets (unknown values incomparable), and a shortlist (at most 5) MUST be drawn in rank order skipping semantic near-duplicates.
- **FR-006**: A cycle MUST be reported as successful only when at least one valid candidate lies inside every target band.
- **FR-007**: Reports MUST contain provenance and measurements only, with an explicit statement that values are measurements and not quality judgements; no listening or perceptual claim.
- **FR-008**: Promotion MUST require a review record (reviewer statement, decision, named candidates, note) and MUST refuse candidates that failed checks, are not in the shortlist, or come from an unsuccessful cycle; promoted presets go only to the lab collection, which nothing else in the product reads implicitly.
- **FR-009**: The lab MUST never load or execute code, contact a model or the network; briefs, reviews and promotions are validated data with a closed key set: unknown keys are refused and code-like keys (code, script, command, exec, shell, plugin, url, endpoint) are refused with `lab.code_field`.
- **FR-010**: Bounds: at most 256 evaluations per cycle, 32 strategies, 8 seeds, 8 parameter samples per strategy, 6 targets, 16 bars.
- **FR-011**: At least five documented cycles (brief, report, review, promotions) MUST be committed and reproduced exactly by an automated check that also verifies every promoted preset reproduces its fingerprint.
- **FR-012**: The feature MUST NOT change any strategy, catalog fixture, MCP golden or the 118-item baseline.

### Key Entities

- **Research brief**: question, hypothesis, author, targets, space, seed, budget.
- **Candidate**: strategy id/version, parameters, seed, stream, fingerprint, check status, metric and objective values, rank.
- **Cycle report**: brief id, counts (evaluated, valid, refused, failed checks), ranking, shortlist, success flag, disclaimer.
- **Review**: reviewer statement, decision (promote / reject), candidate ids, note.
- **Promoted preset**: cycle id, candidate provenance, review note; reproducible.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: At least 5 committed cycles reproduce byte-identically and are reported successful by the check.
- **SC-002**: 100% of promoted presets reproduce their recorded fingerprints.
- **SC-003**: Every negative brief/review/promotion fixture (at least 12) returns its documented error code.
- **SC-004**: The lab check completes within 5 minutes on the reference machine in Release.
- **SC-005**: Catalog, baseline and studio regressions stay green with unchanged fixtures.

## Assumptions

- Autonomous defaults (not owner approvals): bounds in FR-010; shortlist size 5; near-duplicate threshold = the MG-253 constant; fixture context = the catalog fixture context (D minor, 128 BPM, 4/4).
- "Claude-assisted research" is supported only as authorship provenance of a brief (`author` field); the committed cycles were drafted by the implementing agent offline and say so. The lab itself is offline.
- The review recorded in committed cycles is the implementing agent's documented review, labelled as such; it is not an owner approval.
- Calibrated bands describe the project's synthetic calibration pieces (MG-273), not real-world genre statistics.
