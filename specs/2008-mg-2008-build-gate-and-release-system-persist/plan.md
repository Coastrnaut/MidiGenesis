# Implementation Plan: File names in an evidence manifest have forward slashes (MG-2008)

**Branch**: `feat/small-4-0102` | **Date**: 2027-01-02 | **Spec**: [spec.md](spec.md)

## Summary

One conversion (`pathToUtf8`, `tools/evidence/files.cpp`) writes every name. Nothing tested it on a manifest; this feature does.

## Technical Context

Qt-free C++ test program on `mg_evidence_lib`. No product change, no stored data, no risk area: no research.md, data-model.md or contracts.

## Constitution Check

V (honest verification): not built or run yet; the log of the first green run is named when it exists. Others untouched. Pass.

## What proves each requirement

| Requirement | Test | Where |
|---|---|---|
| FR-001, FR-003 | `evidence.manifest_forward_slashes` | `runall::outputsOf` on a folder given with `make_preferred` |
| FR-002, FR-003 | same | `bundleWrite`, then `bundle-manifest.json` read from disk |
| SC-002 | same | two planted manifests in memory |

Not covered: the release manifest (`releaseOutputs`, same conversion); experiment scripts in Python.

## Project Structure

`tests/evidence/manifest_keys/test_manifest_keys.cpp`, registered in `tests/evidence/CMakeLists.txt`, joined to the gate in `tests/gate_scope.cmake`.
