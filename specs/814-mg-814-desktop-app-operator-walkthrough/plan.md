# Implementation Plan: Desktop-app operator walkthrough

**Branch**: `feat/mg-752-877-client-runbooks` | **Date**: 2026-12-06 | **Spec**: [spec.md](spec.md)

## Summary

One Markdown walkthrough, docs/lab/engineering/rounds/round6/operator/desktop-app.md, for the research lead: open the
research worktree as a Code-tab session (or start `claude` there), then the cycle scaffold, edit, freeze, plan, run,
verify, replay, report through the r6-* skills, each step with its desktop-app and terminal form. Two `cmake -P` docs
checks under tests/r6/operator/walkthrough/: `docs.r6_operator_desktop_walkthrough` (both forms per step, every command
an existing wrapper verb with accepted options, runner call, catalogued studio command or r6-* skill, the four named
sections) and `docs.r6_operator_walkthrough_no_settings` (no install step, no `.claude/` settings or hook edit, no
permission flag). Parsing reuses the wrapper's own tables by importing scripts/experiments/studio.py from an embedded
`python -I` script, as the MG-752 and MG-810 drivers do; no new Python file.

## Technical Context

**Language/Version**: Markdown; CMake 3.25+ script mode; Python 3.12 standard library (`python -I`) inside the driver

**Primary Dependencies**: scripts/experiments/studio.py (VERBS, VERB_OPTIONS, EXP_OPTIONS, parse_options,
split_op_options, STUDIO_OPTIONS, studio_request), the live studio catalog (R6-062), .claude/skills/r6-*

**Storage**: files only

**Testing**: CTest `docs.r6_operator_desktop_walkthrough`, `docs.r6_operator_walkthrough_no_settings` (label docs),
each with planted copies under the build tree

**Target Platform**: Windows x64 build tree; the walkthrough is read in the Claude desktop app or a terminal

**Project Type**: documentation plus docs checks

**Performance Goals**: each check under 60 s

**Constraints**: no install step, no settings edit, no product code, offline

**Scale/Scope**: one doc of about 9 steps, 2 checks, 5 planted defects

## Constitution Check

- Qt-free core / native toolchain: PASS (no C++).
- C++-first tooling: PASS (CMake drivers; the embedded Python only imports the experiments wrapper).
- Offline default: PASS (offline, mock, replay providers only; no network).
- Preserve histories: PASS.
- No AI attribution: PASS.

## Project Structure

```text
docs/lab/engineering/rounds/round6/operator/desktop-app.md
tests/r6/operator/walkthrough/walkthrough.cmake          # registration (included from tests/governance/CMakeLists.txt)
tests/r6/operator/walkthrough/walkthrough_common.cmake   # step parsing and the embedded check script
tests/r6/operator/walkthrough/desktop_walkthrough.cmake
tests/r6/operator/walkthrough/no_settings.cmake
tests/r6/end_user_paths/honesty-reasons.json             # the two script names in the cmake-scripts entry
```

## Design decisions

1. Steps are `### Step N - <title>` headings; each step holds a `- Desktop app:` line and a `- Terminal:` line.
2. Commands are the lines of fenced `sh` blocks plus every inline `/r6-<name>` skill call. Placeholders (`<name>`,
   `<session>`, `<entry>`, `<bin>`, `<fresh>`, `<worktree>`) take sample values. Allowed: `cd <path>`, `claude` alone,
   `python -I scripts/experiments/studio.py op <verb>` with the verb's options, `python -I
   scripts/experiments/run_experiment.py` with `--entry`, `--bin`, `--root`, and `op studio` lines that pass the
   wrapper's request checks on the live catalog (skip line without midigenesis_ws). A skill call must name a folder
   .claude/skills/r6-<name>/ with SKILL.md.
3. Required sections: "Where things land", "Reading a replay mismatch", "Reading a freeze lint finding", "When a
   result can be cited".
4. No-settings scan (case-insensitive) over the whole doc: install commands (`pip install`, `npm install`, `winget`,
   `choco`, `scoop`, `claude mcp add`, `/plugin install`, `/install`), settings edits (`settings.json`,
   `settings.local.json`, `hooks` with an edit verb nearby), permission flags (`--dangerously-skip-permissions`,
   `--permission-mode`, `--allowedTools`). A line that says what is not done (contains "no ", "not ", "never ") is not a
   finding, so the doc can state the rule.
5. Planted copies: unknown verb, unknown skill, a step without a terminal form (desktop check); an install command and
   a settings edit (no-settings check).

## Complexity Tracking

None.
