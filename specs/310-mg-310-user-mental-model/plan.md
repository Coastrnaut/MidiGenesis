# Implementation Plan: MG-310 User mental model

**Branch**: `worktree-agent-ac0778c3a71955abc` | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/310-mg-310-user-mental-model/spec.md`

## Summary

Write a plain-language glossary of the 17 Studio 2.0 terms (song, draft, accepted, version, branch, alternative,
proposal, candidate, role, provider, session, task, revision, and save states Saved, Saving, Not saved, Save
failed), a mapping from today's studio labels, a relationship section and six sample workflows. A Python checker
parses the glossary (fields, word limits), reads the Avoid lists as the single synonym source, and scans every
docs/round3/ux/*.md label context (quoted strings, capability-map discovery paths, workflow sections) for avoided
words; a negative self-test seeds each defect class.

## Technical Context

**Language/Version**: Python 3.10+ standard library; Markdown.

**Primary Dependencies**: none.

**Storage**: repository files under docs/round3/ux/.

**Testing**: CTest `ux.glossary` and `ux.glossary_negative` via tests/round3_ux.cmake (Release and core-only presets).

**Target Platform**: Windows dev build tree; platform-neutral checker.

**Project Type**: desktop app design artifact.

**Performance Goals**: checker under 2 s.

**Constraints**: offline; no GUI string changes; no comprehension claims (no participant study).

**Scale/Scope**: 17 terms, ~15 label mappings, 6 workflows, all docs/round3/ux/*.md.

## Constitution Check

| Principle | Status |
|---|---|
| I/II/III | Pass: no build or core changes; text checker only. |
| V Test-first | Pass: red-phase log before glossary exists; negative self-test. |
| VI Honest claims | Pass: definitions distinguish "today" from "Studio 2.0"; save labels never imply durability before commit. |
| VII Provenance | Pass: S380, S384, S385, S386 registered. |
| Studio 2.0 | Pass: terms follow AutoCreator sections 4-6 (draft vs accepted, revisions, branches, roles, providers, tasks). |

Post-design re-check: pass.

## Project Structure

```text
specs/310-mg-310-user-mental-model/{plan,research,data-model,quickstart}.md, contracts/glossary-format.md, tasks.md
docs/round3/ux/glossary.md                 # terms, today's labels, relationships, sample workflows
docs/round3/research/user-mental-model.md  # research notes
scripts/ux_glossary_check.py               # checker
tests/scripts/test_ux_glossary_check.py    # negative self-test
tests/round3_ux.cmake                      # + ux.glossary, ux.glossary_negative
docs/round3/ux/capability-map.md, information-architecture.md  # relabel any avoided words found by the checker
```

## Complexity Tracking

No violations.
