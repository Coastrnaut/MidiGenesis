# Implementation Plan: Private words stay out of what is sent, also inside JSON (MG-5320)

**Branch**: `feat/mg-5320-private-words-in-json` | **Date**: 2026-12-29 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/5320-mg-5320-private-words-in-json/spec.md`

## Summary

The masking step reads a text as it is written. It learns two things about JSON: a control character's escape is a boundary and not a letter, and a `\"` is a quote mark whose backslash belongs to it. Both live in two small helpers beside the rules. No route changes. The revise panel's box runs its text through the same step before it shows it.

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, Clang)

**Primary Dependencies**: none new. The rules stay in mg_core, free of Qt; the box is Qt Widgets.

**Storage**: none. Stored fingerprints don't change.

**Testing**: CTest; core test programs and one window test, stand-ins only

**Target Platform**: Windows x64; Linux and macOS the same code

**Project Type**: desktop app and command line

**Performance Goals**: as today, one pass per rule. Each helper looks back over one run of backslashes at most; `core.redaction_long_input` holds the time limit, with a new input of 400,000 bytes of backslashes.

**Constraints**: no regular expressions, no recursion, never less masked than today (FR-005), same bytes where nothing is found (FR-006)

**Scale/Scope**: `src/ai/secret_scan.cpp`, `src/ai/consent/privacy.cpp`, `src/gui/revision_request_panel.cpp`, tests

## Constitution Check

- II, local first and offline: no new connection, no change to consent. Pass.
- V, proportionate checks: focused tests, the old-rule comparison and the areas touched. Pass.
- VII, privacy: this is a repair of it; no secret in a log, all test keys are made up. Pass.
- Offline default, no silent fallback, no resend: untouched. Pass.

Checked again after the design: no change.

## Design

1. **Helpers** in `secret_scan.h` (used by both files):
   - `escapeEndsAt(text, i)`: the bytes before `i` are a backslash and one of n, t, r, b, f, or a backslash, u and four hex digits.
   - `beforeEscapedQuote(text, from, end)`: when a quote mark stands at `end` with an odd number of backslashes before it, the place before that run of backslashes, not before `from`; else `end`. Odd, because an even number is written backslashes and a quote mark that closes the JSON text.
2. **Starts** (FR-001, FR-002): `boundaryPass` takes a form also where `escapeEndsAt` holds, and copies the bytes before it. So `C:\`, `/home`, `/data`, `~/` and the keys start there. `replaceTerm` and `replacePatterns` (names of tracks) take a word that begins there. When the word they find itself begins with n, t, r, b, f or u after an odd number of backslashes, they take the last backslash with it.
3. **Own names and MGL** (`ownName`, `mglWord`): walking back to the start of a word stops at such a place. This replaces the special case for the letter n in `mglWord`.
4. **E-mail**: the local part begins after the escape (`emails`).
5. **Ends** (FR-003): `pathTail`, the unquoted `api_key=` value and the long-run rule end at `beforeEscapedQuote`.
6. **Network paths** (FR-004): `uncPaths` replaces the whole run of backslashes, not only the last two. When only backslashes stand between the word and a quote mark, there is no share: directly after a letter or digit nothing is replaced, else `\\word` is.
7. **Quoted values** (FR-011): a pass `escapedCredentials` after `jsonCredentials` in the second stage takes the same names with `\"` in place of `"`. All four quote marks must have the same number of backslashes. A value without its closing mark goes to the end of the JSON text around it. `apiKeyFormAt` takes a quoted value in the same way.
8. **The box** (FR-008): `RevisionRequestPanel::previewText` puts `payload.bytes` with the tracks of the parent song into a request, calls `sanitizeRequest` with `qt::defaultPrivacyPolicy()` (what the provider factory uses too) and shows the text, its size and its SHA-256. `previewRevisionPayload`, the saved fingerprint and the check before a send stay as they are.

What changes for the outside: `redactText` can return other bytes than today only for a text that has a backslash.

## Project Structure

### Documentation (this feature)

```text
specs/5320-mg-5320-private-words-in-json/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md, tasks.md
├── contracts/masking.md
└── checklists/requirements.md, privacy.md
```

### Source Code (repository root)

```text
include/midigenesis/ai/secret_scan.h      two helpers
src/ai/secret_scan.cpp                    Design 2, 4, 5, 6, 7
src/ai/consent/privacy.cpp                Design 2, 3
src/gui/revision_request_panel.cpp        Design 8
tests/ai/privacy/mg5320_json_text_check.cpp          new: core.mg5320_json_text
tests/ai/privacy/mg4717_own_names_check.cpp          the grammar answer as JSON again
tests/core_standalone/redaction_parity_check.cpp     texts with escapes; the damage list in the .tsv
tests/core_standalone/redaction_long_input_check.cpp backslashes
tests/gui/test_revision_request_panel.cpp            the box
tests/gui/test_context_ai_actions.cpp                two lines through the AI action window
```

**Structure Decision**: the existing files; one new test file.

## Complexity Tracking

No violation.
