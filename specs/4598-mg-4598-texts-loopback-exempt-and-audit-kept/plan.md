# Implementation Plan: The texts say loopback sends are exempt and audits are kept

**Branch**: `spec/t1-privacy-b` | **Date**: 2026-12-24 | **Spec**: [spec.md](spec.md)

## Summary

Text only. Three guide lines on loopback consent and three on the project audit table change now. The header tooltip sentence
changes only after the owner's yes; its test is written with the change. No behaviour changes; the MG-171 exemption stays.

## Technical Context

**Language/Version**: C++20 (header string and its test), Markdown (guides)

**Primary Dependencies**: `ConsentPolicy` (include/midigenesis/ai/consent_policy.h:23); the header tooltip builder
(src/shell/project_header.cpp:280-287); guides docs/guides/engines.md, ai-composer.md, privacy-security.md

**Testing**: tests/core_standalone/shell_header_check.cpp (header sentence, consent default); a small check in the same folder that the
three old audit sentences and the two old engines.md sentences are gone from the guides

**Target Platform**: all three

**Constraints**: plain Markdown pages outside Sphinx and MyST; nothing of MG-1171..1183 (B10.5); shown text needs the owner's yes

**Scale/Scope**: 1 string, 5 guide lines, 2 small checks

## Changes (read at the copy's commit)

| Where | Now | Becomes |
|---|---|---|
| src/shell/project_header.cpp:286 | "Nothing is sent without your consent." | the Clarifications sentence, after the owner's yes |
| docs/guides/engines.md:193, :586 | "each destination and model asks for consent first" | the Clarifications engines.md sentence |
| docs/guides/ai-composer.md:1329 | "Not switched on yet ... do not fill it" | the Clarifications audit sentence; the next sentence gains "this audit row" |
| docs/guides/privacy-security.md:408, :671 | "Not switched on yet ..." | the same audit sentence; the next sentence gains "this audit row" |

ai-composer.md:733-737 and :1322 stay.

## Constitution Check

- Privacy (VII): statements become true; no behaviour change. Pass.
- Docs rule: guides are plain pages, not the parked documentation system; no CMake docs target. Pass.
- Owner text rule: the header sentence waits for the owner (FR-001). Noted.

## Project Structure

```text
src/shell/project_header.cpp
tests/core_standalone/shell_header_check.cpp
tests/core_standalone/<guide wording check>.cpp (or a case in shell_header_check.cpp)
docs/guides/engines.md, ai-composer.md, privacy-security.md
```

## Complexity Tracking

None.
