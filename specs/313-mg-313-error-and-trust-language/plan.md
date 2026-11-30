# Implementation Plan: MG-313 Error and trust language

**Branch**: `worktree-agent-ac0778c3a71955abc` | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

A state-label table and a catalog of at least 16 recovery messages in `docs/round3/ux/messages.json`, each with a
declared state and four parts (what happened, what is safe, what is not saved, what to do). A standard-library
checker enforces the parts, glossary labels, and claim rules (saved, completed, listened, cost, free, provider
deletion, local privacy, blame, automatic resend) against the declared state, and keeps the rendered message section
of `docs/round3/ux/trust-language.md` fresh. Negative self-test seeds each rule.

## Technical Context

**Language/Version**: Python 3.10+ standard library.
**Primary Dependencies**: reuses `scripts/ux_glossary_check.py` to load glossary Avoid words.
**Storage**: docs/round3/ux/{messages.json, trust-language.md}.
**Testing**: CTest `ux.trust_language`, `ux.trust_language_negative` (Release and core-only).
**Target Platform**: any; copy adopted by later GUI features.
**Project Type**: design artifact plus checker.
**Performance Goals**: under 2 s.
**Constraints**: no network; no claims beyond state; no user-testing claims.
**Scale/Scope**: ~20 labels, ≥16 messages.

## Constitution Check

| Principle | Status |
|---|---|
| V | Pass: red-phase log, negative self-test for each rule. |
| VI | Pass: the feature exists to forbid unsupported claims (saved, completed, listened, cost). |
| VII | Pass: S380, S385, S386, S396, S397, S398 registered. |
| Studio 2.0 | Pass: sticky save failures, paused paid requests, no automatic resend, no automatic network on reopen (constitution "Studio 2.0"). |

Post-design re-check: pass.

## Project Structure

```text
docs/round3/ux/messages.json
docs/round3/ux/trust-language.md
docs/round3/research/error-and-trust-language.md
scripts/ux_trust_check.py            # check | render
tests/scripts/test_ux_trust_check.py
tests/round3_ux.cmake                # + ux.trust_language, ux.trust_language_negative
```

## Complexity Tracking

No violations.
