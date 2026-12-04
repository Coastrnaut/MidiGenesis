# RP-178 area 6: command-line and tool-server usability
Tree: research/paper 78e708ea (main 7ab065e2) | Programs: Release build of 2026-12-04 11:19 (reports source 46d75dd-dirty; main was 04c1082c) | Date: 2026-12-04 | Auditor: area 6

Programs: midigenesis.exe (legacy CLI), midigenesis_ws.exe (workspace CLI), midigenesis_studio.exe (command-line
options only, offscreen), midigenesis_mcp.exe and midigenesis_ws_mcp.exe (stdio MCP). Every run used `timeout`, a
scratch profile under out/rp178/area6/profile and scratch outputs under out/rp178/area6/. MCP servers were driven by
`python -I` drivers (out/rp178/area6/drive.py, tl.py, calls.py). Nothing went online. No key was used.

## Flows walked
| id | flow | walked (yes/code-only/not exercisable) | coverage (covered/partial/none) | tests / proposed test |
|---|---|---|---|---|
| W6-01 | legacy CLI: no args, `--help`, `-h`, `help`, `/?`, unknown option, `--version [--json]` | yes | partial | presets/aliases_rejects_arguments only; propose `cli.help_exit_zero` |
| W6-02 | legacy `generate`: missing `--out`, value-less `--out`, bad/negative seed, tempo out of range, bad key/form/preset, misspelled option | yes | partial | cli.r6_param_integrity, cli.bad_preset; propose `cli.option_needs_value`, `cli.unknown_option` |
| W6-03 | legacy `validate`/`analyze`/`render`/`catalog`/`presets`/`strategies`/`preview`/`pipeline`/`export` error paths | yes | partial | cli.missing_file, cli.analyze_profile_unknown (asserts exit 0) |
| W6-04 | legacy subcommand groups `mgl`, `judge`, `listen`, `adherence` (no args, `--help`, bad subcommand) | yes | partial | mgl tests; none for help streams |
| W6-05 | `--json` validity (legacy `--version --json`, `analyze`, `adherence`, `mgl format --json`) | yes | covered | outputs parsed with `python -I` json: all valid |
| W6-06 | midigenesis_ws: help/version/unknown, `create`/`info`/`history`/`validate`/`export`/`health`/`import`/`library`/`album`/`command`/`merge`/`promote` error paths | yes | partial | tests/workspace_qt/test_ws_cli.cpp, compose_cli_check.py, album_cli_check.py |
| W6-07 | midigenesis_ws `compose` (bad tempo, negative seed, misspelled option, offline compose with `--json`) | yes | partial | compose_cli_check.py; propose `ws.cli.compose_number_parse` |
| W6-08 | midigenesis_ws `--json` on success and on refusal, parsed with `python -I` | yes | partial | usage errors with `--json` not covered |
| W6-09 | studio `--help`, `--version`, `--shell bogus` (offscreen, timeout 20) and src/gui/main.cpp | yes (offscreen) | none | propose `gui.studio_help_console` |
| W6-10 | midigenesis_mcp arguments: help/version/unknown/value-less/`--grant project.mutate`/`--print-config` | yes | covered | mcp.stdio_usage, mcp.stdio_bad_grant, mcp.print_config_bad_host |
| W6-11 | midigenesis_ws_mcp arguments: help/version/unknown/value-less/missing workspace/`--grant-merge ../x` | yes | partial | no usage test for ws_mcp found |
| W6-12 | MCP protocol: request before `initialize`, garbage JSON, unknown method, batch, missing `jsonrpc`, params not an object, second `initialize`, `ping` | yes | covered | mcp.stdio_noise, mcp.stdio_legacy, mcp.stdio_modern |
| W6-13 | MCP `tools/list`: 76 tools (legacy) / 82 (ws, read-only); schemas, descriptions, annotations | yes | covered | mcp.tool_catalog_current |
| W6-14 | MCP `tools/call`: missing/extra args, wrong types, unknown tool, no `arguments`, permission denials, unknown session | yes | covered | mcp.end_to_end, mcp.stdio_interactive |
| W6-15 | ws_mcp song tools read-only and with `--grant-propose` (`song.info/read/history/propose/compose_draft/export`, bad branch, bad tempo/preset/key) | yes | partial | song tool tests in tests/workspace_qt |
| W6-16 | Same action CLI vs MCP: `mgl validate` vs `mgl.validate`; `compose` vs `song.compose_draft` | yes | none | propose a parity test |

