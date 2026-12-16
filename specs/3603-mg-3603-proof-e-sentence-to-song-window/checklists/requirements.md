# Specification Quality Checklist: Proof E window, the brief editor, Write, Apply and the offline route

**Purpose**: Validate specification completeness and quality, reviewed against the landed code
**Created**: 2026-12-15
**Feature**: [spec.md](../spec.md)

## Content Quality

- [x] No implementation details (languages, frameworks, APIs)
- [x] Focused on user value and business needs
- [x] Written for non-technical stakeholders
- [x] All mandatory sections completed

## Requirement Completeness

- [x] No [NEEDS CLARIFICATION] markers remain
- [x] Requirements are testable and unambiguous
- [x] Success criteria are measurable
- [x] Success criteria are technology-agnostic (no implementation details)
- [x] All acceptance scenarios are defined
- [x] Edge cases are identified
- [x] Scope is clearly bounded
- [x] Dependencies and assumptions identified

## Feature Readiness

- [x] All functional requirements have clear acceptance criteria
- [x] User scenarios cover primary flows
- [x] Feature meets measurable outcomes defined in Success Criteria
- [x] No implementation details leak into specification

## Review against the landed code (main 579b097e0)

- [x] FR-001: Brief and Write from brief on the simple page hand the description to the brief editor in the AI verbs
  panel (src/gui/simple_compose_page.cpp, studio_shell.cpp); there is no preset choice on that route.
- [x] FR-002: Band, Feel, Form and Sound fields are keyboard-reachable controls with accessible names, and each mark is
  shown as text (src/gui/brief_editor.cpp; test_proof_e_gui editorKeyboardAndMarks).
- [x] FR-011: no switch: one backend per run, failures are shown, and the offline route is taken only when no AI is
  connected, announced (ProofEPanel::write, updateButtons).
- [x] FR-012: the run uses a `brief/<run>` draft branch of the open song; Apply alone writes main; Discard adds nothing
  (spec wording fixed from "new project" to the open song; core.proof_e_flow caseApply, test_proof_e_gui).
- [x] FR-014: the chart check counts and every comparison row are shown beside Apply and recorded in the apply event.
- [x] FR-015 and FR-W02: the offline Write uses offlineRequest (profile preset, tempo, key, metre, sections), is
  labelled OFFLINE, sends nothing and lists the rock stand-in (caseOffline, offlineWriteAnnounced).
- [x] FR-W01: the AI brief, the write and each repair send are shown with text and cost before the person confirms
  (prepareAiBrief, write, the repair confirm).
- [x] FR-W03 (reader M1, added to the spec): startRun refuses `proof_e.open_send` while any `brief/*` branch has an
  open send; the person-only close records `uncertain_closed` (core.proof_e_flow, openSendBlocksUntilClosed).
- [x] FR-W04 (reader M2, added): a closed panel cancels its send, nothing touches it afterwards, and Brief, Write, Apply
  and Discard refuse while a send runs (closedMidSend).
- [x] FR-W05 (reader L1, added): the main version and its proof_e.apply event are one transaction on the head the
  result was shown on (applyKept).
- [x] Reader L2 is covered by the edge case "the text box changes after a preview" (the send carries its prepared
  sentence).
- [x] Edge cases (declined repair, stale brief, moved main, non-person Apply) each have a test.

## Notes

- Product-facing names (test names, diagnostic codes such as `proof_e.open_send` and `candidate.stale`, the branch
  form `brief/<run>`) are not implementation details. Function names in the review section point at evidence only;
  they are not in spec.md.
