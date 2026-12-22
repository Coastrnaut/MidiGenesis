# Implementation Plan: Consent records the rights confirmation for imported material (MG-2530)

**Branch**: `feat/r7-g003-privacy` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

The MG-896 shared consent store (`mg.consent.store/1`) records provider grants with destination, provider, model and
an optional consent text version. A grant never says the person confirmed rights for imported material, and the MG-486
gate sends imported material under a plain grant. This part adds an optional `rights` statement to a provider grant
(`send-rights-v1`, the MG-3449 statement), a Qt-free rule `consentCoversMaterial`, the imported origin and rights
confirmation on the studio window's consent request, and makes the gate refuse imported material without a confirmed
grant (`consent.rights_required`, 0 requests).

## Technical Context

**Language/Version**: C++20 (MSVC), Qt 6 for the window facade and its test only
**Primary Dependencies**: mg_core (`workspace/consent_store`), mg_qtsupport (`qt/consent`)
**Storage**: the per-user consent store file (optional field `rights` in a provider grant)
**Testing**: CTest; core check `backlog.r8_257.ac01` (mg_core_tests program `mg2530_consent_rights_check`), Qt test
function in `tests/qt/test_consent_gate.cpp` (loopback fake counting requests)
**Target Platform**: Windows x64 (Linux/macOS dev platforms build the same sources)
**Project Type**: desktop application with a Qt-free core
**Performance Goals**: n/a
**Constraints**: mg_core Qt-free and network-free; zero outbound connections; store byte identity without `rights`
**Scale/Scope**: one optional field, one rule, two request fields, one gate branch, two tests

## Constitution Check

- II Local-first, Qt-free core: the field and the rule live in mg_core (no Qt, no network). PASS
- VII Privacy: the record holds a statement id only (no notes, prompt text, paths or credentials). PASS
- Offline default, consent before contact, no silent fallback: an imported request without a confirmed grant is refused
  before any send; nothing switches. PASS
- V Honest verification: a planted reverted rule must fail the check. PASS
- Goldens: none change; a store file without `rights` is byte-identical (asserted). PASS

## Project Structure

```text
include/midigenesis/workspace/consent_store.h   # ConsentGrant::rights, kConsentRightsStatement, consentCoversMaterial
src/workspace/consent_store.cpp                 # write/read "rights", recordProvider(rights)
include/midigenesis/qt/consent.h                # ConsentRequest::importedOrigin, rightsConfirmed
src/qt/consent.cpp                              # session rights, grant/grantFor, gate refusal code
tests/core_standalone/mg2530_consent_rights_check.cpp   # backlog.r8_257.ac01 (+ planted reverted rule)
tests/qt/test_consent_gate.cpp                  # importedMaterialNeedsRightsConfirmedGrant (0 requests)
tests/privacy_provider.cmake, tests/governance/gate_core_step/core-step-dropped-tests.tsv (if dropped)
```

## Complexity Tracking

None.

## Results

- Built mg_core_tests and mg_qt_tests (Release, agent Ninja). Targeted run after `git merge main` (19/19 passed):
  backlog.r8_257.ac01, test_consent_gate (new slot importedMaterialNeedsRightsConfirmedGrant), test_consent,
  test_send_rights, core.send_rights, governance.interface_index (986 rows, 0 defects), governance.r6_test_honesty,
  governance.gate_core_step_dropped_list.
- Planted fault caught: the MG-486 rule (every grant covers imported material) fails ruleChecks.
- Goldens: none changed; a plain grant's consent file is byte-identical to the pre-change file (checked).
- Split proposed: AC-2..AC-4 and the consent-dialog confirmation control (GUI with ia-catalogue entries).
