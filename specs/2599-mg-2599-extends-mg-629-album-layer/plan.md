# Implementation Plan: Album motif rule

**Branch**: `feat/g-engines-3` | **Date**: 2026-12-20 | **Spec**: [spec.md](spec.md)

## Summary

One function reads the album metrics and gives the rule. `midigenesis_ws album check --motifs` shows it.

## Technical Context

**Language/Version**: C++20. **Dependencies**: none new. **Storage**: none. **Testing**: CTest `backlog.r8_326.ac03`,
`backlog.r8_326.ac04`. **Constraints**: mg_core without Qt, no network.

## Constitution Check

| Principle | Result |
|---|---|
| Qt-free, deterministic core | Pass |
| Compatibility | Pass: the new option only adds output |
| Honest claims | Pass: an unmeasured song is never a pass; no quality claim |
| Tests | Pass: planted albums |

No violation before or after the design.

## Project Structure

```text
include/midigenesis/composer/album_metrics.h, src/composer/album_metrics.cpp   the rule
src/cli_ws/ws_cli.cpp                                                          the option
tests/core_standalone/album_motif_rule_check.cpp                               the check
```
