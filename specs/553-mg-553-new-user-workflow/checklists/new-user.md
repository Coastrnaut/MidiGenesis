# New User Workflow Requirements Checklist: MG-553 New user workflow

**Purpose**: Unit tests for the requirements of the scripted first-launch journeys (credentials, durable workspace, save)
**Created**: 2026-12-01
**Feature**: [spec.md](../spec.md)

**Ownership**: reviewer-owned; `[x]` means the reviewer judged the requirement-quality criterion satisfied. Generated
unchecked for the lead (autonomous run; depth standard; audience PR reviewer). `/speckit-implement` reads checklist
state but does not modify markers.

## Requirement Completeness

- [ ] CHK001 Is "first launch" defined by its preconditions (settings, provider profiles, credential store, audio device)? [Completeness, Spec §FR-001]
- [ ] CHK002 Are both launch paths (default and workspace folder) specified with their steps and oracles? [Completeness, Spec §FR-002, §FR-003]
- [ ] CHK003 Is "save" defined separately for the workspace path and the project-file path? [Completeness, Clarifications]

## Requirement Clarity

- [ ] CHK004 Is "no credentials required" defined by observable signals (writes, prompts, network objects) rather than intent? [Clarity, Clarifications]
- [ ] CHK005 Is "workspace created before composing" defined by checkable state at a precise moment (file on disk, writable, committed token)? [Clarity, Clarifications]
- [ ] CHK006 Are the acceptance statuses met / not_met / gap defined with their effect on the run outcome? [Clarity, Data model]

## Requirement Consistency

- [ ] CHK007 Is the gap rule consistent with MG-552 (gaps excluded from error rates, never counted as met)? [Consistency, Spec §FR-005, §FR-006]
- [ ] CHK008 Are the credential rules consistent with constitution III (offline default, no hidden fallback)? [Consistency]

## Acceptance Criteria Quality

- [ ] CHK009 Can SC-001..SC-004 be decided from the recorded report alone? [Measurability, Spec §SC]

## Scenario Coverage

- [ ] CHK010 Is an exception flow (cancelled save) required with its expected outcome? [Coverage, Clarifications]
- [ ] CHK011 Is persistence after reopen covered for the created song in at least one path? [Coverage, Spec §US1]

## Edge Case Coverage

- [ ] CHK012 Are unexpected credential or consent dialogs and network objects defined as failures? [Edge Case, Spec §Edge Cases]

## Non-Functional Requirements

- [ ] CHK013 Are privacy requirements for reports (no user-profile paths in recorded file names) carried over from MG-552? [Privacy, Gap]
- [ ] CHK014 Is keyboard access represented (first-run focus on the description, Ctrl+S) in the journey steps? [Accessibility, Plan §Design]

## Dependencies & Assumptions

- [ ] CHK015 Is the dependence on the quick-start wizard (MG-448) recorded as an owned gap with the exact missing control? [Dependency, Spec §Assumptions]
- [ ] CHK016 Is the assumption that the command-line workspace option is the documented path stated and justified? [Assumption, Spec §Assumptions]

## Notes

- 16 items, all unchecked for the lead.
