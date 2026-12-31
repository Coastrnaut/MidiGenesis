# Implementation Plan: Private words stay out of what is sent, also inside JSON (MG-5320)

**Branch**: `feat/mg-5320-private-words-in-json` | **Date**: 2026-12-29 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/5320-mg-5320-private-words-in-json/spec.md`

## Summary

The masking step reads a text as it is written. It learns two things about JSON: a control character's escape is a boundary and not a letter, and a `\"` is a quote mark whose backslash belongs to it. In doubt it masks more (ruling 521). Both live in small helpers beside the rules. No route changes. The revise panel's box runs its text through the same step before it shows it.

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, Clang)

**Primary Dependencies**: none new. The rules stay in mg_core, free of Qt; the box is Qt Widgets.

**Storage**: none. Stored fingerprints don't change.

**Testing**: CTest; core test programs and one window test, stand-ins only

**Target Platform**: Windows x64; Linux and macOS the same code

**Project Type**: desktop app and command line

**Performance Goals**: as today, one pass per rule. Each helper looks back over one run of backslashes at most; `core.redaction_long_input` holds the time limit, with a new input of 400,000 bytes of backslashes.

**Constraints**: no regular expressions, no recursion, nothing masked less than today but for the glued values of FR-005 (rulings 521 and 522), same bytes where nothing is found (FR-006)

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
   - `backslashesBefore(text, i)`: the place where the run of backslashes directly before `i` begins, else `i`.
   - `beforeEscapedQuote(text, from, end)`: when a quote mark stands at `end` with an odd number of backslashes before it, the place before that run of backslashes, not before `from`; else `end`. Odd, because an even number is written backslashes and a quote mark that closes the JSON text.
2. **Starts** (FR-001, FR-002): `boundaryPass` takes a form also where `escapeEndsAt` holds, and copies the bytes before it. So `C:\`, `/home`, `/data`, `~/` and the keys start there. `replaceTerm` and `replacePatterns` (names of tracks) take a word that begins there. `homeBoundary` also takes a backslash and every control character. One rule for all of them: when the value found begins with a small n, t, r, b, f, u or with `/` and backslashes stand directly before it, the replacement begins at `backslashesBefore`: the whole run, whether odd or even, so JSON inside JSON can be read too. Only `replacePatterns` and the listed secrets, which run before the rules for paths and personal words, leave the backslashes and write `n` before the replacement (`escapedStart`), and only when a name is taken out, not when it is put back into an answer. The same rule in the passes of their own, `fileUrls` and `bearer`. `\u000A` counts like `\u000a`.
3. **Own names and MGL** (`ownName`, `mglWord`): walking back to the start of a word stops at such a place. This replaces the special case for the letter n in `mglWord`.
4. **E-mail** (`emails`): the local part is found as today, with the letter of the escape. When backslashes stand directly before it and it begins with a small n, t, r, b, f or u, `n[email]` is written in place of the address, else `[email]`. The backslashes stay.
5. **Ends** (FR-003): `pathTail`, the unquoted `api_key=` value and the long-run rule end at `beforeEscapedQuote`.
6. **Network paths** (FR-004): `uncPaths` replaces the whole run of backslashes, not only the last two. When only backslashes stand between the word and a quote mark, there is no share: `\\word` is replaced and the backslashes before the quote mark stay. Nothing is left alone because of its look. The grammar's own texts: `redactPatterns` takes a closed list of texts from its caller; `privacy.cpp` builds it once from `mgl::grammarTerminals()`: each pattern and each example, written with the JSON writer (so with its quote marks), kept only if the network path rule finds something in it (today two, both of the terminal "String"). A place inside a whole occurrence of one of them is skipped. `secret_scan.cpp` knows nothing of MGL.
7. **Quoted values** (FR-011): a pass `escapedCredentials` after `jsonCredentials` in the first stage takes the same names with `\"` in place of `"`. The quote mark after the name and both of the value must have the same number of backslashes; the one before the name can have more. A value without its closing mark goes to the end of the JSON text around it. `apiKeyFormAt` takes a quoted value in the same way, in both stages. (First stage, because the path passes between the two would take a break inside such a field for a server name.)
   So that nothing masked today goes out (FR-005): the pass for server names runs before the one for `file://` addresses (`\\server\file://x`); a track name and a listed secret leave the backslashes before them (Design 2), so a server or user name there is still found; a third-party key directly behind an escape is taken in the second stage only, when an address or a path joined to it is gone; a drive letter behind `/` (`/a/C:\\Users\\b`) isn't kept for the drive pass, so the path goes as a whole; `api_key=` with only an escape behind it takes the escape as its value, as today.
   Blanks inside a form (FR-002): `escapedCredentials` in the first stage, `apiKeyFormAt` and `jsonCredentials` in both, and `bearer` in the second (in the first it would cut a network path that follows), also pass one or more backslashes with n, t, r or f, or with u and 0009 to 000d (all control characters that count as a blank in plain text).
8. **Answers sent back** (FR-007): no change in `PrivacyFilteredProvider::send`; Design 2 masks the name that it put back.
9. **The box** (FR-008): `RevisionRequestPanel::previewText` puts `payload.bytes` with the tracks of the parent song into a request, calls `sanitizeRequest` with `qt::defaultPrivacyPolicy()` (what the provider factory uses too) and shows the text, its size and its SHA-256. `previewRevisionPayload`, the saved fingerprint and the check before a send stay as they are.

What changes for the outside: `redactText` can return other bytes than today only for a text that has a backslash, or a control character directly before a path.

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
src/ai/consent/privacy.cpp                Design 2, 3, the list of 6
src/gui/revision_request_panel.cpp        Design 9
tests/ai/privacy/mg5320_json_text_check.cpp          new: core.mg5320_json_text (with the answer sent back)
tests/ai/privacy/mg4717_own_names_check.cpp          the grammar answer as JSON again
tests/core_standalone/redaction_parity_check.cpp     texts with escapes; the damage list in the .tsv
tests/core_standalone/redaction_long_input_check.cpp backslashes
tests/gui/test_revision_request_panel.cpp            the box
tests/gui/test_ai_connection_e2e.cpp                 two lines through the AI action window
```

**Structure Decision**: the existing files; one new test file.

## Complexity Tracking

No violation.
