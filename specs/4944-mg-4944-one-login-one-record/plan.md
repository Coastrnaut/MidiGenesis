# Implementation Plan: One login, one usage record (MG-4944)

**Branch**: `feat/mg-4858-4853-guards-kept` | **Date**: 2026-12-25 | **Spec**: [spec.md](spec.md)

## Summary

The key that names a login's record is made from the real path of the settings folder. The keys that the earlier text gave are looked up in both places, and what is found is taken over
with MG-4858's takeover.

## Technical Context

**Language/Version**: C++20, Qt 6 (src/qt/cli_studio_route.cpp). mg_core stays as it is: `ai::usageLoginKey` still hashes the text it is given.
**Primary Dependencies**: none new.
**Storage**: no new file kind; see data-model.md.
**Testing**: `qt` test `claude_cli_usage_reader`, `cli.factory_hold_before_start`; plants outside the repository.
**Constraints**: only the folder's path is looked at, never a file in it; never the real `claude`; the default login's key stays (`default`).

## Constitution Check

- II, local-first and spending rules: it only makes holds count in more cases. PASS.
- Qt-free core: no change in mg_core. PASS.
- VII, privacy: hashes only, no path in a file name, record or log. PASS.

After the design: unchanged, PASS.

## Design

1. `claudeLoginFolder(named, home)`: the text that names the login. Nothing named: empty (the key `default`). Otherwise the absolute path without `.` and `..`, the target of a link when the
   folder exists, on Windows without letter case. The default folder (`home/.claude`) gives empty, except on macOS.
2. `usageEarlierLoginKeys(named, home)`: the keys of the text in use, the absolute path and the real path, each with either slash and with or without the slash at the end, and of the
   path as point 1 gives it without following a link; without the key of point 1.
3. `usageLoginKeyNow()` hashes point 1. Everything that asks it follows: record, notes, used mark, log.
4. `takeOverOldUsage()` goes through the places: the earlier version's folder under the login's key and each earlier key, then the user's own folder under each earlier key. `takeOver(place, key)`
   is MG-4858's body. The taken-over mark of a place under the login's own key keeps its name.
5. `usedBefore()` also looks at the used marks of the earlier keys.

## Same place, other ids

MG-4858 (this builds on it and joins with it or later), MG-4927 (a note beside the record; it uses the record's name, so nothing changes for it), MG-3911 (the batch's own comparison stays).

## Project Structure

```text
include/midigenesis/qt/cli_studio_route.h, src/qt/cli_studio_route.cpp
tests/qt/test_claude_cli_usage_reader.cpp, tests/cli/factory/test_factory_hold_before_start.cpp
docs/cli/README.md
```
