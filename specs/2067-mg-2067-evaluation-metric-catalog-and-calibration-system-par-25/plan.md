# Implementation Plan: The metric catalogue names the melody it measures (MG-2067)

**Branch**: `feat/small-4-0102` | **Date**: 2027-01-02 | **Spec**: [spec.md](spec.md)

## Summary

Six scopes (five `development.*`, `expressive.velocity_contour_correlation`) and one formula (`form.phrase_length_entropy`)
named the old source. They get the words of the interval metrics. The metrics use `melodyLineOf`, which is the MG-617 line.

## Technical Context

Text in Qt-free C++ core, the generated files that print it, and a test. No values, stored data or risk area: no research.md,
data-model.md or contracts.

## Constitution Check

V (honest verification): not built or run yet. The generated files were changed by the same replacement of words, not by the
generator; the drift tests below decide whether they are equal. Pass.

## What proves each requirement

| Requirement | Test | Where |
|---|---|---|
| FR-001 to FR-003, SC-002 | `docs.metric_scope_text` | `metricScope` in `tests/docs/reference_statements/reference_statements_check.cpp` |
| Scenario 3 | same | `analysis::melodyNotes` on a song with two leads and a pad |
| FR-004 | existing drift tests of the catalogue, the export and the cards | `docs/metrics/metric-registry.json`, `tests/resources/generated/` |

Not covered: whether each short scope is clear to a reader without the full entry.

## Project Structure

Changed: `src/analysis/metric_development.cpp`, `metric_expressive.cpp`, `metric_form.cpp`, the files named above. New: the check
program, which also holds the modes of MG-2343, MG-4013 and MG-4446; registered in `tests/mgl/CMakeLists.txt`.
