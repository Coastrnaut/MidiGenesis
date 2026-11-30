# Robustness Requirements Quality Checklist: MG-166 MGL robustness

**Purpose**: Reviewer-owned audit of requirement completeness, clarity and testability (depth: standard; audience: lead reviewer)
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirements-quality criterion satisfied; it does not mean implementation is done.
`/speckit-implement` reads checklist state but does not modify markers.

## Requirement Completeness

- [x] CHK001 - Are all pipeline stages exercised per input enumerated? [Completeness, Spec §FR-002]
- [x] CHK002 - Are the adversarial categories (deep references, explosive repeats, extreme numbers, invalid tick math, hostile strings) enumerated? [Completeness, Spec §FR-001]
- [x] CHK003 - Is the handling of harness-found defects (fix + reproducer) specified? [Completeness, Spec §FR-005, §Clarifications]

## Requirement Clarity

- [x] CHK004 - Is "bounded" quantified for time, diagnostics, tokens, notes and input size? [Clarity, Spec §Clarifications]
- [x] CHK005 - Is sanitization defined character class by character class, with a length bound? [Clarity, Spec §FR-004]
- [x] CHK006 - Are campaign seeds, sizes and seed inputs fixed so findings are reproducible? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [x] CHK007 - Is sanitization consistent with "historical diagnostics unchanged" for ordinary messages? [Consistency, Spec §Clarifications]
- [x] CHK008 - Is "fix in core" consistent with "valid plans compile exactly as before"? [Consistency, Spec §FR-005, §FR-006]

## Acceptance Criteria Quality

- [x] CHK009 - Can zero findings over the pinned campaigns be verified objectively? [Measurability, Spec §SC-001]
- [x] CHK010 - Is "regression of earlier MIDI behaviour" tied to named oracles and pins? [Measurability, Spec §Clarifications]

## Security, Dependencies, Evidence

- [x] CHK011 - Are terminal-injection and bidirectional-text threats named with the mitigations? [Security, research R-166-2]
- [x] CHK012 - Is the absence of coverage-guided fuzzing stated as a limitation rather than claimed coverage? [Honesty, research R-166-1]
- [x] CHK013 - Is the offline, dependency-free constraint stated for the harness and CLI? [Dependency, plan]
- [x] CHK014 - Is it explicit that robustness checks never modify compositions or locks? [Lock invariant, Gap]
- [x] CHK015 - Are evidence expectations (red phase, Debug/Release/core gates, raw logs) defined? [Traceability, plan]
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; spot-checked fixed campaign seeds, the stated limitation that fuzzing is not coverage-guided, and the depth/size limits (mgl.motif.too_deep, too_long); the robustness API takes no composition, so locks cannot be modified (CHK014).
