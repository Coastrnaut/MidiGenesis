# Implementation Plan: Every release tool is exercised, not only install and SBOM (MG-2954)

**Branch**: `feat/done-main-0102` | **Date**: 2027-01-02 | **Spec**: [spec.md](spec.md)

## Summary

Nothing is built. The table below is the list that FR-004 asks for: each release tool, its gate test and its planted fault.

## Technical Context

C++ checks (`mg_repo_check`) and CMake scripts on synthetic packages, offline. No new file, option, stored data or contract,
so there is no research.md, data-model.md or contracts folder. No risk area (money, keys, consent, privacy, lost work).

## Constitution Check

V (honest verification): what runs outside the gate is named as such. VII (licences): checks unchanged. Pass.

## The four tools and their tests (FR-001, FR-004)

| Tool | Test in the gate | Planted fault | Where |
|---|---|---|---|
| Qt attribution | `governance.qt_attribution` | self-test cases | `tools/repo_check/checks/qt_attribution.cpp`, `selfTest` |
| Package check, needed libraries (FR-002) | `governance.qt_attribution` (it runs `checkPackageCases`) | a program that needs `mg_gone.dll` | `tools/repo_check/checks/check_package.cpp`, `checkPackageCases` |
| Package check, start (FR-003) | `governance.r6_install_without_python`, `build.package_check_loader_status`, `backlog.cap_0270.ac05_packaged_start_smoke` | unexpected end, loader status | `tests/repo_check/drivers/` |
| SBOM | `governance.r6_install_without_python` | unknown library, SoundFont, model file, foreign licence, no package | `tests/repo_check/drivers/r6-281-install-without-python.cmake`, step 5b |
| Distribution check | `backlog.cap_0271.ac02_licence_register_primary_sources` | one defect per rule | `tests/repo_check/batches/r6-281.cmake` |

Outside the gate: `governance.sbom` and `governance.distribution` (`tests/gate_scope.cmake`, `MG_GATE_FULL_GOVERNANCE`). They
need a run by name or CI; no requirement here rests on them.

The registrations are in `tests/repo_check/batches/r6-281.cmake` (MG-856, MG-1734, MG-1738, MG-3785; 1322dba1a1 for the
loader status test).

Gate 43 (run 20270102T033636Z at e684946632, `.autonomy/evidence/MG-1807/20270102T033636Z/test-product.log`): tests 4148,
4151, 4152, 4153 and 4154 passed.

## Project Structure

`specs/2954-mg-2954-additions-mg-856-pcps/`: spec.md, plan.md, quickstart.md, tasks.md, checklists/. No source file changes.
