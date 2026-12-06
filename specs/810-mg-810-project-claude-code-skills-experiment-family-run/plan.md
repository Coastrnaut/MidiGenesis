# Implementation Plan: Project Claude Code skills: experiment-family runbooks

**Branch**: `feat/mg-752-877-client-runbooks` | **Date**: 2026-12-06 | **Spec**: [spec.md](spec.md)

## Summary

Three Markdown skills under `.claude/skills/` (r6-plan-experiment, r6-run-experiment with seven family runbooks under
`families/`, r6-replay-verify) that drive the operator wrapper `python -I scripts/experiments/studio.py op ...`, and
three `cmake -P` governance checks under `tests/r6/operator/skills/`: lint (frontmatter, families sha256 table,
transcript header skill hashes), commands (every command line parses as a wrapper verb with known options or a
catalogued studio command with a schema-valid request; every entry id is registered and frozen) and cover (every
offline registry entry in exactly one runbook). The command parsing reuses the wrapper's own tables and validation
(`VERBS`, `VERB_OPTIONS`, `studio_request`) by importing studio.py from short embedded client-style scripts, as the
MG-752 drivers do; no new Python file.

## Technical Context

**Language/Version**: Markdown skills; CMake 3.25+ script mode; Python 3.12 standard library (`python -I`) inside the
drivers for the wrapper's validation

**Primary Dependencies**: scripts/experiments/studio.py (MG-729/737/740/752), scripts/experiments/evidence_registry.json
(R6-076, MG-786 pre-build), scripts/experiments/frozen.json (frozen entry list), the live studio catalog (R6-062)

**Storage**: files only

**Testing**: CTest `governance.r6_operator_skills_lint`, `governance.r6_operator_skills_commands`,
`governance.r6_operator_skills_cover`; each with planted copies under the build tree

**Target Platform**: Windows x64 build tree; the skills run in the Claude desktop app (Code tab) or a terminal session

**Project Type**: documentation plus governance checks

**Performance Goals**: each check under 60 s

**Constraints**: frontmatter name and description only; no hook, no tool restriction, no `.claude/` settings change; no
product code; offline

**Scale/Scope**: 3 skills, 7 runbooks covering 42 offline entries, 3 checks

## Constitution Check

- Qt-free core / native toolchain: PASS (no C++).
- C++-first tooling: PASS (checks are CMake drivers; the embedded Python only imports the experiments wrapper, the
  owner's experiments exception).
- Offline default: PASS (offline, mock and replay providers only; no consent, budget or network verb).
- Preserve histories: PASS (no fixture or frozen entry changed).
- No AI attribution: PASS.

## Project Structure

```text
.claude/skills/r6-plan-experiment/SKILL.md
.claude/skills/r6-run-experiment/SKILL.md            # families table: file, sha256, entries
.claude/skills/r6-run-experiment/families/*.md       # 7 runbooks
.claude/skills/r6-replay-verify/SKILL.md
tests/r6/operator/skills/skills.cmake                # registration (included from tests/governance/CMakeLists.txt)
tests/r6/operator/skills/skills_common.cmake         # command-line extraction, embedded parser script
tests/r6/operator/skills/skills_lint.cmake
tests/r6/operator/skills/skills_commands.cmake
tests/r6/operator/skills/skills_cover.cmake
docs/lab/engineering/rounds/round6/operator/operator-contract.md   # guide table: the three skills exist
```

## Design decisions

1. Command lines are the lines of fenced `sh` blocks in SKILL.md and families/*.md; angle-bracket placeholders
   (`<bin>`, `<session>`, `<entry>`, `<fresh>`) are replaced with fixed sample values before parsing.
2. A wrapper line `python -I scripts/experiments/studio.py op <verb> ...` must name a verb of `VERBS` and only options of
   `VERB_OPTIONS[<verb>]`; a `midigenesis_ws studio ...` line must pass `studio_request` against the live catalog
   (skipped with a printed line when midigenesis_ws is not built); any other program is a finding.
3. Entry ids (`E` + 2-3 digits) named anywhere in the skills must be in the registry and in frozen.json.
4. Cover reads the registry at check time: offline entries vs the union of the `Entries:` lines of the runbooks; each
   entry exactly once.
5. Families table in r6-run-experiment/SKILL.md: `| family | file | sha256 |`; the lint recomputes each sha256 (LF
   bytes) and checks every families/*.md is listed, so a runbook edit changes SKILL.md, whose sha256 the transcript
   header already records (the header schema stays unchanged).
6. The lint's header check records an `op studio info` session with the built host and compares its `skills` list with
   the r6-*/SKILL.md files on disk (skip line without a host).

## Complexity Tracking

| Deviation | Why | Rejected alternative |
|---|---|---|
| `python -I` linter of the plan entry is embedded Python in cmake drivers | Owner C++/CMake-first rule; no Python file outside scripts/experiments | A new linter in scripts/experiments: tooling, not an experiment |
| Families hashed through the SKILL.md table, not in the header | Header schema (MG-737) lists only SKILL.md paths | Widen the header schema pattern: changes a passed feature's contract |
