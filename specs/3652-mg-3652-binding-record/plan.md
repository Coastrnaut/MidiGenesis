# Implementation Plan: Binding record mg.binding/1 (MG-3652)

**Branch**: `feat/mg-3657-factory-post` | **Date**: 2026-12-17 | **Spec**: [spec.md](spec.md)

## Summary

Python writes, C++ checks (safety review A3). accept.py gains `--out` and the record options and writes verdict.json and
binding.json through temporary names, binding last. The Qt-free orchestration module gains `checkBinding`, used by the new
`factory binding-check` command and by the post-step's `--binding`.

## Technical Context

C++20 mg_core (core/json, core/project sha256); Python 3 standard library in scripts/experiments/review (thin, no new
file); CTest. Offline. No provider calls.

## Constitution Check

I Qt-free PASS; II offline PASS; III record logic in C++, Python only writes PASS (CLAUDE.md Python rule); V/VI planted
tests PASS; VII hashes of every input, credit none by default PASS.

## Project Structure

```text
scripts/experiments/review/accept.py               # --out, --coverage, --trace, --build-id, --credit-label, --drop-sha
scripts/experiments/review/tests/accept_test.py    # --out case
include/midigenesis/orchestration/factory_post.h   # BindingCheck, checkBinding
src/orchestration/factory_post.cpp                 # checkBinding; post-step --binding uses it
src/cli/factory_post_cli.cpp                       # factory binding-check
tests/cli/factory_binding.cmake                    # planted refusals
docs/cli/README.md
```