What held up well: every MCP protocol and argument error came back as a JSON-RPC error or a tool error with a clear
message; no crash, hang or non-JSON line on stdout. Strict schemas (`additionalProperties: false`, patterns, ranges) on
all 76/82 tools; every tool has a description, annotations and an output schema. The `mgl` subcommand parser rejects
unknown options and missing values (src/cli/mgl_cli.cpp:70-82): the model the other parsers should follow.

## Findings

### F6-01 [major] A value-less option is taken as the literal value "true" (file named `true`, title "true")
- Impact: anyone who forgets an option value (or whose shell drops an empty variable) gets a silent wrong result with
  exit 0: a MIDI file named `true` in the current folder, or a workspace titled "true".
- Reproduction (run): `midigenesis.exe generate --preset pop --out` → observed: `wrote true bars=112 tracks=5 notes=3494 ... engine=algorithmic`, exit 0, a file `true` created.
  `midigenesis_ws.exe create ws1 --title` → `created workspace wsp_...`, exit 0; `info ws1 --json` shows `"title": "true"`.
  `midigenesis_ws.exe export ws2 --out` → `error: ws.cli.usage: unknown export format; use --format mid, mgproj or json` (misleading: the real problem is the missing file name).
- Expected: `error: option --out needs a value`, exit 2, nothing written.
- Actual: the parser stores "true" for any `--name` not followed by a value and the command uses it as a path/title.
- Location: src/cli/main.cpp:56 (legacy `parse`), src/cli_ws/ws_cli.cpp:72 (`parseArgs`); same pattern reaches `--project`, `--dir`, `--name`, `--weights`, `--title`, `--into`, `--index`.
- Fix: give both parsers a per-command set of valued options and flags, like src/cli/mgl_cli.cpp:70-82; a valued option without a following value fails with `option --X needs a value` (exit 2). Remove the ad hoc `== "true"` checks (src/cli/main.cpp:575-577) once the parser does it.
- Acceptance test: `cli.option_needs_value`: `midigenesis generate --preset pop --out` exits 2, stderr contains `--out needs a value`, no file `true` exists; `ws.cli.option_needs_value`: `midigenesis_ws create D --title` exits 2 and D is not created.
- Dedup: new

### F6-02 [major] Misspelled or unknown options are silently ignored (legacy CLI and most midigenesis_ws commands)
- Impact: a user who types `--tempoo 200` or `--sed 7` gets a song at the default tempo/seed with exit 0 and believes the option took effect.
- Reproduction (run): `midigenesis.exe generate --preset pop --out g1.mid --seed 3 --tempoo 200` → `wrote g1.mid bars=112 ... seconds=240`, exit 0 (tempo not 200).
  `midigenesis.exe catalog --bogus` → full catalogue, exit 0. `midigenesis_ws.exe info ws2 --json --bogus 1` → normal output, exit 0.
  By contrast `midigenesis_ws.exe compose ws2 --tempoo 120` → `error: ws.cli.usage: compose does not take --tempoo`, exit 2 (correct), and `midigenesis presets extra` is refused.
