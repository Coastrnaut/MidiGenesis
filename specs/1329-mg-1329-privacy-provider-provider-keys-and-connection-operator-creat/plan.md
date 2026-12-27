# Implementation Plan: MG-1329 Key-ring connect held to the pinned model, and one counted, holdout-safe secret sweep

**Branch**: `feat/spec-ahead-3` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

Three parts, each on code that exists today:

1. **Served model held to the pin (AC-1, second half)**. `mg::ai::RecordingProvider::send` (src/ai/consent/audit.cpp:282)
   already refuses a *request* for another model under a pin (MG-657, `connect.pinned_unavailable`) and records
   `pin_held` false when the *served* model differs (audit.cpp:357-360), but it still returns that reply. It now turns a
   reply whose `StructuredResponse::model` (include/midigenesis/ai/provider.h:164) differs from the pin, or is empty, into
   a refusal, `connect.served_model_mismatch` or, without a named model, `connect.served_model_not_reported`
   (FailureKind::PolicyRefused, not retryable), clears the reply's text, tool
   calls and content blocks, keeps the served id in the record, and sets a session stop so every later send under that
   audit is refused before the provider sees it. Only a new connect (a new audit selection) or a pin change clears it.
2. **Connect from the key ring without the key file (AC-1, first half)**. Today the studio loads the plain-text key file
   at start whenever `ProviderSettings::keyFilePath` is set (src/gui/panels.cpp:825, `qt::loadKeyFile`,
   src/qt/keyfile.cpp:10), and key-ring keys reach the Claude adapter only through
   `makeKeyRingCredentialSource` (src/qt/key_ring_vault.cpp:60). A new stored setting `keyRingLabel` (empty by default;
   missing in old settings = empty = the old route) chooses the ring. A Qt-free decision `connectKeyPlan` in
   include/midigenesis/ai/keyfile.h says which source a connect uses and whether the key file may be read (never when a
   label is chosen; a label with no key is refused `connect.ring_key_missing`, no fallback). A service function
   `mg::qt::connectCredentialSource` (src/qt/key_ring_vault.cpp) applies it, taking the key-file loader as an argument so
   a test can count its calls. The window's start-up load in src/gui/panels.cpp is the studio-window split MG-1329-gui.
3. **Final secret sweep (AC-3, AC-4)**: a new command `mg_evidence secret-sweep --repo <repo> --rev <rev> [--json]` in
   tools/evidence/hash_commands.cpp, built on the existing holdout-safe `lane-files` listing (git objects of one commit,
   holdout folder excludes in the pathspec, kHoldoutFolders hash_commands.cpp:50) with `--sha256`. It also drops every
   listed path containing "holdout" in any letter case before any blob is read, reads each blob through
   `git cat-file blob` (raw bytes, never the working tree, so no folder is entered and no link followed), scans every
   blob byte for byte with the hygiene rules of tests/cmake/repo_hygiene_test.cmake (the `sk-ant-` key shape, FAKE /
   not-real exemption, tracked key-file names), and reports listed, scanned and skipped counts.

AC-2 adds no code: the test name `backlog.cap_0043.ac02_apply_real_provider_studio_cli` runs the existing
studio_critique_local_ws_check (tests/cli/studio/critique/critique_local_ws_check.cpp, MG-1459) against the released
midigenesis_ws host and a planted loopback stand-in.

**Surface correction (plan step, fixing a clarify gap)**: the studio CLI refuses Claude by design
(`studio.provider.unavailable_in_cli`, src/cli/studio/studio_provider.cpp:320), so the key-ring connect cannot be a studio
CLI surface. The surfaces are the connect core, the provider chain of the Qt support library (every Claude send passes
the RecordingProvider) and, as the split MG-1329-gui, the window. The clarification is amended to say so.

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets), Qt 6 only in src/qt and src/gui
**Primary Dependencies**: mg_core (Qt-free), mg_qtsupport, mg_evidence tool, git through the evidence process helper (proc.h)
**Storage**: ProviderSettings (QSettings, one new key `keyRingLabel`); audit records unchanged in shape
**Testing**: CTest; mg_core_tests, mg_qt_tests, `cmake -P` scripts over planted git repositories
**Target Platform**: Windows x64 (runs of record), Linux and macOS dev
**Project Type**: desktop application plus CLI tools
**Performance Goals**: the sweep reads each blob once; about 16k tracked files in well under a minute
**Constraints**: no key text in any record; zero outbound connections in tests; mg_core never links Qt
**Scale/Scope**: about 5-6 h in total; split below

## Constitution Check

- Qt-free core: the served-model refusal and `connectKeyPlan` are in mg_core (src/ai); the Qt part only applies the plan. PASS
- Offline default, consent first, no silent fallback or switch: a mismatch stops the session; a missing ring key never
  falls back to the key file or another label. PASS
- Mocks never count as real models; no provider calls or spend in tests (scripted mock provider, planted vault, planted
  git repositories). PASS
- Stored projects and songs replay unchanged: no audit field added; a run without a pin is untouched; old settings have
  no `keyRingLabel` and take the old route. PASS
- No metric registry rows and nothing the CHART reads. PASS
- Holdout: the sweep never lists, reads or hashes a holdout path; tests plant their own folder in scratch repositories. PASS
- C++/CMake tooling only (no new Python). PASS

## Project Structure

### Documentation (this feature)

```text
specs/1329-mg-1329-privacy-provider-provider-keys-and-connection-operator-creat/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/served-model-pin.md, contracts/key-ring-connect.md, contracts/secret-sweep.md
└── tasks.md (speckit-tasks)
```

### Source Code (repository root)

```text
include/midigenesis/ai/keyfile.h          connectKeyPlan, KeySource::KeyRing ("key-ring")
src/ai/keys/keyfile.cpp                   connectKeyPlan
src/ai/consent/audit.cpp                  RecordingProvider::send: served-model refusal and session stop
include/midigenesis/ai/audit.h            the stop flag on the session audit (not serialised)
include/midigenesis/qt/providersettings.h ProviderSettings::keyRingLabel
src/qt/providersettings.cpp               load/save keyRingLabel (missing = empty)
include/midigenesis/qt/key_ring_vault.h, src/qt/key_ring_vault.cpp   connectCredentialSource
tools/evidence/hash_commands.cpp          `secret-sweep`
tests/core/CMakeLists.txt + core_standalone/r6_pin_model_check.cpp   served-model cases
tests/qt/cap_0043_key_ring_connect_check.cpp (new, mg_add_backlog_qtest)   AC-1
tests/evidence/CMakeLists.txt + tests/evidence/secret_sweep/secret_sweep.cmake (new)   AC-3, AC-4
tests/cli/studio/critique/critique.cmake   AC-2 alias test
src/gui/panels.cpp                        MG-1329-gui only
```

**Structure Decision**: extend the existing modules in place; one new test program and one new cmake script.

## Splits

- **MG-1329** (about 3 h): AC-1 (served-model refusal, connectKeyPlan, connectCredentialSource, setting) and AC-2 (test name).
- **MG-1329a** (about 2.5 h): AC-3 and AC-4, `mg_evidence secret-sweep`.
- **MG-1329-gui** (studio-window split, about 1 h): panels.cpp start-up skips `reloadKeyFile` when a ring label is set,
  and the AI settings page offers the label.

## Complexity Tracking

No constitution violations.
