# Privacy Text Requirements Checklist: The texts say loopback sends are exempt and audits are kept

**Purpose**: Unit tests for the requirements of MG-4598
**Created**: 2026-12-24
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means an outside reader judged the requirement text good enough. The writer left every box open.

## Requirement Completeness

- [x] CHK001 - Is every wrong text listed with file and line (header, two engines.md lines, three audit lines)? [Completeness, Spec §Facts] (reader T1R, 2026-12-24: right; checked engines.md:193, :586, ai-composer.md:1329, privacy-security.md:408, :671, project_header.cpp:286; the next sentences at those places are now covered too)
- [x] CHK002 - Is each replacement sentence written out in full? [Completeness, Spec §Clarifications] (reader T1R, 2026-12-24: right; the header proposal was reworded to cover a server on another computer of the local network, still waiting for the owner)
- [x] CHK003 - Are the lines that stay (ai-composer.md:733-737, :1322) named with the reason? [Completeness, Spec §FR-006] (reader T1R, 2026-12-24: right; both read and correct as they stand)

## Requirement Clarity

- [x] CHK004 - Is "a model server on this computer" distinguished from a local server reached over the network? [Clarity, Spec §Edge Cases] (reader T1R, 2026-12-24: right, after the fix: the header proposal's "Cloud providers" left a network server out; now "a provider on another computer")
- [x] CHK005 - Is the audit table the sentences describe named (provider_audit, not the older audit table)? [Clarity, Spec §Facts] (reader T1R, 2026-12-24: right)

## Requirement Consistency

- [ ] CHK006 - Do the header and engines.md sentences name the same check box with the same words? [Consistency, Spec §Clarifications] (reader T1R, 2026-12-24: open, waits for the owner's text; as proposed both use the words of panels.cpp:732, but the header sentence is not yet approved)
- [x] CHK007 - Does "open for writing" agree with the studio's read-only message? [Consistency, Spec §Edge Cases] (reader T1R, 2026-12-24: right; mainwindow.cpp:294-297)
- [x] CHK008 - Is the shared header file with MG-4597 named so the two do not overwrite each other? [Dependency, Spec §Assumptions] (reader T1R, 2026-12-24: right; MG-4597's spec names it too)

## Acceptance Criteria Quality

- [x] CHK009 - Can SC-001 and SC-002 be counted from the files alone? [Measurability] (reader T1R, 2026-12-24: right)
- [x] CHK010 - Is the test tied to the consent default so a default change is caught? [Measurability, Spec §FR-005] (reader T1R, 2026-12-24: right; ConsentPolicy{}.loopback, consent_policy.h:22-23)

## Owner and Scope

- [x] CHK011 - Is the header sentence marked WAITING FOR OWNER, with what ships until then? [Gap, Spec §FR-001] (reader T1R, 2026-12-24: right; the Clarification now also says where the yes is recorded)
- [x] CHK012 - Is it stated that the MG-171 exemption and all behaviour stay? [Scope, Spec §FR-004] (reader T1R, 2026-12-24: right; an Assumptions line now says so for all behaviour)
- [x] CHK013 - Is the B10.5 limit (nothing of MG-1171..1183) stated? [Constraint, Spec §Assumptions] (reader T1R, 2026-12-24: right)

## Notes

- `/speckit-implement` reads these boxes; it does not change them.
