# Contract: sandbox run and receipt check

## Runner (operator step, Windows host of record)

`cmake -DREAPER=<reaper.exe> -DINPUTS=<folder of .mid> -DSANDBOX_ROOT=<dir> [-DTIMEOUT=300] -P cmake/owner/reaper_sandbox.cmake`

- REAPER only from `-DREAPER`; missing setting or file: NOT RUN, exit 4, nothing written.
- Writes one new run folder (data-model.md) and `receipt.json`; exit 0 only for status `ok`.
- Never writes outside the run folder, never saves a project, never opens a file of the user's REAPER folder (it lists the
  names, sizes and times there before and after the run), no network.

## Check

`mg_repo_check daw-sandbox-receipt SANDBOX_ROOT|RUN_DIR`

- Validates the newest run folder's receipt (or the given run folder). Findings: `receipt incomplete <field>`,
  `hash mismatch <name>`, `writer output under host role <name>`, `unknown origin <role> <name>`, `path outside the run
  folder <name>`, `the settings template changed during the run: <name>`, `the user's REAPER profile was touched during the
  run (or another REAPER ran): <name>`, `another REAPER instance ...`, `song status <state> for <input>`, and
  `report <name>: ...` for each note or control event that is not at the file's own tick (no tolerance); prints one line
  `song <input> <state>` for each song and `export_not_host` beside every writer output.
- Exit 0 valid, 1 findings, 2 usage, 77 NOT RUN (no root or no receipt).
- `--self-test`: planted complete receipt (pass), missing field, writer output under the host role, hash mismatch, no
  sandbox (NOT RUN).

## CTest

- `daw.sandbox_receipt`: root from the cache variable `MG_DAW_SANDBOX_ROOT`; NOT RUN (skipped) when empty.
- `daw.sandbox_receipt_planted`: the self-test, with one planted case for each finding.
- `daw.sandbox_runner_planted`: the runner with a stand-in program instead of REAPER: a good run, a changed template, a
  touched (planted) user folder, another instance, a song without a report.
- `daw.rp218_fixtures`: writes F01-F12 and checks each defining property with the independent SMF reader.