- Expected: `error: unknown option --tempoo for generate (did you mean --tempo?)`, exit 2, as compose, merge, promote and `mgl` already do.
- Actual: the generic parsers accept any `--key`; only compose/merge/promote/presets/aliases/midi-export check the set.
- Location: src/cli/main.cpp:50-61 and every `cmd*` (e.g. cmdGenerate src/cli/main.cpp:166); src/cli_ws/ws_cli.cpp:66-79 (info 161, history 233, validate 267, export 364, create 436, health 495, import 582, library 763).
- Fix: one allowed-option list per command (the usage line already names them), checked right after parsing; suggest the nearest known option.
- Acceptance test: `cli.unknown_option`: `midigenesis generate --preset pop --out x.mid --tempoo 200` exits 2 with `unknown option --tempoo` on stderr and writes no x.mid; `ws.cli.unknown_option` for `midigenesis_ws info D --bogus` exits 2.
- Dedup: new (MG-653 covers numeric parsing of known legacy options only)

### F6-03 [minor] `midigenesis_studio.exe --help` / `--version` print nothing and start the full studio
- Impact: a user (or script) asking the studio for help or its version gets a window instead and no text; in a script the call never returns.
- Reproduction (run, offscreen): `QT_QPA_PLATFORM=offscreen timeout 20 midigenesis_studio.exe --help` → empty stdout and stderr, killed at 20 s (exit 124); same for `--version` and `--shell bogus`.
  Trace: src/gui/main.cpp:17-59 handles only `--smoke-test`, `--smoke-offer-pending`, `--workspace DIR` and `--shell`; it never looks at `--help`/`--version`, and the executable is WIN32-subsystem (src/gui/CMakeLists.txt:16), so even a printed line would not reach a console. Unknown arguments and a value-less `--workspace` are silently ignored.
- Expected: `--help` and `--version` print to the calling console and exit 0 without creating a window; unknown options are named.
- Actual: no console help path exists.
- Location: src/gui/main.cpp:17
- Fix: before `MainWindow::launch`, parse with `QCommandLineParser` (addHelpOption/addVersionOption, `--workspace`, `--shell`); on Windows call `AttachConsole(ATTACH_PARENT_PROCESS)` and reopen stdout/stderr when present so the text reaches the terminal; fall back to a small message box only when no console exists. Report unknown options on the status bar the way `--shell` already does.
- Acceptance test: `gui.studio_help_console`: `midigenesis_studio --help` with `QT_QPA_PLATFORM=offscreen` exits 0 within 5 s and stdout contains `--workspace`; `--version` prints `0.1.0`.
- Dedup: new

### F6-04 [minor] Help conventions differ across the five programs (exit code, stream, accepted spellings)
- Impact: scripts and users cannot rely on `--help` behaving the same; `midigenesis --help` "fails" (exit 2), so `midigenesis --help && ...` breaks.
- Reproduction (run):
  | program | no args | `--help` | `-h` | `help` | `/?` |
  |---|---|---|---|---|---|
  | midigenesis | usage stdout, 2 | usage stdout, **2** | stdout, 2 | stdout, 2 | stdout, 2 |
  | midigenesis_ws | usage stderr, 2 | stdout, 0 | `unknown command '-h'`, 2 | stdout, 0 | unknown, 2 |
  | midigenesis_mcp | starts serving | stderr, 0 | stderr, 0 | `unknown argument 'help'`, 2 | unknown, 2 |
  | midigenesis_ws_mcp | usage stderr, 2 | stderr, 0 | stderr, 0 | unknown, 2 | unknown, 2 |
  | midigenesis_studio | window | window (F6-03) | window | window | window |
  Subgroups differ too: `midigenesis mgl --help` → stderr `error: unknown subcommand '--help'`, 2; `judge`/`listen --help` → stdout, 2; `adherence --help` → stderr, 2. An unknown legacy command (`midigenesis --bogus`) prints the usage with no `unknown command` line, unlike midigenesis_ws.
