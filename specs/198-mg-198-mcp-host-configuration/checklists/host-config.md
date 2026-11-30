# Host Configuration Requirements Checklist: MG-198 MCP host configuration

**Purpose**: Reviewer-owned unit tests for the requirements of the host configuration feature (claims, quoting, refusals, offline)
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means a reviewer judged the requirement-quality criterion satisfied; it does not mean implementation is
complete. Generated items are left unchecked. `/speckit-implement` reads this state but never changes markers.

## Requirement Completeness

- [x] CHK001 - Are the required outputs for each host (Claude Code command, project file, Desktop document) all specified? [Completeness, Spec §FR-001]
- [x] CHK002 - Is the default server name and its allowed character set documented? [Completeness, Spec §FR-002]
- [x] CHK003 - Are the install steps for a copy outside the build tree specified, including the default location? [Completeness, Spec §US3]
- [x] CHK004 - Is the host-side tool naming rule stated together with its source (documented vs observed)? [Completeness, Spec §FR-005]

## Requirement Clarity

- [x] CHK005 - Is "quote arguments that contain shell-special characters" defined by an explicit character set? [Clarity, Spec §FR-003]
- [x] CHK006 - Is "build tree" defined precisely enough to be tested without a file-system probe? [Clarity, Spec §FR-006]
- [x] CHK007 - Is "absolute path" defined for Windows (drive-letter form, UNC handling)? [Ambiguity, Spec §FR-004]

## Requirement Consistency

- [x] CHK008 - Are the grant values accepted by the generator the same as the server's launch-grantable set? [Consistency, Spec §FR-004]
- [x] CHK009 - Do the documentation and the generator describe the same file locations and restart steps? [Consistency, Spec §FR-007]

## Acceptance Criteria Quality

- [x] CHK010 - Can "copy-pasteable" be verified objectively (JSON parse and argument round-trip)? [Measurability, Spec §SC-001]
- [x] CHK011 - Is the allow-list contents criterion (exactly the read-only tools) objectively checkable? [Measurability, Spec §SC-003]

## Scenario and Edge Case Coverage

- [x] CHK012 - Are refusal scenarios (relative path, quotes, unknown grant, bad name, unknown host) all listed with their exit behaviour? [Coverage, Spec §Edge Cases]
- [x] CHK013 - Is the no-roots scenario specified? [Edge Case, Spec §Edge Cases]
- [x] CHK014 - Are environment-variable forms in paths addressed for both hosts? [Edge Case, Spec §Edge Cases]

## Claims, Offline and Safety

- [x] CHK015 - Does the spec forbid any claim about Claude Desktop beyond the official documentation without an observed handshake? [Assumption, Spec §Assumptions]
- [x] CHK016 - Is the observed Claude Code session identified by version, date and evidence file? [Traceability, Spec §FR-007]
- [x] CHK017 - Is it explicit that no host configuration file is edited by the feature? [Completeness, Spec §FR-008]
- [x] CHK018 - Is the official source URL and access date required for every host fact? [Traceability, Spec §SC-004]

## Notes

- Reviewer-owned; items intentionally unchecked.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; host-config refusals and doc sources cross-checked.
