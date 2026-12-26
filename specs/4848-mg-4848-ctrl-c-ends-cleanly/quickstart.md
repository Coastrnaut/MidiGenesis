# Quickstart: check the stop key

```text
ctest --preset agent-ninja-release -R "^(cli\.factory_stop_key|core\.factory_ended_now|test_claude_cli_invoker)$"
```

Expected: all three pass; no real model, no network. The texts are in [contracts/stop-key.md](contracts/stop-key.md).

## By hand: closing a real console window (T023)

**Status: not done yet.** The automated test sends Ctrl+Break, which takes the same way in our program. It doesn't show that Windows gives a
closed window enough time to write the record. Until a person has done these steps, nobody may say that this works.

Windows only. The fake program answers; no real Claude Code is started and nothing is paid. Never leave out `--fake-claude`.

1. Take two files of the same Release build: `midigenesis_ws.exe` and `mg_core_tests.exe`. Make an empty folder, for example `C:\stopkey`.
2. In that folder, write `arm.json`:

   ```json
   {"schema":"mg.factory.arm/1","route":"cli","model":"claude-opus-5-5","effort":"high","max_tokens":8192,"pause_limit":90,"cli_version":"0.0.0-fake (Claude Code)"}
   ```

   `pool.json`:

   ```json
   {"schema":"mg.factory.cells/1","cells":[{"number":1,"title":"Song 1","brief":"funk song 1","seed":1},{"number":2,"title":"Song 2","brief":"funk song 2","seed":2}]}
   ```

   and `report.txt` with two lines: `Current session: 1%` and `Current week (all models): 2%`.
3. Open the classic console: press Win+R, type `conhost.exe cmd.exe`. In it, with `WS` and `FAKE` set to the full paths of the two programs and
   `REPO` to the source folder:

   ```bat
   cd /d C:\stopkey
   set WS=...\midigenesis_ws.exe
   set FAKE=...\mg_core_tests.exe
   set REPO=...
   set FAKE_CLAUDE_FIXTURE=%REPO%\tests\fixtures\claude_cli\success.jsonl
   set FAKE_CLAUDE_USAGE_FIXTURE=C:\stopkey\report.txt
   set FAKE_CLAUDE_WAIT_FOR=C:\stopkey\go
   set FAKE_CLAUDE_CHILD_PID=C:\stopkey\child.txt
   "%WS%" factory plan --arm arm.json --pool pool.json --run run
   "%WS%" factory consent --run run --plan-sha256 (the sum that plan printed)
   "%WS%" factory run --arm arm.json --pool pool.json --run run --jobs 1 --fake-claude "%FAKE%" --auto-usage
   ```

4. Wait until `child.txt` exists: song 1 is under way. Close the window with its X.
5. In a new window look at `run\cells\001\attempt-1\record.json`. Expected: `"state"` is `uncertain` and the code is `cli.ended_now`. If the state
   is still `sending`, Windows ended the program before the record was written: note it as a failure of this check. The song still counts
   as uncertain then.
6. `tasklist /fi "imagename eq mg_core_tests.exe"` shows no program of this run (the number in `child.txt` is gone).
7. `"%WS%" factory status --run run` says that song 1 may have been charged.
8. Set the variables of step 3 again, write the file `go` (`echo x> go`) and give the same `factory run` command. Expected: `(sends 1)`; song 2 is
   made, song 1 has no `attempt-2`.
9. Do steps 3 to 8 once more in Windows Terminal, in a new folder.

Write down here who did it, when, on which Windows version and build, and what `record.json` showed. Only then T023 is ticked.