- Expected: `--help`, `-h`, `help` (and `/?` on Windows) print usage on stdout with exit 0 in every program and group; errors print `error: ...` on stderr plus usage, exit 2.
- Actual: as in the table.
- Location: src/cli/main.cpp:64-89 and 771-824; src/cli_ws/ws_cli.cpp:1653-1691; src/mcp/main.cpp:52-61 and 99-101; src/cli_ws/mcp_main.cpp:44-51 and 98-100; src/cli/mgl_cli.cpp (usage), judge_cli.cpp, listen_cli.cpp, adherence_cli.cpp.
- Fix: a shared `isHelpArg()` (`--help`, `-h`, `help`, `/?`) checked first in each `main`/group; help → stdout, exit 0; unknown command → `error: unknown command 'X'` on stderr, exit 2.
- Acceptance test: `cli.help_conventions`: for each of the 4 console programs and the 4 legacy groups, `--help` and `-h` exit 0 with the usage on stdout; `midigenesis nosuch` exits 2 with `unknown command 'nosuch'` on stderr.
- Dedup: new

### F6-05 [minor] `midigenesis_mcp --version --json` ignores `--json`
- Impact: tooling that collects build provenance from all programs (MG-645) gets plain text from this one program with exit 0.
- Reproduction (run): `midigenesis_mcp.exe --version --json` → `midigenesis_mcp 0.1.0 (MCP 2026-07-28, 2025-11-25)`, exit 0. The other four console programs print the `{"buildType":...,"sourceCommit":...}` object.
- Expected: the same JSON provenance line as `midigenesis --version --json`, `midigenesis_ws --version --json` and `midigenesis_ws_mcp --version --json`.
- Actual: `--version` returns before `--json` is read.
- Location: src/mcp/main.cpp:98 (usage line 57 also lacks `[--json]`; midigenesis_ws usage src/cli_ws/ws_cli.cpp:107 lists `--version` without `[--json]` too).
- Fix: mirror src/cli_ws/mcp_main.cpp:82-96 (`--version [--json]`, anything else after it is a usage error).
- Acceptance test: `mcp.version_json`: `midigenesis_mcp --version --json` stdout parses as JSON with `engineVersion`.
- Dedup: covered-adjacent: MG-645 (provenance) did not reach this program; new

### F6-06 [minor] ws_mcp permission refusal names the wrong program and flag
- Impact: an assistant or user reading the refusal restarts the wrong server or with a flag midigenesis_ws_mcp rejects (`--grant` is an unknown argument there), and is told `project.mutate is never granted`, which is false under `--grant-merge`.
- Reproduction (run): `midigenesis_ws_mcp.exe --workspace ws2`, then `tools/call song.propose {}` → `mcp.permission.denied: song.propose needs candidate.write ... The user can grant candidate.write or export.render when starting the server (midigenesis_mcp --grant CAP); project.mutate is never granted to tools.`
- Expected: from midigenesis_ws_mcp: `restart midigenesis_ws_mcp with --grant-propose` (or `--grant-merge BRANCH` for song.merge/promote).
- Actual: the text is hard-coded for midigenesis_mcp.
- Location: src/mcp/server.cpp:283-286
- Fix: put a host-specific grant hint in `ServerOptions` (e.g. `grantHint`), set by each host's main; default stays the midigenesis_mcp text.
- Acceptance test: ws_mcp stdio test: the `song.propose` refusal text contains `--grant-propose` and not `midigenesis_mcp --grant`.
- Dedup: new

### F6-07 [minor] ws_mcp lists `song.propose` and `song.compose_draft` without `--grant-propose`, contrary to its usage and guide
- Impact: an assistant plans with tools that always fail; the guide's promise ("song.propose only with --grant-propose", "With --grant-propose it also offers song.compose_draft") is not what the client sees.
- Reproduction (run): `midigenesis_ws_mcp.exe --workspace ws2` (no grant) → `tools/list` returns 82 tools including `song.propose`, `song.compose_draft`; calling them returns `mcp.permission.denied`. `song.merge` is correctly absent without `--grant-merge`.
- Expected: either not listed without the grant (as song.merge), or the usage text (src/cli_ws/mcp_main.cpp:47-50) and docs/guides/workspace-cli.md:205-208 say "listed but refused without --grant-propose".
- Actual: listed, refused at call time.
- Location: src/mcp/song_workspace_tools.cpp:368 (registered unconditionally), src/cli_ws/mcp_main.cpp:170
- Fix: register the candidate-writing song tools only when `propose` is set, like `registerSongMergeTools` (src/cli_ws/mcp_main.cpp:171); or fix the text (area 8).
- Acceptance test: ws_mcp stdio test: without `--grant-propose`, `tools/list` has no `song.propose`/`song.compose_draft`; with it, both are present.
- Dedup: new

