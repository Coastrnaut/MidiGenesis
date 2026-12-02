# Contextual AI Actions Requirements Checklist: MG-594

**Purpose**: Reviewer audit of the requirements quality for contextual AI actions (preview, locks, candidates, provider
route, durability, keyboard access, evidence).
**Created**: 2026-12-01
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirement-quality criterion satisfied; it does not mean the
implementation is done. Generated unchecked (agent run); `/speckit-implement` reads but never sets these markers.

## Requirement Completeness

- [x] CHK001 - Are all nine action/target combinations (3 actions x 3 targets) and their availability rules specified? [Completeness, Spec §FR-001, §FR-002]
- [x] CHK002 - Does the spec define what the preview contains for each route (offline counts, provider payload scope)? [Completeness, Spec §FR-003]
- [x] CHK003 - Is the order of durable writes on create (request, session/task, action record, results, outcome) documented? [Completeness, Spec §FR-007, Clarifications]
- [x] CHK004 - Are the outcome states of an action (stored, refused, failed, interrupted, uncertain) all defined? [Completeness, Spec §FR-013, §FR-016]

## Requirement Clarity

- [x] CHK005 - Is "selection target" defined precisely for regenerate/vary (whole bars) versus revise (chosen notes only)? [Clarity, Clarifications]
- [x] CHK006 - Is the binding between preview and create (digest over song version and request) stated unambiguously? [Clarity, Spec §FR-005]
- [x] CHK007 - Is "respects locks" specified for both locked tracks (excluded) and locked notes/regions (never changed)? [Clarity, Spec §FR-006]

## Requirement Consistency

- [x] CHK008 - Are the approval semantics consistent with the Round 3 approval inbox (guided hold, person-only decision)? [Consistency, Spec §FR-010, §FR-014]
- [x] CHK009 - Is the provider-route behaviour consistent with MG-505 (save first, intent before send, no automatic resend)? [Consistency, Spec §FR-011]
- [x] CHK010 - Are the same actions and names required across all three editors and the toolbar? [Consistency, Spec §FR-001, US5]

## Acceptance Criteria Quality

- [x] CHK011 - Can "zero writes to the accepted song" be objectively measured (head before/after)? [Measurability, Spec §SC-002]
- [x] CHK012 - Is the 3-step reachability target measurable from a defined starting state? [Measurability, Spec §SC-001]

## Scenario Coverage

- [x] CHK013 - Are recovery requirements defined for a crash between the action record and the outcome? [Coverage, Recovery, Spec §FR-016]
- [x] CHK014 - Are requirements defined for alternatives that are identical, refused or produce no change? [Coverage, Edge Case]
- [x] CHK015 - Are requirements defined for a song changed between preview and create? [Coverage, Edge Case, Spec §FR-005]
- [x] CHK016 - Are read-only projects and projects without a song workspace covered? [Coverage, Edge Cases]

## Non-Functional Requirements

- [x] CHK017 - Are keyboard paths and accessible names required for every menu entry, toolbar action and dialog control? [Accessibility, Spec §FR-015]
- [x] CHK018 - Is the "no network without a provider" requirement stated, including that tests use only mocks labelled mock? [Security, Spec §SC-005]
- [x] CHK019 - Is payload minimization (only in-scope notes) required for the provider route? [Privacy, Spec §FR-011]
- [x] CHK020 - Is a bound on preview cost stated (at most 8 alternatives) without unmeasured timing claims? [Performance, Plan]

## Dependencies & Assumptions

- [x] CHK021 - Is the dependency on MG-590 (parallel) and the behaviour until it lands documented? [Dependency, Assumptions, Plan §Divergence]
- [x] CHK022 - Is the limitation of one open guided session per action documented with its effect on other panels? [Assumption, Research R3]
- [x] CHK023 - Is the non-goal "no editor paint-path changes" stated and consistent with the hook design? [Non-goals, Plan]

## Evidence

- [x] CHK024 - Are red-phase and targeted test logs required as evidence, with prior regression suites named? [Traceability, Plan §Testing]
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; scripted mocks only; real provider checks in MG-607; owner-pending human checks labelled
