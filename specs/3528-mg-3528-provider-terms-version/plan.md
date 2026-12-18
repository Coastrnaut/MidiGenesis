# Implementation Plan: Paid-run records name the version of the provider's terms

**Branch**: `feat/mg-3526-3528` | **Date**: 2026-12-18 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/3528-mg-3528-provider-terms-version/spec.md`

## Summary

Each key in the key ring ledger (`mg.keyring_ledger/1`) may carry the provider terms that apply to it: version or date,
source, and recorded time. The terms are written only when set, so old ledgers stay byte-identical. The person records
them with `studio keys terms`. Every key ring preflight refuses with `keyring.terms_missing` when the key it would reserve
on has no terms, before anything changes. The refusal names the fix.

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, Clang)

**Primary Dependencies**: none new; mg_core Json, Result/Status

**Storage**: the key ring ledger JSON file (atomic save, unchanged mechanism)

**Testing**: CTest: `ai.multikey*` (tests/ai/multikey), a `studio keys terms` CLI case, catalog/MCP goldens and the CLI
parity map

**Target Platform**: Windows x64 (record), Linux, macOS

**Project Type**: desktop app plus CLI over a Qt-free core

**Performance Goals**: n/a (one extra lookup per preflight)

**Constraints**: Qt-free core; no key text read or stored; no network; existing ledgers byte-identical

**Scale/Scope**: at most 5 keys per ring

## Constitution Check

- I Native toolchains: no new tool or language. Pass.
- II Local-first, offline: the terms are typed in by the person; nothing is fetched. Pass.
- III Safe optional integrations: tightens the paid path (refuses earlier); no silent fallback or switch. Pass.
- V Proportionate verification: unit tests in the existing multikey suite plus one CLI case. Pass.
- VII Provenance and privacy: records provenance of the terms; key-shaped values refused; no key text. Pass.
- Qt-free core: the change lives in src/ai/keys (mg_core side); the CLI row is in src/cli/studio. Pass.

## Project Structure

### Documentation (this feature)

```text
specs/3528-mg-3528-provider-terms-version/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/keys-terms.md
├── checklists/requirements.md, checklists/terms.md
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/ai/key_ring.h       KeyTerms, RingKey::terms, validateKeyTerms, setKeyTerms, KeyRingSession::recordTerms
src/ai/keys/key_ring.cpp                JSON read/write, view, preflight check
src/cli/studio/studio_keys.cpp          `studio keys terms` row; keys list schema gains terms
tests/ai/multikey/multikey_check.cpp    new cases; existing preflight setups record terms
tests/cli/...                           keys terms CLI case (location as the existing keys tests)
docs/cli/README.md                      command index row
```

**Structure Decision**: extend the existing key ring module and its CLI; no new module.

## Complexity Tracking

None.
