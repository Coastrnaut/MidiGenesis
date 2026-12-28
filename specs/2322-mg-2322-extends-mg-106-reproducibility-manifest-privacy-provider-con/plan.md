# Implementation Plan: Declared, assumed and observed model support in the reproducibility record (MG-2322)

**Branch**: `feat/spec-ahead-1` (spec ahead; a build agent implements later) | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

A new Qt-free unit `ai::modelSupportRecord` (include/midigenesis/ai/model_support.h, src/ai/provider/model_support.cpp)
takes the provider kind and name, the model id, the adapter's `ProviderCapabilities` (the kind-level values of
src/ai/provider/provider.cpp: `localCompatibleCapabilities`, `claudeCapabilities`, `offlineCapabilities`), the model's
`CapabilityHints` (`hintsFromMetadata(ModelMetadata)`, include/midigenesis/ai/capability_fingerprint.h) and a list of
observations, and gives each capability a value and a basis (declared from hints, assumed from the adapter values,
observed from real completed calls, conflict, unknown). Two adapters build observations: from `ai::AuditRecord`
(include/midigenesis/ai/audit.h: `mock`, `tools`, `stopReason`, `schemaHash`, `responseHash`, `model`,
`requestedModel`, `modelReported`) and from `ws::ProviderAuditRecord` (include/midigenesis/workspace/store.h: `mock`,
`tools`, `stopReason`, `schemaHash`, `outcome`, `model`).

The record is written in two places. (1) The session audit JSON (`auditToJson` in src/ai/consent/audit.cpp, next to
`capability_fingerprints`) gains `model_support`, computed from `SessionAudit::capabilityHints`, the declared
`capabilities` of the audit and its records; the fingerprint code is untouched. (2) `exporter::RecordedPlan`
(include/midigenesis/export/package.h) gains `std::optional<Json> support`; `ws::recordedPlanOf`
(src/workspace/lineage_check.cpp:163) fills it from the audit row named by `planOrigin->auditId` and the earlier
completed rows of the same session and model (`providerAudit(seq)`, `providerAuditForSession(label)` on the service's
store reader), with the adapter values of the row's provider kind and no hints (none are stored per row);
`addSeedAndPlanRecords` (src/export/package.cpp:870) writes `modelRequest.support` only when it is set, so every other
manifest keeps its bytes.

For AC-2 no product code changes: a new cmake -P test runs the real `midigenesis export` and `midigenesis reproduce`
on a fresh bundle and on changed copies and asserts each exit code (src/cli/main.cpp `cmdReproduce`: 3 unreadable,
4 parse or `bundle.changed`, 5 not reproduced or nondeterministic, 0 identical), and docs/cli/README.md names the two
reproduction levels and points to the manual repro job (.github/workflows/windows-ci.yml "Build Release in both folders",
cmake/repro_manifest.cmake, MG-1012/MG-3064).

## Technical Context

**Language/Version**: C++20 (MSVC primary; GCC/Clang dev builds)
**Primary Dependencies**: mg_core ai (provider.h, capability_fingerprint.h, model_parameters.h, audit.h), workspace
(store.h, lineage_check.cpp), export (package.h/.cpp); CLI `midigenesis` (src/cli/main.cpp) unchanged
**Storage**: none new (no migration; the workspace audit rows already hold every observed field)
**Testing**: new program `model_support_check` (tests/core_standalone/) as `backlog.r8_049.ac01` in
tests/privacy_provider.cmake; new script tests/cli/reproduce_answers.cmake as `backlog.r8_049.ac02` in
tests/cli/CMakeLists.txt (uses `midigenesis` only); existing `cli.reproduce`, `ai.capability_fingerprint`,
`backlog.r8_362.*` (MG-3832 manifest entries) unchanged and passing
**Target Platform**: Windows x64 of record; Linux/macOS dev builds
**Project Type**: desktop app with a Qt-free core, CLI and MCP
**Performance Goals**: building a record is linear in the session's audit rows (at most `kMaxAuditRecords` per session)
**Constraints**: mg_core Qt-free and network-free; no credential read (the record never touches the key ring or the
credential store); no prompt, answer, host, header, path or e-mail in the record; mocks never observed; old manifests
and audits byte-identical where nothing applies; capability fingerprint unchanged (still `mg.capfp/1`)
**Scale/Scope**: about 200 lines in model_support.cpp, 20 in audit.cpp, 30 in lineage_check.cpp, 5 in package.cpp, one
test program, one cmake script, one docs section

## Constitution Check

- I/II Qt-free, offline core: all new code in mg_core; no network. PASS
- III Safe optional integrations: the record is read-only, sends nothing, switches nothing; mocks never count as real
  models (FR-004). PASS
- V Proportionate verification: one focused program, one CLI script, existing tests as regression. PASS
- VII Privacy: capability values, counts and model ids only; credentials never read. PASS
- Golden and record rule: MG-106-era manifests unchanged unless an audit-linked plan exists; no fixture hash rewritten. PASS

Post-design re-check: PASS (no new dependency, no migration, no fingerprint change).

## Project Structure

### Documentation (this feature)

```text
specs/2322-mg-2322-extends-mg-106-reproducibility-manifest-privacy-provider-con/
├── spec.md  plan.md  research.md  data-model.md  quickstart.md  tasks.md
├── contracts/model-support-record.md
└── checklists/requirements.md, checklists/model-support.md
```

### Source Code (repository root)

```text
include/midigenesis/ai/model_support.h         # ModelSupportFact, ModelSupportRecord, SupportObservation, modelSupportRecord(),
                                               # observationsFrom(AuditRecord...), modelSupportToJson(), kModelSupportSchema
src/ai/provider/model_support.cpp              # basis rules (research R1-R4)
src/ai/consent/audit.cpp                       # auditToJson: "model_support" beside "capability_fingerprints"
include/midigenesis/export/package.h           # RecordedPlan::support (std::optional<Json>)
src/export/package.cpp                         # addSeedAndPlanRecords: modelRequest.support when set
src/workspace/lineage_check.cpp                # recordedPlanOf fills support from the audit rows
tests/core_standalone/model_support_check.cpp  # backlog.r8_049.ac01
tests/privacy_provider.cmake                   # registers ac01
tests/cli/reproduce_answers.cmake              # backlog.r8_049.ac02
tests/cli/CMakeLists.txt                       # registers ac02 (FIXTURES_REQUIRED cli_bundle)
docs/cli/README.md                             # reproduce section: song level vs binary level
tests/resources/generated/reference/interfaces/interface-index.json   # regenerated (schema literal mg.model_support/1)
```

**Structure Decision**: one small mg_core unit beside the capability fingerprint; the manifest and audit gain one
optional member each.

## Splits

- GUI split: show the support record in the provider panel and the export dialog (src/gui, studio window slot); needs a
  new id.

## Results

Gate 4c (0851a01dcd, .autonomy/evidence/MG-1807/20261225T034316Z/test-product.log, Windows Release): backlog.r8_049.ac01,
backlog.r8_049.ac02, cli.export, cli.reproduce, ai.capability_fingerprint, governance.interface_index and
governance.r6_test_honesty Passed. In gate 5 (run 20261225T090138Z) backlog.r8_049.ac01,
backlog.r8_049.ac02 and governance.interface_index Passed again.

## Complexity Tracking

None.
