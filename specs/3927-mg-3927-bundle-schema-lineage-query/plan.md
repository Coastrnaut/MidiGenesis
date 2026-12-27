# Implementation Plan: The evidence bundle schema's lineage query shape names its real fields (MG-3927)

**Branch**: `feat/reproduce-and-studio-effort` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

The `lineage_query` definition in evidence-bundle.schema.json gets `required` [id, complete, missing, chain],
`additionalProperties: false` and the four property types. A new check runs the six commands on the lineage fixture
run and counts the shapes each result matches with a small checker.

## Technical Context

**Language/Version**: JSON (the record schema), C++20 test (mg_core_tests program, Qt-free).
**Testing**: `evidence.bundle_schema_shapes` (mg_core_tests bundle_schema_shapes with the `_mg_hb_args` binaries), on the
committed fixture tests/r6/paper/lineage/fixtures copied to a temporary folder (lin::makeRun).
**Constraints**: no repository validator supports `oneOf`, so the test carries a checker for exactly the keywords this
schema uses and fails on any other keyword.

## Constitution Check

- Evidence integrity: the schema stops accepting unrelated objects. PASS
- C++ tooling, no new Python. PASS

## Files

| File | Change |
|------|--------|
| tools/evidence/record-schemas.json | lineage_query: required, additionalProperties false, property types |
| tests/evidence/bundle_schema_shapes/bundle_schema_shapes.cpp | new check BSS-000..030 |
| tests/r6/experiments.cmake | program and test `evidence.bundle_schema_shapes` |

## Project Structure

plan.md, research.md, data-model.md, contracts/lineage-query-shape.md, quickstart.md, tasks.md.
