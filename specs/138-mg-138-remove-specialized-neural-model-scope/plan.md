# Implementation Plan: MG-138 Remove specialized neural model scope

**Branch**: `main` (spec dir `138-mg-138-remove-specialized-neural-model-scope`) | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

Delete the specialized neural-model surface (five manifest candidates, `AdapterSpec`/`neuralAdapters()`/
`NeuralAdapter`, the Model Manager adapter table, the MG-069 tokenizer API) while keeping the generic
`WorkerHost`, `checkManifest`, the extension SDK and the local Qwen/LLM gating. Legacy `neural:*`
engine requests route to their deterministic fallback with reason "legacy neural engine removed"
(typed `router.no_fallback` error otherwise). Removed entries move verbatim to
`docs/archive/round1-neural-candidates.json`; `docs/research/model-candidates.md` moves to the archive.
A stdlib active-scope checker (`scripts/scope_check.py`, CTest `governance.active_scope`) fails on any
removed name in active paths, with a justified allowlist (historical real-gate labels in `scripts/ledger.py`).

## Technical Context

**Language/Version**: C++20 / MSVC 19.51 (core + Qt service + GUI); Python 3.12 stdlib for the policy check

**Primary Dependencies**: Qt 6.11.1 (service/GUI only); none added

**Storage**: JSON manifests (`models/manifests/`), archive JSON (`docs/archive/`)

**Testing**: QtTest (`test_ai`, `test_worker_host`, `test_studio`), Python unittest (`governance.active_scope`), MG-137 baseline check

**Target Platform**: Windows 11 x64

**Project Type**: library + CLI + desktop app

**Performance Goals**: n/a (removal); policy check < 5 s

**Constraints**: mg_core stays Qt-free; historical records/evidence untouched; generic worker isolation retained

**Scale/Scope**: ~10 source files, 4 tests, 6 docs

## Constitution Check

| Principle | Gate | Status |
|---|---|---|
| II Offline core | removal only; router still deterministic | PASS |
| III Safe optional integrations | fewer integrations; remaining LLM gating unchanged | PASS |
| V Test-first | new legacy-routing, model-manager and scope tests fail before the change | PASS (planned) |
| VI Honest results | historical passes unchanged; docs state supersession | PASS |
| VII Provenance | archive keeps the removed review entries | PASS |

Post-design re-check: PASS.

## Project Structure

```text
include/midigenesis/ai/ai.h, src/ai/ai.cpp            # remove tokenizer; legacy neural routing reason
include/midigenesis/qt/worker.h, src/qt/worker.cpp    # remove AdapterSpec/neuralAdapters/NeuralAdapter
src/gui/panels.{h,cpp}                                # Model Manager lists manifest entries, no adapters
models/manifests/candidates.json                      # Qwen local entry only
docs/archive/round1-neural-candidates.json            # removed entries (historical)
docs/archive/model-candidates.md                      # moved research note
docs/guides/engines.md, docs/licenses/{dependencies.json,review-register.md}
scripts/scope_check.py, tests/scripts/test_scope_check.py, tests/CMakeLists.txt
tests/unit/test_ai.cpp, tests/qt/test_worker_host.cpp, tests/gui/test_studio.cpp
```

**Structure Decision**: edits within existing modules; no new projects.

## Complexity Tracking

No violations.