### F6-08 [minor] Compose tempo range: CLI and MCP schema promise 20..400 BPM, the engine refuses outside 40..200
- Impact: a user or assistant picks 300 BPM because the help/schema allows it and gets a refusal with an internal code after the workspace was opened.
- Reproduction (run): `midigenesis_ws.exe compose ws2 --tempo 300 --preset pop --rounds 0 --json` → `{"error":{"code":"orch.fullsong.reference","message":"tempo must be within 40..200 BPM"},"ok":false}`, exit 5; `compose --tempo 500` → `--tempo must lie in 20..400 BPM`, exit 2. MCP `song.compose_draft {"tempo":300}` → `orch.fullsong.reference: tempo must be within 40..200 BPM`; its schema says `minimum 20, maximum 400`. Legacy `generate --tempo 0` → exit 6 with the 40..200 message.
- Expected: one range everywhere (the engine's 40..200), checked up front as a usage error (exit 2 / schema).
- Actual: three different checks and exit codes.
- Location: src/cli_ws/ws_cli.cpp:1337; song.compose_draft schema in src/mcp/song_workspace_tools.cpp; engine check producing "tempo must be within 40..200 BPM".
- Fix: export the engine's tempo bounds as a constant and use it in the ws CLI check, the MCP schema and the legacy pre-check.
- Acceptance test: `midigenesis_ws compose D --tempo 300` exits 2 with `40..200`; `song.compose_draft` schema `tempo.maximum == 200`.
- Dedup: new

### F6-09 [minor] midigenesis_ws numbers are parsed loosely: `--seed -1` wraps to 18446744073709551615, `--limit 5abc` accepted
- Impact: silent wrong seed (the composition is not the one the user asked for and the recorded seed is a 20-digit number); inconsistent with the legacy CLI, which refuses `--seed -1` (exit 2) since MG-653.
- Reproduction (run): `midigenesis_ws.exe compose ws4 --seed -1 --preset pop --rounds 0 --json` → `"ok": true`, exit 0; the exported draft records `song-engine theme seed=18446744073709551615`. `midigenesis_ws.exe history ws2 --limit 5abc` and `--limit 5.5` → exit 0.
- Expected: `--seed must be a whole number >= 0`, exit 2; trailing text and fractions refused.
- Actual: `std::stoull`/`std::stoi` accept a sign and stop at the first non-digit.
- Location: src/cli_ws/ws_cli.cpp:237 (limit), 588 (import seed), 788 (depth), 1121 (album seed), 1334 (compose seed), 1349 (rounds).
- Fix: one strict whole-number helper in ws_cli (complete match `^[0-9]+$`, range check), as src/cli/param_parse.h does for the legacy CLI.
- Acceptance test: `ws.cli.number_parse`: `compose D --seed -1`, `compose D --rounds 1.5`, `history D --limit 5abc` each exit 2 and write nothing.
- Dedup: new (MG-653 covers the legacy `midigenesis` CLI only)

### F6-10 [minor] Legacy CLI exit codes for bad input disagree with its own table; a typo in `--weights` exits 0
- Impact: scripts cannot tell a usage error from a generation failure; a misspelled weight profile looks like success.
- Reproduction (run): `generate ... --tempo 0` → exit 6; `--key C:nonsense` → `error: invalid key`, exit 6; `--form zzz` → exit 6; `--preset nosuch` → exit 5; `--seed abc` → exit 2. `render nofile.mid --out x.wav` → `cannot stat`, exit 4 while `validate`/`analyze nofile.mid` → exit 3. `analyze g1.mid --weights nosuch` → `"compositeError": "no weight profile for 'nosuch'"`, exit 0.
- Expected: the header table (src/cli/main.cpp:2): bad option values 2 (or 5), missing file 3, generation failure 6 only when generation itself fails; an explicit unknown `--weights` exits 2/5 (the JSON may still be printed).
- Actual: as above; `invalid key` does not list the accepted scales.
- Location: src/cli/main.cpp:178-180 (request errors mapped to 5, compose errors to 6), 327-329 (render maps every load error to 4), cmdAnalyze 294-316.
- Fix: validate tempo, key and form in `requestFrom` (exit 2 with the accepted values), use the `io.` prefix mapping from cmdAnalyze in cmdRender, and return 5 when an explicit `--weights` is unknown. Test cli.analyze_profile_unknown would change from exit 0 to non-zero.
- Acceptance test: `cli.exit_codes`: `--tempo 0` and `--key C:nonsense` exit 2 with the valid range/scales named; `render missing.mid --out x.wav` exits 3; `analyze f.mid --weights nosuch` exits 5.
- Dedup: new

### F6-11 [minor] Legacy usage errors dump the full 25-line usage on stdout without saying what is wrong
- Impact: `midigenesis render song.mid` (forgot `--out`) or `midigenesis preview` prints the whole command list to stdout, no error line; the user must guess the missing piece, and a pipeline consuming stdout reads the usage as data.
- Reproduction (run): `midigenesis.exe render g1.mid` → exit 2, stdout starts `midigenesis 0.1.0 - local-first ... usage:`, stderr empty. Same for `preview`, `presets extra`, `validate` without file. Contrast `generate` without `--out` → `error: --out is required` on stderr.
- Expected: `error: render needs --out FILE.wav` on stderr plus that command's usage line.
- Actual: `return usage()` from each command.
- Location: src/cli/main.cpp:64-89 (usage to std::cout) and its 20 call sites (230, 251, 327, 357, 374, 401, 438-441, 460, 473-495, 509, 543, 575-579, 619, 729).
- Fix: `usageFor(cmd, reason)` writing `error: <reason>` and the one usage line to stderr; full usage only for `--help`.
- Acceptance test: `cli.usage_reason`: `midigenesis render f.mid` exits 2, stdout empty, stderr contains `--out`.
- Dedup: new

### F6-12 [minor] midigenesis_ws with `--json`: usage errors give no JSON
- Impact: a script that always passes `--json` and parses stdout gets an empty stdout and plain text on stderr for usage mistakes, while refusals do come as `{"ok":false,...}`.
- Reproduction (run): `midigenesis_ws.exe info --json` → exit 2, stdout empty, stderr the full usage. `midigenesis_ws.exe history ws2 --limit abc --json` → proper `{"error":{"code":"ws.cli.usage",...},"ok":false}`.
- Expected: with `--json`, every failure is one JSON object on stdout (`ws.cli.usage`, message naming the missing argument).
- Actual: `return usage(c.err)` bypasses `refuse()`.
- Location: src/cli_ws/ws_cli.cpp:161, 233, 267, 364, 436, 495, 582, 838, 894, 1308, 1449, 1575.
- Fix: replace `usage(c.err)` in commands by `refuse(c, {"ws.cli.usage", "<command> needs DIR"}, kExitUsage)` and print the usage only in text mode.
- Acceptance test: `ws.cli.json_usage`: `midigenesis_ws info --json` exits 2 and stdout parses as JSON with `error.code == "ws.cli.usage"`.
- Dedup: related MG-662 (envelope for the new `studio` family only); new for the existing commands

### F6-13 [minor] MCP `mgl.validate` drops the fix hints that `midigenesis mgl validate` prints
- Impact: assistants (the main MCP users) lose the guidance the CLI gives, e.g. "list registered strategies with `midigenesis catalog`" or the list of valid statement keywords.
- Reproduction (run): same plan (unknown engine) via CLI → `7:1: error mgl.sem.unknown_engine: engine 'nosuch' is not a registered strategy (hint: list registered strategies with ...)`; via `tools/call mgl.validate` → `{"code":"mgl.sem.unknown_engine","column":1,"line":7,"message":"engine 'nosuch' is not a registered strategy",...}` with no hint. The output schema forbids extra fields (`additionalProperties: false`, no `hint`).
- Expected: the same diagnostic content on both surfaces.
- Actual: hint present in CLI text and CLI JSON (src/cli/mgl_cli.cpp:95), absent in MCP.
- Location: mgl.validate output schema and result builder in src/mcp (diagnostic item schema; compare src/cli/mgl_cli.cpp:85-98).
- Fix: add optional `hint` (string) to the diagnostic item schema and fill it from `Diagnostic::hint`; regenerate docs/mcp/tool-catalog.md.
- Acceptance test: MCP stdio test: `mgl.validate` on `garbage` returns a diagnostic with `hint` containing `statements start with MGL`.
- Dedup: new (MG-735 diagnostic registry is about codes, not this surface)

### F6-14 [polish] MCP tool errors repeat the message under a "(root):" line
- Impact: noisy, confusing error text for every service-level tool error.
- Reproduction (run): ws_mcp `song.read {"branch":"nosuch"}` → `ws.service.branch: no branch named 'nosuch'` followed by `(root): ws.service.branch: no branch named 'nosuch'`; legacy `score.summary` with an unknown session → the same doubled `mcp.workspace.unknown_session` text.
- Expected: the message once.
- Actual: the message twice, the second time under `(root):` (as reproduced). (lead completion)
- Location: src/mcp/tool_registry.cpp:55 (`issuesOutcome` appends `(root): message` even when it equals the lead).
- Fix: skip an issue whose path is empty and whose text equals the lead; label empty paths `arguments` only for schema issues.
- Acceptance test: `song.read {"branch":"nosuch"}` text contains `no branch named` exactly once.
- Dedup: new

### F6-15 [polish] MCP hosts call a value-less option an "unknown argument"
- Impact: a person who forgets an option value is told the option does not exist and may look for another name. (lead completion)
- Reproduction (run): `midigenesis_mcp.exe --root` → `midigenesis_mcp: unknown argument '--root'`; same for `--print-config`, and `midigenesis_ws_mcp.exe --workspace` / `--grant-merge`.
- Expected: `--root needs a DIR`.
- Actual: `unknown argument '--root'` (as reproduced). (lead completion)
- Location: src/mcp/main.cpp:107-145 (`&& i + 1 < argc` falls through to the unknown branch); src/cli_ws/mcp_main.cpp:101-121.
- Fix: test the option name first, then report a missing value explicitly.
- Acceptance test: `midigenesis_mcp --root` stderr contains `--root needs`.
- Dedup: new

### F6-16 [polish] midigenesis_ws `import` of a missing extension-less path says "cannot tell the source format"
- Impact: a mistyped path is reported as a format problem, so the person checks the file type instead of the path. (lead completion)
- Reproduction (run): `midigenesis_ws.exe import ../../../../tests/does_not_exist --into ws3` → `error: ws.import.format: cannot tell the source format ...`, exit 2 (with a `.mid` name the same mistake correctly gives `io.not_found`, exit 3).
- Expected: `cannot find '<path>'`, exit 3.
- Actual: `ws.import.format: cannot tell the source format`, exit 2 (as reproduced). (lead completion)
- Location: src/cli_ws/ws_cli.cpp:597 (format detection before the existence check).
- Fix: check existence before guessing the format.
- Acceptance test: import of a missing extension-less path exits 3 with `not_found`.
- Dedup: new

### F6-17 [polish] `compose` "next" text sends the user to the studio although the CLI can promote
- Impact: a command-line user is told to open the studio to keep a draft, although `midigenesis_ws merge` does it. (lead completion)
- Reproduction (run): `midigenesis_ws.exe compose ws2 ... --json` → `"next": "listen with: midigenesis_ws export DIR --branch parallel/batch-7 --out FILE.mid; approve the draft in the studio to make it main"`.
- Expected: also name the CLI route (`midigenesis_ws merge DIR --from parallel/batch-7 --into main`, preview then `--base TOKEN --apply`), which workspace-cli.md documents.
- Actual: `next` names only the studio route (as reproduced). (lead completion)
- Location: src/cli_ws/ws_cli.cpp:1386
- Fix: extend the text with the merge preview command.
- Acceptance test: compose JSON `next` contains `midigenesis_ws merge`.
- Dedup: new

### Help/doc mismatches (brief; area 8 owns docs)
- docs/guides/api-mcp-setup.md covers only midigenesis_mcp; midigenesis_ws_mcp (its flags, `--grant-propose`, `--grant-merge`) is only in workspace-cli.md/song-and-album.md, and `--print-config` exists only for midigenesis_mcp.
- midigenesis_ws `album` usage (src/cli_ws/ws_cli.cpp:1012) has `album metrics`; the top-level usage line (`album show|set|add-track|sequence|check|history|export`) and the workspace-cli.md album table omit it.
- workspace-cli.md:205-208 vs F6-07 (tools listed without the grant).
- docs/guides/quickstart.md has no command-line section; it covers only the studio.

## Leads

### L6-01 `--grant-merge` accepts a branch that does not exist or looks like a path
- Suspicion: `midigenesis_ws_mcp --workspace ws2 --grant-merge ../x` starts and logs `merges into ../x granted` (exit 0 at EOF); the check is only a character set (src/cli_ws/mcp_main.cpp:101-110). The person gets no warning that the granted target is not a branch.
- Why not verified: did not call `song.merge` against it (would need a prepared source and a writer session; out of time).
- What would verify it: start with `--grant-merge nosuch`, call `song.merge` with a valid source; expect `mcp.song.merge_target` or `ws.service.branch`, and check whether launch should already refuse an absent branch.

### L6-02 `midigenesis_ws command --request -` with stdin that never closes
- Suspicion: the command reads stdin to the end before acting; a caller that forgets to close stdin waits forever.
- Why not verified: only tested with closed stdin (`echo '{}' | ...` → `ws.command.schema`, exit 4).
- What would verify it: run with an open pipe and `timeout 10`; expect a documented behaviour (it may be correct to wait).

### L6-03 Decompiled tempo shows floating-point noise
- Suspicion: `midigenesis mgl decompile g1.mid` prints `TEMPO 112.00005973336519` for a 112 BPM song (microsecond rounding in SMF); MGL area may own it.
- Why not verified: not traced to the decompiler.
- What would verify it: decompile a file written at 112 BPM and expect `TEMPO 112`.

## Environment notes
- All programs ran with `PATH=/c/Qt/6.11.1/msvc2022_64/bin:$PATH`, `timeout` (120 s CLI, 20 s studio, 60-110 s MCP drivers), scratch APPDATA/LOCALAPPDATA/USERPROFILE/HOME/TEMP/TMP under out/rp178/area6/profile. No run hit its timeout except the studio help runs (F6-03), which are expected to run until killed.
- `--version --json` of the copied binaries reports `sourceCommit 46d75dd897f54341e29eb00b82c9519c5277a260-dirty`, not the 04c1082c named in the brief: the copies were built from a dirty tree at another commit. Findings refer to the source in this tree; line numbers are from research/paper 78e708ea.
- The studio was observed only offscreen; no window was shown on the desktop.
- Driver scripts and outputs: out/rp178/area6/drive.py, tl.py, calls.py, tools_midigenesis_mcp.json, tools_midigenesis_ws_mcp.json.
