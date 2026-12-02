# AI Activity View Requirements Checklist: MG-595

**Purpose**: Reviewer audit of the requirements quality for the AI activity view (durable state only, counted
progress, recorded cost, approvals, links, menu-free access, accessibility, evidence).
**Created**: 2026-12-02
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirement-quality criterion satisfied; it does not mean the
implementation is done. Generated unchecked (agent run); `/speckit-implement` reads but never sets these markers.

## Requirement Completeness

- [x] CHK001 - Are all five content areas (working now, sessions, approvals, contextual actions, cost) specified with their sources? [Completeness, Spec §FR-001..FR-006]
- [x] CHK002 - Is every row kind required to carry a link, and is a destination defined for each kind? [Completeness, Spec §FR-007, Clarifications]
- [x] CHK003 - Are the empty, no-workspace and unreadable-record states each specified with their wording? [Completeness, Edge Cases, Spec §FR-011]

## Requirement Clarity

- [x] CHK004 - Is "finished" defined (succeeded and cancelled) and distinguished from failed? [Clarity, Assumptions]
- [x] CHK005 - Is "now" defined precisely (open session statuses; running, uncertain, interrupted tasks)? [Clarity, Clarifications]
- [x] CHK006 - Is the chosen budget period for the cost line defined unambiguously? [Clarity, Clarifications]

## Requirement Consistency

- [x] CHK007 - Are counts required to equal the existing read models (task cards, inbox, cost view) so the view cannot disagree with them? [Consistency, Spec §SC-002]
- [x] CHK008 - Is the uncertain-state wording consistent with MG-594 and MG-505 (never resent automatically)? [Consistency, Edge Cases]

## Acceptance Criteria Quality

- [x] CHK009 - Is "no invented progress" measurable (no percent sign, no time estimate in progress text)? [Measurability, Spec §FR-003, §SC-002]
- [x] CHK010 - Is "reachable without menus" measurable as a one-step path from the main window? [Measurability, Spec §SC-001]
- [x] CHK011 - Is "writes nothing" measurable (record count unchanged)? [Measurability, Spec §SC-004]

## Scenario Coverage

- [x] CHK012 - Are closed sessions, settled open sessions and paused sessions each covered? [Coverage, Spec §FR-012]
- [x] CHK013 - Are unknown token usage and unknown cost required to stay named rather than zero? [Coverage, Spec §FR-005]
- [x] CHK014 - Is refresh behaviour defined without extrapolation between reads? [Coverage, Clarifications]

## Non-Functional Requirements

- [x] CHK015 - Are accessible names, text-only row meaning and keyboard activation required for every control? [Accessibility, Spec §FR-010]
- [x] CHK016 - Is the "no network, no writes" property required for the view and its timer? [Security, Spec §FR-009]
- [x] CHK017 - Is privacy addressed (no prompts, transcripts or keys shown; only recorded labels)? [Privacy, Gap]

## Dependencies & Assumptions

- [x] CHK018 - Is the dependency on MG-584 for final placement documented with the interim path? [Dependency, Plan §Divergence]
- [x] CHK019 - Are the reused read models (MG-454, MG-463, MG-468, MG-469, MG-475, MG-594) named as the only authorities? [Dependency, Plan]

## Evidence

- [x] CHK020 - Are red-phase, targeted test and core-only logs required, and is "automated checks are not user research" stated? [Traceability, Plan §Testing]
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; scripted mocks only; real provider checks in MG-607; owner-pending human checks labelled
