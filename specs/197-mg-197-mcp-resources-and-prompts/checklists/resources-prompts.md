# Resources and Prompts Requirements Checklist: MG-197

**Purpose**: Reviewer-owned requirements-quality review of host capability detection, resource identity and prompt injection boundaries
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion satisfied; it does not mean implementation is done.
`/speckit-implement` reads these markers but never changes them.

## Requirement Completeness

- [x] CHK001 - Are all resources listed with uri, media type, version rule and source of content? [Completeness, data-model.md]
- [x] CHK002 - Are the method shapes for both pinned revisions specified, including modern-only fields? [Completeness, contracts]
- [x] CHK003 - Are prompt arguments specified with requiredness and limits for every prompt? [Completeness, Spec §Clarifications]
- [x] CHK004 - Are the official sources for each protocol fact recorded with URL and access date? [Traceability, research.md]

## Requirement Clarity

- [x] CHK005 - Is the data-block boundary (markers, escaping, control characters) defined precisely enough to be checked mechanically? [Clarity, contracts Injection boundary]
- [x] CHK006 - Is "host capability detection" defined as announced capabilities plus a tools-only fallback, with the exact capability objects? [Clarity, Spec §US3]
- [x] CHK007 - Is the valid URI grammar (scheme, segments, id patterns) and the invalid set explicit? [Clarity, research D3]

## Requirement Consistency

- [x] CHK008 - Is the error-code choice consistent with the existing six-code policy and is the legacy deviation documented? [Consistency, research D1]
- [x] CHK009 - Are resource permissions consistent with MG-196 grants and session restrictions? [Consistency, Spec §FR-006]
- [x] CHK010 - Are caching hints consistent with the caching page for the new methods, and is the existing-method gap recorded? [Consistency, research D2]

## Scenario and Edge Case Coverage

- [x] CHK011 - Are file/https URIs, traversal segments, closed sessions and other-session ids covered? [Coverage, Spec §Edge Cases]
- [x] CHK012 - Are unsupported methods (subscribe, listen, completion) covered in both eras? [Coverage, Spec §US3]
- [x] CHK013 - Are oversized, control-character and unknown arguments covered? [Coverage, Spec §US2]

## Security and Non-Functional

- [x] CHK014 - Is it stated that fixed prompt text never grants capabilities, writes files or applies candidates? [Security, Spec §US2/AC3]
- [x] CHK015 - Is the offline default preserved (no web resources, no fetches)? [Security, Constitution II]
- [x] CHK016 - Are resource contents original or produced by the project's own library (no copied material)? [Provenance, Constitution VII]

## Dependencies, Evidence and Regression

- [x] CHK017 - Are the intentional golden changes enumerated (capabilities, legacy resources/list, guide.read) and all other lines required unchanged? [Regression, plan Migration]
- [x] CHK018 - Are gate tests and evidence files named? [Traceability, plan Gate]
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; spot-checked all-or-nothing edits with byte-compared session state on every refusal, export content returned in-band with no destination input and a scan proving no file writes, the default read-only permission policy with launch-time grants and denial before argument validation, and resources/prompts for both pinned revisions with escaped user data. Known deviations are documented (caching hints only on new methods; -32602 for unknown resources). At merge the audio describer was fixed for mono buffers and tiny sample rates (src/export), so the export tool's workaround is no longer required.
