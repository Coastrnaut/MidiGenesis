# Implementation Plan: Check a song against the brief form (MG-1968)

**Branch**: `feat/g012-mgl` | **Date**: 2026-12-19 | **Spec**: [spec.md](spec.md)

## Summary

A new analysis unit src/analysis/adherence/brief_form.cpp with declarations added to
include/midigenesis/analysis/brief_adherence.h: `BriefForm`, `briefFormFromJson` (strict `mg.brief_form/1`),
`checkBriefForm(form, composition)` returning a `BriefFormVerdict` (status, fields, tempo changes) and its JSON. Key and
metre text are read with the existing private readers (adherence_util.h). Tempo is compared as microseconds per quarter
note (`TempoChange::microsFromBpm`), the metre at every `MeterChange`, the section count from `Composition::sections`,
the length as `timeMap.tickToSeconds(endTick())`.

## Technical Context

**Language/Version**: C++20 | **Primary Dependencies**: mg_core analysis (brief adherence), core score/time |
**Testing**: `ai.brief_form_check` (mg_core_tests `brief_form_check`, planted compositions) | **Constraints**: Qt-free,
deterministic, no existing output changes.

## Constitution Check

- II Qt-free deterministic core. PASS. VI Honest claims: the check reports form facts only, no quality claim. PASS.
- V Proportionate verification: one targeted test. PASS.

Post-design re-check: PASS.

## Project Structure

```text
include/midigenesis/analysis/brief_adherence.h   # BriefForm, BriefFormField, BriefFormVerdict, briefFormFromJson, checkBriefForm
src/analysis/adherence/brief_form.cpp
tests/mgl/brief_form_check.cpp, tests/mgl/CMakeLists.txt   # ai.brief_form_check
```

## Complexity Tracking

None.
