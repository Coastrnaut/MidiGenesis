# Export Requirements Checklist: MG-195 Audio and export tools

**Purpose**: Reviewer-owned requirements-quality review of no arbitrary file write, explicit export confirmation, bounds and provenance
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion satisfied; it does not mean implementation is done.
`/speckit-implement` reads these markers but never changes them.

## Requirement Completeness

- [x] CHK001 - Are all three export outputs (MIDI, MusicXML, audio preview metadata) specified with every returned field? [Completeness, Spec §FR-001..FR-003, contracts/export-tools.md]
- [x] CHK002 - Is the absence of any destination, path or file-name input stated for every export tool? [Completeness, Spec §FR-004]
- [x] CHK003 - Is the order "confirmation check before any target resolution or rendering" specified? [Completeness, contracts rule 1]
- [x] CHK004 - Is provenance (revision, project or candidate, not written to disk) required on every result? [Completeness, Spec §Key Entities]

## Requirement Clarity

- [x] CHK005 - Is "explicit confirmation" defined as a concrete user action, with who can and cannot give it (the model cannot)? [Clarity, Spec §Clarifications]
- [x] CHK006 - Is "bounded" quantified (180000 bytes, 1..30 s preview, 3 s WAV, 16 kHz mono)? [Clarity, Spec §Clarifications]
- [x] CHK007 - Is the audio excerpt rule (which notes, cut point, tail) defined precisely enough to be reproduced? [Clarity, contracts rule 5]

## Requirement Consistency

- [x] CHK008 - Is the export class consistent with the registry's closed capability set and side-effect rules? [Consistency, data-model.md]
- [x] CHK009 - Are "approved local rendering" and the non-goal "no SoundFont or external synthesizer" consistent? [Consistency, Spec §Non-goals]
- [x] CHK010 - Is the MG-195 confirmation consistent with the later MG-196 per-capability grants (same capability name)? [Consistency, Spec §Assumptions]

## Scenario and Edge Case Coverage

- [x] CHK011 - Are percussion-only projects, silent excerpts and oversize outputs covered? [Coverage, Spec §Edge Cases]
- [x] CHK012 - Are target errors (unknown session, unopened project, foreign candidate) covered for export tools? [Coverage, Spec §Edge Cases]

## Non-Functional, Security and Licensing

- [x] CHK013 - Is the offline default preserved (no requirement implies a connection; content goes only to the local client)? [Security, Constitution II/III]
- [x] CHK014 - Is the measurable proof of "no arbitrary file write" (folder snapshot, closed schemas, source scan) defined? [Measurability, Spec §Clarifications]
- [x] CHK015 - Is schema validity of MusicXML stated against the official 4.0 schema with a negative control? [Measurability, Spec §SC-003]
- [x] CHK016 - Are no new third-party assets (samples, SoundFonts, schemas) introduced, and is that stated? [Dependency, Constitution VII]

## Dependencies, Evidence and Regression

- [x] CHK017 - Are reused library functions named and stated unchanged? [Dependency, Spec §Assumptions]
- [x] CHK018 - Are gate tests and evidence files named? [Traceability, plan Gate]
- [x] CHK019 - Is preservation of existing tools and goldens (only added entries) stated? [Regression, plan Migration]
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; spot-checked all-or-nothing edits with byte-compared session state on every refusal, export content returned in-band with no destination input and a scan proving no file writes, the default read-only permission policy with launch-time grants and denial before argument validation, and resources/prompts for both pinned revisions with escaped user data. Known deviations are documented (caching hints only on new methods; -32602 for unknown resources). At merge the audio describer was fixed for mono buffers and tiny sample rates (src/export), so the export tool's workaround is no longer required.
