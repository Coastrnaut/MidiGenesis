# Implementation Plan: Usage holds survive a cleaned temporary folder (MG-4858)

**Branch**: `feat/mg-4858-4853-guards-kept` | **Date**: 2026-12-25 | **Spec**: [spec.md](spec.md)

## Summary

`CliStudioRoute::usageShareFolder()` answers a folder in the user's own data instead of the temporary folder. The first look at the holds takes the old record
over, merged by one Qt-free function that keeps the stricter value of every field. A mark beside the folder shows that the login had a record; a missing record
with that sign needs a successful reading before the next send.

## Technical Context

**Language/Version**: C++20. Rules in mg_core (src/ai/cli_usage_reader.cpp), files in Qt (src/qt/cli_studio_route.cpp).
**Primary Dependencies**: none new.
**Storage**: `<user data>/MidiGenesis/MidiGenesis Studio/claude-usage/` (Windows: AppData\Local); schema `mg.cli_usage_shared/3` with one optional field. See data-model.md.
**Testing**: `ai.cli_usage_reader` (merge rule), `qt` test `claude_cli_usage_reader`, `gui` test `cli_send_preview`, `cli.factory_hold_before_start`; plants outside the repository.
**Constraints**: never read Claude Code's credentials; never the real `claude`; no test touches the person's data; the guard's limits stay (src/ai/cli_send_guard.cpp unchanged).

## Constitution Check

- II, local-first and spending rules: refuses sends only; no resend, no switch, no new connection. PASS.
- Qt-free core: the merge rule and the new field are in mg_core without Qt. PASS.
- VII, privacy: the record holds figures, times and hashes, no account name or path. On Linux and macOS the folder is readable by the user only. PASS.

## Design

1. **Folder**: `usageShareFolder()`: the test folder if set; for the planted stand-in as today; with `MG_NO_LIVE_CALLS=1` (every test: the real program can't start)
   the temporary folder, so no test writes into the person's data; else `userClaudeFolder("claude-usage")`, from Qt's generic data location with a fixed name, because
   the studio and the command line have different program names.
2. **Old place**: `oldUsageFolder()`: the temporary folder for the real program; for tests a seam (`setOldUsageFolder`, `MG_TEST_USAGE_OLD_DIR` with the stand-in only;
   the real program refuses while it is set, as for the two existing variables).
3. **Taking over**: `takeOverOldUsage()`, asked first by `storedUsageHold()` and `prepareUsageState()`, so by every look, reading and clearing. It reads the old record
   and its notes, hashes them, compares the hash with the taken-over mark, and only then locks, merges with `ai::stricterUsage` and writes: used mark, record, taken-over mark last. Without a v4 record it reads the oldest (v3)
   one if that names this login.
   **Refused limit**: `ai::noteRefusedLimit` sets `SharedUsage::refused` per window (from a refused reading, a reply, or an earlier version's record), `ai::mergeSharedReading`
   ends it, `ai::refusedLimit` asks it.
4. **Lost record**: `usedBefore()`; `storedUsageHold()` refuses with `kUsageStateMissingCode`; a new record made in that situation carries `read_anew`, cleared by a
   successful reading or a reply's own figures.
5. **Every start**: `CliStudioRoute::recordStart()`, called last in `beforeStart` of `send()` and of the factory's route (`FactoryCliRouteFacts::usageStart`, set by
   the command line, the Run page and the Ask view): `storedUsageHold()`, the write lock, the hold in the record once more, the used mark, the record.
   It comes last, so MG-4805's last look (`CliSendPreview::lastCheck`, Stop) stands before it when both are merged.
   `unreadableState()` makes every refusal about an unreadable file and writes the used mark. `usageHoldsFolder()` is the folder's one rule, tested with a planted root.
6. **Send window**: a refusal with the new code, or by a refused limit with typed figures, reads the usage at that press.
7. **Factory**: `usageHoldCode` knows the new code (pause). A refused limit from the hold ends the run or, with `--wait-for-reset`, is waited for; the wait asks the hold again after each reading. The stand-in is set when the reader is made, so a planted reply never goes to the person's record.
8. **Help texts**: `storedHelpPath` uses `userClaudeFolder("claude-help")`.
9. docs/cli/README.md: the folder, the takeover and the new code.

## Same place, other ids

MG-4816 (private start folder; its own three places), MG-4793 and MG-4833 (cli-route.json in the same file), MG-4775 (proof record), MG-4198, MG-4108, MG-3929, MG-4462.
`guard::look` of MG-4833 is not used here: the record needs the 2 s of retries and the shared opening on Windows that MG-4198 made for lanes that replace it.

## Project Structure

```text
include/midigenesis/ai/cli_usage_reader.h, src/ai/cli_usage_reader.cpp    field, code, merge rule
include/midigenesis/qt/cli_studio_route.h, src/qt/cli_studio_route.cpp    folder, takeover, lost record, first send, help texts
src/ai/factory/factory_run.cpp, src/cli_ws/factory_host.cpp               the new code; the stand-in set early
src/gui/cli_send_preview.cpp                                              reading at the refused press
tests/ai/cli_usage_reader_check.cpp, tests/qt/test_claude_cli_usage_reader.cpp, tests/gui/test_cli_send_preview.cpp,
tests/cli/factory/test_factory_hold_before_start.cpp
docs/cli/README.md
```

## Complexity Tracking

None.
