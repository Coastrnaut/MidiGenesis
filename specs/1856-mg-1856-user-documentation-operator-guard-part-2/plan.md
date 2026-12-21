# Implementation Plan: README and guide commands tagged with their host and run offline (MG-1856)

**Branch**: `feat/g-docs-2` | **Date**: 2026-12-20 | **Spec**: [spec.md](spec.md)

## Summary

Extend `mg_repo_check docs-check` with a static `hosts` section over README.md and the four guides (quickstart, engines,
ai-composer, professional): command blocks must be run examples with `host=` or usage synopses, run examples must not
name network options. The examples section learns `--host` (skip blocks for other hosts) and `--scope commands` (only
the five pages). The new test `docs.documented_commands_run` runs `--only hosts,examples --scope commands --host <h>`.
The five pages get host tags, the untagged command examples become run examples or usage synopses, and the wrong
`midigenesis studio export` becomes `midigenesis_ws studio export`.

## Technical Context

**Language/Version**: C++20 (mg_repo_check, Qt-free); CMake 3.25 registration
**Primary Dependencies**: the job driver tests/repo_check/drivers/r6-277-jobs.cmake (runs the product tools); midigenesis,
midigenesis_ws, midigenesis_mcp
**Storage**: Markdown pages; scratch folders under the build tree
**Testing**: `docs.documented_commands_run` (new), `docs.check`, `docs.check_negative` (self-test)
**Target Platform**: Windows x64 of record; Linux and macOS pass their own host name
**Project Type**: documentation check
**Performance Goals**: the five pages hold about 30 run examples; the new test stays within its 900 s timeout
**Constraints**: offline; no shell; no new docs files; pages stay plain English
**Scale/Scope**: one check file, one CMake batch file, five pages

## Constitution Check

- I. Native toolchains: C++ and CMake; the host name comes from CMake, no scattered `_WIN32`. PASS
- II. Offline: the check refuses network options before running anything. PASS
- III. Modular: tools/repo_check only; mg_core untouched. PASS
- V. Proportionate verification: one focused acceptance test plus planted self-test classes. PASS
- VI. No unsupported claims: a wrong documented command (studio export) is fixed, not hidden. PASS
- VII. Provenance and licence: unchanged. PASS

Post-design re-check: PASS.

## Project Structure

```text
specs/1856-mg-1856-user-documentation-operator-guard-part-2/   spec, plan, research, data-model, quickstart, contracts/, tasks
tools/repo_check/checks/docs_check.cpp      # hosts section, --host, --scope commands, NETWORK, self-test classes
tests/repo_check/batches/r6-277.cmake       # --host for docs.check; registers docs.documented_commands_run
README.md, docs/guides/{quickstart,engines,ai-composer,professional}.md   # host tags, run examples, usage synopses
tests/r6/end_user_paths/honesty-reasons.json   # only if the new test needs an entry (same driver as docs.check)
```

## Design

1. Block info words: `mg-verify`, `mg-usage`, `host=a,b`. `verifyBlocks` keeps the info words per block.
2. `hosts` section, per scope page: a block with a product-tool command line (first word after an optional `$ ` is
   `midigenesis`, `midigenesis_ws` or `midigenesis_mcp`) and neither tag is `UNVERIFIED`; an `mg-verify` block without
   `host=`, or with a name outside windows/linux/macos, is `HOST`; an `mg-usage` block with a `$ ` line is `USAGE`.
3. `NETWORK`: in the examples section (every page), a `$ ` command naming `--endpoint`, `--key-file`, an `http://` or
   `https://` word, or `--provider` whose value is not `offline` and does not start with `mock` or `replay` is reported
   and the block is not run.
4. `--host NAME`: the examples section skips an `mg-verify` block whose `host=` list exists and excludes NAME (counted as
   `other-host blocks`). Without `--host` nothing is skipped.
5. `--scope commands`: `docs()` returns only the five pages. The summary for that scope reads
   `documented commands: B blocks/C commands run on HOST, O blocks for other hosts; D defects`.
6. r6-277.cmake computes the host from `CMAKE_SYSTEM_NAME` (Windows, Linux, Darwin -> windows, linux, macos) and adds
   `--host` to docs.check and the new test (same tools and environment as docs.check).
