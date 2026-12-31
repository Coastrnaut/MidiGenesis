# Implementation Plan: Consent entry-point register and preselection guard (MG-1320)

**Branch**: `feat/spec-ahead-1` (spec ahead; a build agent implements later) | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

Add one versioned register, `tests/resources/privacy/consent-entry-points.json` (schema `mg.consent.entry_points/1`),
that lists every consent entry point found in the code today: the network consent dialog (src/gui/consentdialog.cpp)
at its five opening places (src/gui/mainwindow.cpp:499 and :1775, src/gui/provider_studio.cpp:889,
src/gui/composer_session.cpp:264, src/gui/ai_connection.cpp:356, src/gui/studio_shell.cpp:322), the Connect Claude
dialog (src/gui/connect_claude_dialog.cpp, opened from src/gui/ai_connection.cpp:238, consent recorded through
src/ai/provider/claude_connect.cpp:563 and src/qt/claude_connect_service.cpp:148), the Claude Code (subscription) consent
box (src/gui/cli_send_preview.cpp:176-188, recorded by src/qt/cli_studio_route.cpp:247 in the route's own state), `studio consent record
--i-agree` (src/cli/studio/studio_provider.cpp:600) and `factory consent --plan-sha256`
(src/cli/factory_batch_cli.cpp:252, src/ai/factory/factory_run.cpp:365). A Qt-free check program,
`consent_entry_points_check`, loads the register, validates every entry (default action is the decline, initial focus never on allow, decline no less
prominent than allow, wording and text version against the compiled constants of
include/midigenesis/workspace/consent_store.h, review states), scans src/ for consent call markers so an unregistered
or stale entry point fails, and runs planted copies (one entry point with a preselected allow, and one per other defect
class) made in memory. Product code is unchanged (FR-011). The independent human review is operator-run; every entry is
committed `pending`.

## Technical Context

**Language/Version**: C++20 (MSVC primary; GCC/Clang dev builds)
**Primary Dependencies**: mg_core only (`midigenesis/core/json.h` for the register, `midigenesis/workspace/consent_store.h`
for `kConsentTextVersion` = 1 and `kLocalConsentTextVersion` = 2); no Qt, no network
**Storage**: one committed JSON register in tests/resources/privacy/; planted variants are built in memory by the check
**Testing**: new program `consent_entry_points_check` (tests/core_standalone/), registered in tests/privacy_provider.cmake
with the repository root as argument: `backlog.cap_0034.ac01_enumerate_consent_flows` (register complete, call-site scan,
listing mode), `backlog.cap_0034.ac02_plant_preselected_consent` (planted preselected entry point plus order, prominence,
wording, CLI flag, damaged register), `backlog.cap_0034.ac03_independent_review_recorded` (review states); existing
`test_consent_dialog` (tests/gui/test_consent_dialog.cpp) and `core.online_offer_consent_declined` unchanged
**Target Platform**: Windows x64 of record; Linux/macOS dev builds (the scan uses std::filesystem, '/' paths in output)
**Project Type**: desktop app with a Qt-free core, CLI and MCP
**Performance Goals**: the scan of src/ finishes within the 300 s test timeout (it reads about 2,000 files once)
**Constraints**: zero outbound connections; the register holds no credentials, prompts, names, e-mail or personal paths;
no product build or runtime reads the register (it lives under tests/)
**Scale/Scope**: about 300 lines in one test program, one register of 9 entry points, three test rows

## Constitution Check

- I/II Qt-free, offline: the check links mg_core only and reads local files. PASS
- III Safe optional integrations: nothing is sent; no consent behaviour changes. PASS
- V Proportionate verification: one focused program, planted defects for every rule, existing consent tests as regression. PASS
- VII Privacy: roles instead of names; no secrets or paths in the register. PASS
- Studio 2.0 human control: consent stays affirmative; the guard prevents a preselected allow. PASS

Post-design re-check: PASS (no new dependency, no product change, no golden rewritten).

## Project Structure

### Documentation (this feature)

```text
specs/1320-mg-1320-privacy-provider-consent-store-and-dialog-operator-guard/
├── spec.md  plan.md  research.md  data-model.md  quickstart.md  tasks.md
├── contracts/consent-entry-points.md
└── checklists/requirements.md, checklists/consent-guard.md
```

### Source Code (repository root)

```text
tests/resources/privacy/consent-entry-points.json      # the register, schema mg.consent.entry_points/1
tests/core_standalone/consent_entry_points_check.cpp   # validate, scan, plant, list (modes ac01|ac02|ac03|list)
tests/privacy_provider.cmake                           # three backlog.cap_0034.* rows
tests/governance/gate_core_step/core-step-dropped-tests.tsv  # rows only if the core filter drops the new tests
```

Shared with: tests/privacy_provider.cmake is appended to by sibling privacy/provider features (MG-1321, MG-1349 and
others); each adds its own block, no shared function or test name.

**Structure Decision**: a test-side register and check; no product code. Interface index unchanged (no CLI, MCP or
schema literal in src/). Test honesty: the rows use the existing mg_core_tests runner with PASS_REGULAR_EXPRESSION, so no
new driver program and no honesty-reasons entry is needed; T-polish verifies it with `mg_repo_check test-honesty`.

## Splits

- GUI split (studio window slot, new id needed): a Qt test that walks the real ConsentDialog and ConnectClaudeDialog
  keyboard and pointer flows (Enter, Escape, Tab order, close, click) and compares them with the register entries, in
  tests/gui/test_consent_dialog.cpp.

## Operator part (never an agent)

The independent human review of each entry point and the change of its review state to `reviewed`.

## Complexity Tracking

None.

## Results

The test regex of tasks.md in gate 22 on b40115a3d4 (test-product.log of 20261230T111809Z, sha256 67e8e96f51), all passed:

| Test | No. | Time (s) |
|---|---|---|
| backlog.cap_0034.ac01_enumerate_consent_flows | 6219 | 0.41 |
| backlog.cap_0034.ac02_plant_preselected_consent | 6220 | 1.01 |
| backlog.cap_0034.ac03_independent_review_recorded | 6221 | 0.54 |
| core.online_offer_consent_declined | 6123 | 0.03 |
| governance.interface_index | 872 | 1.16 |
| governance.r6_test_honesty | 4573 | 3.45 |
| test_mg1320_consent_windows (the real windows, FR-014) | 1897 | 0.96 |
