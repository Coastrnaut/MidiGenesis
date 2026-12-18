# Checklist: MG-3620 amendment 001 (T009)

**Purpose**: specification quality of amendment 001 (the /speckit-specify items), then requirement quality (the
/speckit-checklist items). Each item was reviewed against amendments/001.md; it is ticked only when met.

## Content quality

- [x] No implementation details in the specification section. Product-facing names are allowed, under the CLAUDE.md rule
      for requirements.md: reason codes, the mg.chart.selection/1 schema and the existing refusal chart.write.stale.
      Files and functions appear only under Plan.
- [x] Focused on the reviewer's value: no proposal is selected on a broken linked return, and each parent keeps its own
      provenance.
- [x] All mandatory sections are completed: scenarios, requirements, success criteria and assumptions.

## Requirement completeness

- [x] No [NEEDS CLARIFICATION] markers remain. Three questions were resolved under Clarifications.
- [x] Requirements are testable and unambiguous. FR-26 names the checks that decide a member. FR-27 gives the order of
      the reasons. FR-28 lists the output fields.
- [x] Success criteria are measurable: SC-8 sets out each case's expected status and reason, SC-9 lists the expected
      digests and the refusal code, and SC-10 requires byte equality.
- [x] Every story has a Given/When/Then (scenarios 1 and 2, with 3 and 2 cases).
- [x] Edge cases are covered:
  - a missing phrase counts as unknown;
  - a missing delta counts as no gain;
  - there is no eligible proposal;
  - ties are broken;
  - a re-pitch-only member is not blocking (decision 128).
- [x] Scope is bounded. There is no CLI or MCP command, no private chart, and nothing is read in CI.
- [x] Dependencies and assumptions are named: MG-3619 receipts, MG-3607 identity reports, decision 128 and the morph
      dual-gain rule.

## Requirement quality (checklist pass)

- [x] Consistent with FR-20: restore is the same unchanged extract and write; SC-9 applies FR-20's rule (a lane comes back byte
      for byte or with only its own TAKE line rewritten, and the same MIDI).
- [x] Consistent with owner decision 128: only verdict checks block a member (FR-26 and the clarification).
- [x] Consistent with the spec's privacy rule: synthetic notes only, and the 001 charts are never read or committed
      (FR-29).
- [x] The evidence is named: the test core.chart_proposal and its printed lines (A002..A004).
- [x] Offline: no provider, network or resend applies. The selector reads values only.
- [x] Determinism is stated (FR-28) and tested (SC-10).
