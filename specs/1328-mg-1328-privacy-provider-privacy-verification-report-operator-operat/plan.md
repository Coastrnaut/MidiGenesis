# Implementation Plan: Operator payload report of surplus personal data in cloud requests (MG-1328)

**Branch**: `feat/spec-ahead-1` (spec ahead; a build agent implements later) | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

The report reads what a session audit already kept: `AuditRecord.transcript->request` (the MG-179-redacted system and
turns, include/midigenesis/ai/audit.h:81) and `AuditRecord.providerClass` (audit.h:126, values mock, replay, local,
cloud, offline). A new Qt-free mg_core unit `payload_personal_report` builds the song's personal-field inventory from
`Composition::title`, `tracks[].name` and `metadata` (include/midigenesis/core/score.h:122), the policy's
`personalTerms` (include/midigenesis/ai/privacy.h:25) and an optional operator context, applies the MG-179 alias rule
(`effectiveTrackAliases`, privacy.h) so role-like names are not personal, and searches each cloud record's request text
whole-word with Unicode simple case folding. A read-only studio command `privacy payload-report` loads the song and the
audit through the existing reader `readAuditFile` (src/cli/studio/studio_audit_file.h) and prints the report. Nothing
is sent, written or decrypted.

**Agent-doable part only.** Running the report on audit files of real paid or live sessions is operator-run and never
done by an agent; this plan builds the rule, the command and planted tests. No live model call is planned.

## Technical Context

**Language/Version**: C++20 (MSVC primary; GCC/Clang dev builds)
**Primary Dependencies**: mg_core `ai/privacy.h` (`PrivacyPolicy`, `effectiveTrackAliases`, `songTrackAliases`),
`ai/audit.h` (`SessionAudit`, `AuditRecord`, `AuditTranscript`), `core/score.h`, `core/text.h` (`isValidUtf8`);
mg_studio_cli `studio_audit_file.h` (`readAuditFile`), studio row registry (`studio_core.h`, `CommandRow`, `CatalogInfo`)
**Storage**: none (in-memory report; reads the song and one audit file)
**Testing**: new program `payload_personal_report_check` (tests/core_standalone/) registered in
tests/privacy_provider.cmake as `backlog.cap_0042.ac01_measure_unneeded_personal_data_cloud`; new program
`privacy_payload_report_cli_check` driving `midigenesis_studio_core` on a planted song and planted plain audit file,
registered in tests/cli/CMakeLists.txt as `cli.cap_0042_payload_report`; new fold check `core.text_fold`
(`text_fold_check`, shared with MG-1298)
**Target Platform**: Windows x64 of record; Linux/macOS dev builds
**Project Type**: desktop app with a Qt-free core and CLI
**Performance Goals**: an audit of 10,000 records with 20 personal fields each is reported in under 5 s (linear scan)
**Constraints**: mg_core stays Qt-free and network-free; the report never contains a personal value, request text, key
or path; zero outbound connections (planted files, mock/replay records only); an encrypted audit is refused, never
decrypted
**Scale/Scope**: about 250 lines core, 150 lines CLI, one fold helper, two test programs

## Constitution Check

- I/II Qt-free, offline core: the rule is in mg_core; the command is in mg_studio_cli; nothing contacts a provider. PASS
- III Safe optional integrations: read-only; no send, retry, fallback or switch. PASS
- V Proportionate verification: one core check with the plant, one CLI check, one fold check. PASS
- VI Honest claims: "minimal" only when every cloud record was measured; otherwise `minimal_for_measured` with counts. PASS
- VII Privacy: output names fields by kind and position; context file values in memory only. PASS

Post-design re-check: PASS (no new dependency, no Qt in core, no golden rewritten, older audits take the
"not measurable" route).

## Project Structure

### Documentation (this feature)

```text
specs/1328-mg-1328-privacy-provider-privacy-verification-report-operator-operat/
├── spec.md  plan.md  research.md  data-model.md  quickstart.md  tasks.md
├── contracts/payload-report.md
└── checklists/requirements.md, checklists/privacy-report.md
```

### Source Code (repository root)

```text
include/midigenesis/core/text_fold.h              # foldCaseUtf8, containsWholeWordFolded (shared with MG-1298)
src/core/text_fold.cpp                            # simple case folding table U+0000..U+058F
include/midigenesis/ai/payload_personal_report.h  # PersonalField, PersonalInventory, RecordMeasurement, PayloadReport
src/ai/consent/payload_personal_report.cpp        # personalInventory(), measureRecord(), measureAudit(), reportToJson()
src/cli/studio/studio_privacy_report.cpp          # `privacy payload-report` row (read), addPrivacyReportCommands
src/cli/studio/studio_core.h, src/cli/studio/studio_commands.cpp   # declare and register the row
tests/core_standalone/payload_personal_report_check.cpp   # backlog.cap_0042.ac01_... (with the plant)
tests/core_standalone/text_fold_check.cpp                 # core.text_fold
tests/cli/privacy_payload_report_cli_check.cpp            # cli.cap_0042_payload_report
tests/fixtures/privacy/payload_report/                    # planted song (.mgproj) and plain audit JSON, no real data
tests/privacy_provider.cmake, tests/core/CMakeLists.txt (core.text_fold), tests/cli/CMakeLists.txt
tests/governance/gate_core_step/core-step-dropped-tests.tsv, tests/r6/end_user_paths/honesty-reasons.json
tests/resources/generated/reference/interfaces/interface-index.json, docs/cli/README.md
```

**Structure Decision**: one new core unit beside `privacy_summary` in src/ai/consent (globbed sources, no CMake edit
for it); one new `studio_privacy_report.cpp` (globbed by studio_sources.cmake). No studio window part (operator
artifact, not the send-preview screen), so no GUI split.

**Shared with**: MG-1298 (proposal review, musician: measure) uses `core/text_fold.h` for its history search; this plan
owns `text_fold.h/.cpp` and `core.text_fold`; MG-1298 only calls them. MG-1299 shares no file with this feature.

## Complexity Tracking

None.
