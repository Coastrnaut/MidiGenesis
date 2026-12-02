# New User Workflow Requirements Checklist: MG-553 New user workflow

**Purpose**: Unit tests for the requirements of the scripted first-launch journeys (credentials, durable workspace, save)
**Created**: 2026-12-01
**Feature**: [spec.md](../spec.md)

**Ownership**: reviewer-owned; `[x]` means the reviewer judged the requirement-quality criterion satisfied. Generated
unchecked for the lead (autonomous run; depth standard; audience PR reviewer). `/speckit-implement` reads checklist
state but does not modify markers.

## Requirement Completeness

- [x] CHK001 Is "first launch" defined by its preconditions (settings, provider profiles, credential store, audio device)? [Completeness, Spec §FR-001]
- [x] CHK002 Are both launch paths (default and workspace folder) specified with their steps and oracles? [Completeness, Spec §FR-002, §FR-003]
- [x] CHK003 Is "save" defined separately for the workspace path and the project-file path? [Completeness, Clarifications]

## Requirement Clarity

- [x] CHK004 Is "no credentials required" defined by observable signals (writes, prompts, network objects) rather than intent? [Clarity, Clarifications]
- [x] CHK005 Is "workspace created before composing" defined by checkable state at a precise moment (file on disk, writable, committed token)? [Clarity, Clarifications]
- [x] CHK006 Are the acceptance statuses met / not_met / gap defined with their effect on the run outcome? [Clarity, Data model]

## Requirement Consistency

- [x] CHK007 Is the gap rule consistent with MG-552 (gaps excluded from error rates, never counted as met)? [Consistency, Spec §FR-005, §FR-006]
- [x] CHK008 Are the credential rules consistent with constitution III (offline default, no hidden fallback)? [Consistency]

## Acceptance Criteria Quality

- [x] CHK009 Can SC-001..SC-004 be decided from the recorded report alone? [Measurability, Spec §SC]

## Scenario Coverage

- [x] CHK010 Is an exception flow (cancelled save) required with its expected outcome? [Coverage, Clarifications]
- [x] CHK011 Is persistence after reopen covered for the created song in at least one path? [Coverage, Spec §US1]

## Edge Case Coverage

- [x] CHK012 Are unexpected credential or consent dialogs and network objects defined as failures? [Edge Case, Spec §Edge Cases]

## Non-Functional Requirements

- [x] CHK013 Are privacy requirements for reports (no user-profile paths in recorded file names) carried over from MG-552? [Privacy, Gap]
- [x] CHK014 Is keyboard access represented (first-run focus on the description, Ctrl+S) in the journey steps? [Accessibility, Plan §Design]

## Dependencies & Assumptions

- [x] CHK015 Is the dependence on the quick-start wizard (MG-448) recorded as an owned gap with the exact missing control? [Dependency, Spec §Assumptions]
- [x] CHK016 Is the assumption that the command-line workspace option is the documented path stated and justified? [Assumption, Spec §Assumptions]

## Notes

- 16 items, all unchecked for the lead.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; scripted journeys and recorded-evidence tooling; owner-pending items listed as pending; release on hold
