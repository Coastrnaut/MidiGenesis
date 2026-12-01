# Implementation Plan: MG-449 Prompt templates

**Branch**: `449-mg-449-prompt-templates` (worktree branch `worktree-agent-a7f26377967751399`) | **Date**: 2026-12-01 | **Spec**: [spec.md](spec.md)

## Summary

Qt-free `include/midigenesis/composer/templates.h` / `src/composer/templates.cpp` (module `composer`): the strict template
format `mg.composer.template/1` (id `[a-z0-9_]{1,48}`, name, category genre|arrangement, description, body with `{name}`
placeholders, typed parameters choice|number|text, structured brief fields), `parseTemplate()`, the safety scan
`templateSafetyIssues()` (artist/work references via MG-249 `artistReference`, hidden characters per the clarified code
point list, instruction-override phrases), `renderTemplate()` (pure substitution of validated visible values into the
visible body and fields, producing an MG-447 `SongBrief` plus the exact preview text) and `builtinTemplates()`: ten
original templates stored as JSON text in the source and parsed with the same parser at first use (any defect fails the
check). The Qt `TemplatePanel` (`src/gui/template_panel.*`, undocked) lists and filters templates, generates parameter
editors, shows the preview and applies it to a `BriefPanel` (confirmation when the brief is not empty).

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX; Qt 6 Widgets.

**Primary Dependencies**: MG-447 `SongBrief`, `validateBrief`, `briefToJson`/`parseBrief`; MG-249 `orch::artistReference`;
`mgl::isValidUtf8`; `Json`; `gen::genrePresets()` ids for genre fields.

**Storage**: none (built-in read-only templates; applying fills the MG-447 draft).

**Testing**: `core.composer_templates` (Qt-free): schema refusal table (unknown field, bad id, bad category, missing
body, undeclared placeholder, unused parameter, literal brace, default outside range, choice default not in list, text
limit over 80, duplicate parameter id, body over 2000 bytes); safety table (each hidden code point class, each override
phrase in body/name/description/choices, artist phrases in body and choices) on otherwise valid templates; every
built-in template: parses, passes the scan, renders a valid brief with defaults, preview == brief prompt, no `{` left,
render output characters come only from body text and the values (oracle: replace each value occurrence and compare
with the body skeleton), deterministic; render refusals for value out of range, choice not listed, text with braces,
control or hidden characters, artist reference, override phrase; catalogue ids unique, >= 8 templates, both categories
present, genres are known presets. `test_template_panel` (Qt offscreen): names; list count equals the catalogue; filter
by category and text; parameter editors per kind; preview equals renderTemplate; Use template fills the BriefPanel brief
exactly and marks the workspace draft dirty with 0 transport activity; confirmation on a non-empty brief (declined
keeps the brief).

**Constraints**: no network, no provider; templates contain no artist names; no hidden content.

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchain | Pass. |
| II Qt-free offline core | Pass. |
| III Modular | Pass: reuses the brief and the existing artist detector. |
| VI Honest quality | Pass: templates are prompts, no quality claims; injection scan is a content rule, not a guarantee. |
| VII Provenance | Pass: original text; S802/S803 registered; S439/S441 reused. |
| No artist imitation | Pass: scan enforced for templates and typed values. |

Post-design re-check: pass.

## Project Structure

```text
specs/449-mg-449-prompt-templates/{spec,plan,research,data-model,quickstart,tasks}.md, contracts/templates.md
include/midigenesis/composer/templates.h, src/composer/templates.cpp
src/gui/template_panel.{h,cpp}
tests/core_standalone/composer_templates_check.cpp, tests/composer.cmake, tests/gui/test_template_panel.cpp
docs/round3/research/mg-449-prompt-templates.md, sources S802, S803
```

## Thread and transaction boundaries

UI thread; rendering is pure; applying only sets the brief panel (which marks the draft dirty; the periodic checkpoint
stores it). No transaction of its own.

## Complexity Tracking

No violations.
