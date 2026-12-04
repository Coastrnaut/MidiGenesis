# RP-178 area 8: user documentation and in-app help versus actual behaviour
Tree: research/paper 78e708ea (main 7ab065e2) | Programs: Release build of 2026-12-04 11:19 (reports source 46d75dd-dirty; main was 04c1082c) | Date: 2026-12-04 | Auditor: area 8

Docs read in full: README.md, docs/guides/quickstart.md, tutorial.md, troubleshooting.md, song-and-album.md,
workspace-cli.md, api-mcp-setup.md, privacy-security.md, provider-privacy-notice.md (first part), ai-composer.md,
composer-session.md; provider-operations.md, build.md and workspace-format.md by section. In-app help: start screen,
panel help, settings window, provider/status messages in src/gui, src/qt and src/shell (grep for the names the guides use).
All runs used the copies in out/rp178/bin with the Qt bin folder on PATH, a scratch profile under
out/rp178/area8/profile and the working folder out/rp178/area8/work, each wrapped in `timeout 120`.

## Flows walked
| id | flow | walked (yes/code-only/not exercisable) | coverage (covered/partial/none) | tests / proposed test |
|---|---|---|---|---|
| W8-01 | README quick start: generate, validate, export, reproduce | yes (all exit 0, outputs match) | covered | docs.check |
| W8-02 | tutorial Part 1: every mg-verify block (version, generate, prompt, validate, analyze, render, export, reproduce, batch, av, catalog, presets) | yes (all match except F8-17) | covered | docs.check |
| W8-03 | tutorial options: --title, --form, analyze --weights/--all, adherence with the sample brief | yes | partial | docs.check (adherence only described in prose) |
| W8-04 | troubleshooting exit-code table, every example | yes (codes right, two texts differ: F8-11) | none | proposed: docs.troubleshooting_exit_examples runs each row |
| W8-05 | song-and-album S0-S8 commands (aliases, mgl validate/lint/compile, analyze, adherence, render, midi-export, judge, listen) | yes (F8-05, F8-06, F8-18) | partial | docs.song_album_guide_mg640 checks names, does not execute |
| W8-06 | workspace-cli create, info, history, validate, export (inside/over existing), import, library rebuild/list, health | yes (all as documented) | covered | test_ws_cli, docs.check (workspace-format blocks) |
| W8-07 | workspace-cli compose example (`compose out/song1 ...`) | yes (F8-01, F8-15) | partial | proposed: compose on a missing and on an empty dir leaves nothing |
| W8-08 | workspace-cli merge preview | yes (as documented) | covered | test_ws_cli |
| W8-09 | albums: set, show, check, sequence, metrics | yes (F8-14) | partial | docs.song_album_guide_mg640 |
| W8-10 | api-mcp-setup: midigenesis_mcp --version, --help, tools/list count 76 | yes (match) | covered | docs.check |
| W8-11 | midigenesis_ws_mcp --help/--version | yes | partial | proposed: install-tree check that it ships (F8-04) |
| W8-12 | quickstart menu names, keys, start screen, guided tour | code-only plus offscreen tests: test_keyboard_action_map 14/14, test_start_screen 15/15, test_guided_tour 13/13 pass | covered | docs.round4_guide_mg604 |
| W8-13 | Connect Claude, LM Studio detection, consent dialog, AI song flow | not exercisable (key, network, LM Studio) | covered by tests named in quickstart | - |
| W8-14 | provider-operations real runs (mg_qt_tests hybrid_run / provider_smoke) | not exercisable (key, network) | - | - |
| W8-15 | build.md install and ZIP package | not exercisable (no build); install rules read | none for ws_mcp | proposed: check_package lists every shipped program the guides name |
| W8-16 | relative links and anchors in the 15 docs above | yes (script out/rp178/area8/links.py): 0 broken | covered | docs.check links |
| W8-17 | first-time user topics: install, save location, crash recovery, offline/online and consent, costs | code-only | partial | see "First-run path" below |
| W8-18 | in-app help and messages versus guide names (Models panel, Local only, start screen texts) | code-only | partial | F8-10 |

## Findings

### F8-01 [major] `midigenesis_ws compose` (and `album set`) on a new or empty folder leaves a broken workspace that `create` then refuses
- Impact: a user following workspace-cli.md ("`midigenesis_ws compose out/song1 --preset pop ...`") without a prior `create` gets an error, and the folder is left holding `workspace.sqlite` and `workspace.lock` with no workspace in it. From then on `create`, `compose` and `info` all refuse that folder, and `health` reports it as healthy. The only way out is deleting files by hand, which nothing tells the user.
- Reproduction (run): `mkdir e_compose; midigenesis_ws compose e_compose --rounds 0` → observed: `error: ws.service.no_workspace: storage holds no workspace` [exit 3], `ls e_compose` → `workspace.lock workspace.sqlite`; then `midigenesis_ws create e_compose --title X` → `error: ws.cli.exists: the directory is not empty ...` [exit 7]; `midigenesis_ws health wsout/song1` → `integrity ok ... can save yes` [exit 0] while `info` on the same folder → `ws.service.no_workspace` [exit 3]. Same debris from `midigenesis_ws album set e_alb --file tests/fixtures/album/album.json`. On a folder that does not exist: `error: ws.lock.dir: the workspace directory does not exist` (no hint to run `create`). The read commands (info, history, album show/check, merge preview, command, health) refuse cleanly with `ws.cli.not_workspace ... nothing was created (use create for a new one)`.
- Expected: write commands refuse a folder without `workspace.sqlite` exactly like the read commands (`ws.cli.not_workspace`, nothing created, "use create for a new one"); the guide's compose example shows the `create` step first.
- Actual: `openForWrite` calls `openWorkspaceDirectory`, which creates the database before the service finds no workspace row.
- Location: src/cli_ws/ws_cli.cpp:422 (openForWrite; used by compose at :1357 and the album write session); docs/guides/workspace-cli.md, "Composing a song with revision rounds" example
- Fix: in openForWrite, check `fs::is_regular_file(dir / kDatabaseFileName)` first and return `ws.cli.not_workspace` (as openReadOnly at :135 does); make `ws.lock.dir` say "use create for a new one"; make `health` report "no workspace" when the service holds no workspace row; add `midigenesis_ws create out/song1 --title ...` before the compose example in workspace-cli.md.
- Acceptance test: test_ws_cli `composeAndAlbumSetOnEmptyDirCreateNothing`: for compose, album set, merge --apply and promote --apply on an empty folder, exit 3 with `ws.cli.not_workspace` and the folder stays empty; `create` afterwards exits 0. Fails now (folder holds workspace.sqlite, create exits 7).
- Dedup: new

### F8-02 [major] The song cost estimate in the song-and-album guide is about 4 to 9 times lower than the recorded real run, and the guide says no real run exists
- Impact: a user planning Claude spend from the guide ("one song: about 4 to 7 Claude calls (about 0.10 to 0.25 USD)") sets limits or expectations far too low; the guide also says "No real full-song run has been recorded yet", so the user does not know a measured figure exists.
- Reproduction (trace): docs/guides/song-and-album.md:232-238 versus .autonomy/evidence/MG-642/real-song/summary.json `campaign_totals.claude` = 6 requests, 21,690 input and 42,276 output tokens, `known_cost_usd` 0.93228 for one song (ledger MG-642 state pass, 2026-12-03).
- Expected: the budget section quotes the recorded run (one song, 6 Claude requests, about 0.93 USD with the owner's prices, plus the local Qwen calls) next to the research estimate, and scales the EP and album figures from it or marks them as unverified.
- Actual: estimates only (0.10-0.25 USD per song, 0.5-1.0 USD per EP, about 3 USD per album), with a false "no real run" sentence.
- Location: docs/guides/song-and-album.md:230
- Fix: replace the budget list with the measured MG-642 figure and its source, keep the estimates labelled as pre-measurement estimates, and drop the "No real full-song run" sentence.
- Acceptance test: docs.song_album_guide_mg640 extension: the budget section must cite `.autonomy/evidence/MG-642/real-song/summary.json` and its per-song figure must be at least the recorded `known_cost_usd`; fails now.
- Dedup: new

### F8-03 [major] Troubleshooting tells users after a crash that the studio cannot recover their work, and does not describe workspace recovery at all
- Impact: after a crash a user opens Troubleshooting > Recovery journal, reads "the studio does not offer the *Recover* prompt at startup ... the studio cannot load it yet" and "If the journal is unwanted ... delete recovery.mgj", and may delete the one file the studio would offer to restore. A user of a song workspace (the default since Round 3) finds no recovery section on the page.
- Reproduction (trace): docs/guides/troubleshooting.md "Recovery journal" (last changed 2026-11-30) versus src/gui/mainwindow.cpp:206-208 (launch calls `checkRecovery()` and reports "Restored the last autosaved state from the recovery journal.") and :619 (`Recover` question "A recovery journal was found. Restore the last autosaved state?"); workspace recovery prompt at mainwindow.cpp:104-122 ("Recover song" with Recover / Open read-only / Export), described only in docs/guides/workspace-format.md "After a crash".
- Expected: Troubleshooting has one "After a crash" section: song workspaces (Recover, Open read-only, Export; nothing is resent; uncertain requests) linking to workspace-format.md#after-a-crash, and the classic journal (the studio offers to restore at start).
- Actual: outdated text that says recovery is impossible; no workspace recovery section or link.
- Location: docs/guides/troubleshooting.md, section "Recovery journal"
- Fix: rewrite the section as above; remove "cannot load it yet"; warn not to delete recovery.mgj before starting the studio once.
- Acceptance test: a docs check (extend docs.round3_guide_mg572 or a new docs.troubleshooting_current) that fails when troubleshooting.md contains "does not offer the *Recover* prompt" and passes when it links workspace-format.md#after-a-crash and cites test_studio_recovery.
- Dedup: new

### F8-04 [major] The installed package lacks `midigenesis_ws_mcp` and `midigenesis_visualhost`, which the guides tell users to run
- Impact: a user with an installed copy (build.md section 5, `cmake --install` or the ZIP) cannot follow workspace-cli.md "Assistant access" or song-and-album.md "Claude Code over MCP" (`midigenesis_ws_mcp --workspace out/song1 --grant-propose`), nor visual-bridge.md (`midigenesis_visualhost probe|render`): the programs are not in `bin\`.
- Reproduction (trace): cmake/MidiGenesisInstall.cmake installs only midigenesis (:10), midigenesis_mcp (:12), sample_extension (:18), midigenesis_studio (:53) and midigenesis_ws (:64); no install rule names midigenesis_ws_mcp or midigenesis_visualhost (grep of cmake/ and scripts/check_package.py: 0 hits). build.md section 5 lists the installed programs and also omits them.
- Expected: every program a user guide tells the user to run is installed (with its Qt deployment if it links Qt) and checked by check_package.py, or the guide says it is a build-tree-only tool.
- Actual: both programs exist only in the build tree.
- Location: cmake/MidiGenesisInstall.cmake:12
- Fix: add `install(TARGETS midigenesis_ws_mcp ...)` (with the same Qt deploy step as midigenesis_ws if it links Qt) and midigenesis_visualhost; list them in build.md section 5 and in check_package.py's required files.
- Acceptance test: `python -I scripts/check_package.py <prefix>` reports a problem when bin\midigenesis_ws_mcp.exe or bin\midigenesis_visualhost.exe is missing and passes on a fresh install; fails now (not required, not installed).
- Dedup: new

### F8-05 [minor] `midigenesis midi-export song.mid --dir out/song1` (song-and-album S8) fails when the folder does not exist, unlike `export`
- Impact: the S8 command as written exits 3; `midigenesis export --dir out` in the README creates its folder, so the user does not expect this.
- Reproduction (run): `midigenesis midi-export song.mid --dir out/song1` → observed: `error: [production.no_parent] destination directory does not exist: out/song1` [exit 3]; `midigenesis export song.mgproj --dir out --name MySong` → `bundle ...MySong files=20` [exit 0] with `out` created.
- Expected: midi-export creates the destination like export, or the guide creates the folder first.
- Actual: refused.
- Location: src/export/export_assistant.cpp:47 (`production.no_parent`); docs/guides/song-and-album.md:166
- Fix: create missing parent folders in midi-export (as export does), or change the guide to `mkdir out/song1` first.
- Acceptance test: run the S8 line in an empty folder holding song.mid: exit 0 and out/song1 holds one file per track; fails now with exit 3.
- Dedup: new

### F8-06 [minor] The song-and-album guide uses `samples/morning_canon.mgl`, a path that does not exist for a user
- Impact: the S1, S1.5 and S3 commands fail with "cannot read" for anyone running them from the repository root or an install; the file is docs/samples/morning_canon.mgl and is not installed. The docs checker passes only because it copies docs/samples to `samples/` in its scratch folder (scripts/docs_check.py:11).
- Reproduction (trace): `ls samples/morning_canon.mgl` at the repository root → no such file; `find -name morning_canon.mgl` → ./docs/samples/morning_canon.mgl. With the folder copied the three commands run: `ok samples/morning_canon.mgl warnings=0 notes=0`, `wrote song2.mid tracks=4 notes=144 bars=8 seed=303`.
- Expected: the guide says where the example comes from (docs/samples/ in the source, or an installed share\midigenesis\samples\).
- Actual: an unexplained relative path.
- Location: docs/guides/song-and-album.md:77
- Fix: add one sentence "the examples use docs/samples/ from the source tree, copied as samples/"; or install docs/samples to share\midigenesis\samples and name that path. Same note for tutorial.md (examples/) and workspace-format.md.
- Acceptance test: docs check that every path in an mg-verify block either is created earlier in the block or is named in a "files used" sentence of the guide; fails now for song-and-album.md.
- Dedup: new

### F8-07 [minor] api-mcp-setup.md lists shipped features as "not available yet" and describes a setup path the studio no longer leads with
- Impact: a user reads that the host-configuration helper, the composer session UI and the provider studio are pending and configures the MCP host by hand, unaware of `midigenesis_mcp --print-config claude-code|mcp-json|claude-desktop`; the provider steps start with the Models panel network mode instead of the Round 4 one-step Connect Claude flow the quickstart describes.
- Reproduction (run + trace): `midigenesis_mcp --help` → `midigenesis_mcp --print-config claude-code|mcp-json|claude-desktop|all ...`; ledger states pass for MG-198, MG-199, MG-200, MG-201, MG-218, MG-221, MG-292, MG-293 versus api-mcp-setup.md:43-46 and :60-65 ("still being implemented", "pending").
- Expected: the page says the helper exists and shows `--print-config`, drops the "What is not available yet" items that passed, and points providers to File > Connect AI... first (the Models panel as the advanced path).
- Actual: outdated statements.
- Location: docs/guides/api-mcp-setup.md:43
- Fix: update the MCP paragraph and the final list; reorder the provider steps; add `midigenesis_ws_mcp` to the integration table.
- Acceptance test: a docs check that every MG id a user guide calls pending or "not available" is not `pass` in .autonomy/ledger.json; fails now for api-mcp-setup.md and song-and-album.md (F8-08).
- Dedup: new

### F8-08 [minor] song-and-album.md "Not yet available" lists six features that have passed
- Impact: a user avoids batch campaigns, the register planner and the real-run check because the guide says they are "still in progress on 2026-12-03".
- Reproduction (trace): docs/guides/song-and-album.md:241-251 lists MG-633, MG-636, MG-637, MG-638, MG-641, MG-642; all six are `pass` in .autonomy/ledger.json.
- Expected: the section lists only what is really missing (the two prompt-kit requests without a command) and the passed features are described in the stages where they apply.
- Actual: stale list.
- Location: docs/guides/song-and-album.md:241
- Fix: remove the passed items and name the commands or studio actions they added.
- Acceptance test: the ledger cross-check of F8-07.
- Dedup: new

### F8-09 [minor] README status table says Round 6 is "planned but not active" two paragraphs after saying it is active
- Impact: a reader cannot tell the project state; the first table row contradicts the status paragraph.
- Reproduction (trace): README.md status paragraph "Rounds 2 to 5 are implemented and gated and Round 6 is active" versus table row "Not yet started | Round 6 is planned but not active ...; Rounds 4 and 5 are complete in the ledger".
- Expected: one consistent statement.
- Actual: contradiction (governance.r6_readme_status, MG-650, checks the paragraph markers only).
- Location: README.md, "Not done or not verified" table, first row
- Fix: drop or rewrite the row; extend governance.r6_readme_status to the table.
- Acceptance test: governance.r6_readme_status fails on a README whose table calls the active round "not active"; fails to detect it now.
- Dedup: covered:MG-650 (residual not caught by its check)

### F8-10 [minor] Guides and in-app messages send users to "the Models panel", which the default studio shows as "AI providers > Setup"
- Impact: an error such as "networking is off (offline mode); choose Local only in the Models panel" or "the provider is Offline; choose a provider in the Models panel" names a panel the user does not see in the default Studio 2.0 layout: there the widget sits in the "AI providers" dock, tab "Setup", and the old dock shows "Moved to AI providers > Setup". The options are labelled "Local only (this machine)" and "Approved remote providers (HTTPS allowlist)", not "Local only"/"Approved remote" as in the guides. View > Panels > Models still opens it, which no guide mentions.
- Reproduction (trace): src/shell/consolidation.cpp:8,16 (dockModels moved to dockProviders tab "Setup"); messages at src/gui/panels.cpp:806, :1041, src/qt/netpolicy.cpp:98, src/gui/provider_studio.cpp:298, src/gui/mainwindow.cpp:427; guides api-mcp-setup.md:16,19, ai-composer.md:32, composer-session.md:50, provider-operations.md:56,79,210, engines.md:103; combo texts panels.cpp:463-464.
- Expected: one name everywhere, matching the visible tab, for example "AI providers > Setup (View > Panels > Models)".
- Actual: three names (Models, AI providers > Setup, AI setup (Models) in the panel reference).
- Location: src/gui/panels.cpp:806
- Fix: change the messages and guides to "AI providers > Setup" (classic: Models panel) or rename the tab "Models"; quote the combo texts exactly.
- Acceptance test: a docs/strings check that every "<name> panel" phrase in docs/guides and in tr() strings matches a dock or tab label of the default shell; fails now on "Models panel".
- Dedup: new

### F8-11 [minor] Troubleshooting exit-code table quotes a message the CLI no longer prints and points to the wrong command for presets
- Impact: a user searching for `invalid argument` does not find their error; "run `midigenesis catalog` ... for valid presets" lists strategies, not presets.
- Reproduction (run): `midigenesis generate --preset jazz --out a.mid --seed abc` → observed: `error: --seed needs a whole number, got 'abc'` [exit 2] (table: `invalid argument`); `midigenesis generate --preset nope --out a.mid` → `error: unknown preset 'nope'` [exit 5] (table says run `midigenesis catalog`; presets are listed by `midigenesis presets`, whose last line is `57 presets`). The other rows reproduce exactly (exit 2, 3, 4, 5).
- Expected: table texts match the program; code 5 row says `midigenesis presets`.
- Actual: as above.
- Location: docs/guides/troubleshooting.md, "CLI exit codes" table
- Fix: update the two cells; make the table a checked block (the docs checker runs the other guides' examples).
- Acceptance test: W8-04 proposed test docs.troubleshooting_exit_examples runs each example row and compares the quoted message and code; fails now on the seed row.
- Dedup: new

### F8-12 [minor] Troubleshooting says the studio never adds songs to the library; it does on save and export
- Impact: a user with an empty Library tab is told it is expected, while a filled one contradicts the guide; either way the guide misleads about what the library holds.
- Reproduction (trace): docs/guides/troubleshooting.md "Library database": "In 0.1.0 the studio does not add compositions to the library on its own" versus src/gui/mainwindow.cpp:1509 (`indexInLibrary(..., "saved")` after save) and :1521 (`"exported"` after export).
- Expected: the guide says projects are indexed when saved or exported.
- Actual: outdated.
- Location: docs/guides/troubleshooting.md, section "Library database"
- Fix: replace the sentence; also say that song workspaces use the workspace library (`midigenesis_ws library`) rather than library.sqlite if that is the case.
- Acceptance test: same docs check as F8-03 (troubleshooting statements cited to code), failing on this sentence.
- Dedup: new

### F8-13 [minor] No guide tells a first-time user where the studio saves a new song or how to reopen it
- Impact: after the quickstart a user does not know the song lives in Documents\MidiGenesis\<title> (default parent of the "Create a song" page) and cannot find a way back to it except the start screen's recent list: File > Open... only accepts `*.mgproj`, and the `--workspace DIR` start option is not in any user guide.
- Reproduction (trace): src/gui/quick_start_wizard.cpp:145-147 (default parent `Documents\MidiGenesis`), :278 (workspace created there); src/gui/mainwindow.cpp:650 (File > Open filter "MidiGenesis projects (*.mgproj)"); src/gui/main.cpp:33 (`--workspace`); start_screen.cpp:182-193 (recent list); grep of docs/guides for "Documents" or "where ... saved": no hit in quickstart.md, ai-composer.md, professional.md.
- Expected: quickstart step 1 or 11 says where the song folder is created, that it saves itself as versions, and how to reopen it (start screen recent songs, File > Start screen..., or the start option).
- Actual: missing.
- Location: docs/guides/quickstart.md, step 11
- Fix: add a "Where your song is" paragraph; see lead L8-01 for the product side.
- Acceptance test: docs.round4_guide_mg604 requires the quickstart to name the default song folder and a reopen command that exists in the command map; fails now.
- Dedup: new

### F8-14 [polish] workspace-cli.md album table omits `album metrics`
- Impact: users of the CLI guide do not learn the album motif and curve measurements; the top-level `midigenesis_ws` usage line also omits `metrics` (only `album` alone lists it).
- Reproduction (run): `midigenesis_ws album` → lists `midigenesis_ws album metrics DIR [--json]`; `midigenesis_ws album metrics wsout/album` → `album metrics (guards and descriptors, not quality scores) ...` [exit 0]; `midigenesis_ws` usage: `album show|set|add-track|sequence|check|history|export`.
- Expected: the table and the usage line list metrics (song-and-album.md:201 already uses it).
- Actual: missing.
- Location: docs/guides/workspace-cli.md, "Albums (MG-629)" table; src/cli_ws/ws_cli.cpp usage text
- Fix: add a row and the word in the usage line.
- Acceptance test: a docs check comparing the `album` usage verbs with the table rows; fails now.
- Dedup: new

### F8-15 [polish] `midigenesis_ws compose --preset pop` titles a 24-bar five-track song "Five-minute seven-track study"
- Impact: the song in the user's library and exports carries a wrong, confusing title unless `--title` is passed.
- Reproduction (run): `midigenesis_ws compose wsout/song2 --preset pop --form intro:4,verse:8,chorus:8,outro:4 --seed 7 --rounds 2` → observed: `composed "Five-minute seven-track study" offline: 5 tracks, 24 bars, 670 notes in 5 stages`.
- Expected: without `--title` the title comes from the workspace title or the preset (for example "Song 2" or "Pop"), and the reference title is used only for the reference study with no song options.
- Actual: the reference request's title is kept.
- Location: src/orchestration/full_song_workflow.cpp:33
- Fix: when any song option is given without `--title`, use the workspace title.
- Acceptance test: test_ws_cli: compose with `--preset pop` and no title reports the workspace title; fails now.
- Dedup: new

### F8-16 [polish] tutorial.md Part 2 names the Studio 2.0 areas with their Round 3 names
- Impact: the tutorial says the studio opens with "Compose, Edit, Arrange, Analyze and History workspaces"; the studio shows pages Create, Edit, Arrange and Review (quickstart steps 9-10).
- Reproduction (trace): docs/guides/tutorial.md "Part 2: the studio" versus src/shell/pages.cpp:22-25 (Create, Review) and quickstart.md step 10.
- Expected: current page names.
- Actual: old names.
- Location: docs/guides/tutorial.md, Part 2
- Fix: name the pages as the quickstart does.
- Acceptance test: docs.round4_guide_mg604-style check over tutorial.md for retired page names; fails now.
- Dedup: new

### F8-17 [polish] Tutorial and song-and-album examples hide lines the CLI prints first
- Impact: the user sees three extra lines and wonders whether something went wrong; the docs checker passes because it allows extra lines.
- Reproduction (run): `midigenesis generate --prompt "calm ambient piece at 70 bpm in C major, 1 minute" --seed 3 --out prompt.mid` → observed: `prompt key: C major (stated "in C major")`, `prompt tempo: 70 BPM ...`, `prompt preset: ambient ...`, then `wrote prompt.mid bars=18 ...` (tutorial shows only the `wrote` line). `midigenesis export ref.mgproj ...` prints 280 `midi_rewritten:` lines on stdout before the bundle line (README and tutorial show one line); `batch examples/electronic_set.json` prints more than 900 lines.
- Expected: the examples show what is printed (or `...`), and long per-note rewrite lists go to export_report.json with a one-line count on screen.
- Actual: as above.
- Location: docs/guides/tutorial.md, section 1 prompt example; src/cli/main.cpp export output
- Fix: show the prompt lines in the tutorial; print a `midi_rewritten: N notes (see export_report.json)` summary unless `--verbose`.
- Acceptance test: docs.check in strict mode for these two blocks (every printed line matched or covered by `...`); export of the reference song prints at most 20 lines; fails now.
- Dedup: covered:MG-648 for the report content (the on-screen volume is new)

### F8-18 [minor] `midigenesis mgl validate --lint` prints two contradictory warning counts
- Impact: the user reads `warnings=5` and then `ok ... warnings=0` for the same file and cannot tell which applies.
- Reproduction (run): `midigenesis mgl validate samples/morning_canon.mgl --lint` → observed: `lint samples/morning_canon.mgl errors=0 warnings=5` then `ok samples/morning_canon.mgl warnings=0 notes=0` [exit 0]. The guide (song-and-album.md:91-95) shows the lint line last.
- Expected: one summary that separates validation warnings and lint warnings (for example `ok ... warnings=0 lint_warnings=5`), in the order the guide shows.
- Actual: two lines, the later one saying 0.
- Location: src/cli/main.cpp (mgl validate --lint output)
- Fix: print `lint_warnings=` in the final line or label the counts.
- Acceptance test: CLI test: the lint run's final line names both counts; fails now.
- Dedup: new

### F8-19 [polish] `midigenesis_studio.exe` has no --help or --version and its start options are not documented for users
- Impact: `midigenesis_studio.exe --help` opens the window instead of printing options (lead observation in the brief); `--workspace DIR` and `--shell=classic` are the only ways to choose a song or layout at start, and only `--shell=classic` is mentioned in a user guide.
- Reproduction (trace): src/gui/main.cpp:17-37 parses only `--smoke-test`, `--smoke-offer-pending`, `--workspace` and the shell option; no help text. Not run without offscreen (brief rule 4).
- Expected: `--help` prints the options and exits 0 (it can attach to the parent console), and the quickstart or build guide lists them.
- Actual: no help.
- Location: src/gui/main.cpp:17
- Fix: handle `--help`/`--version` before creating the window (QCommandLineParser) and document the options.
- Acceptance test: `midigenesis_studio.exe --help` under offscreen exits 0 within 5 s and prints `--workspace`; times out now (window stays up).
- Dedup: new

### F8-20 [polish] Quickstart still shows "Screenshot pending (MG-609)" on four steps and pre-Round-4 captures on four more
- Impact: the first-time user sees no picture of the start screen, the Connect Claude dialog or the review screens, and older pictures of the composer tabs.
- Reproduction (trace): docs/guides/quickstart.md:30, :58, :158 ("Screenshot pending (MG-609)"), :80, :92, :127 (MG-302 captures "before Round 4"); MG-609 is `pass` in the ledger but its evidence (.autonomy/evidence/MG-609/20261203T012401Z) holds build and test logs only: the capture tool was built, the capture was never run.
- Expected: current captures after the owner-approved capture run, or the guide says the capture run is waiting for the owner.
- Actual: "pending (MG-609)" although MG-609 is closed.
- Location: docs/guides/quickstart.md:30
- Fix: run the MG-609 capture (owner agreement needed: it shows windows) and swap the images; until then change the note to "capture run pending owner approval".
- Acceptance test: docs.round4_guide_mg604 fails when a "pending (MG-xxx)" note names an MG id in state pass; fails now.
- Dedup: new

## Leads

### L8-01 Reopening a song workspace that is no longer in the recent list
- Suspicion: in the studio a workspace folder can be reopened only from the start screen's recent list (up to 8 songs) or the `--workspace` start option; File > Open... filters `*.mgproj` (mainwindow.cpp:650) and no "Open song workspace" command was found in the File menu. A user with more than eight songs, or after "Don't show this again", may have no in-app way back to an older song.
- Why not verified: needs the studio window (offscreen run of the File menu and the Library panel); the Library panel (`panels.cpp`) may open workspaces, not traced.
- What would verify it: an offscreen test that creates nine workspaces through the wizard and tries to reopen the first one with keyboard commands only; or a grep/trace of every `attachWorkspace` caller (mainwindow.cpp:129, quick_start_wizard.cpp:278, start_screen.cpp:287 found so far).

### L8-02 `midigenesis_studio.exe --smoke-test` returned in 0.6 s with no output
- Suspicion: under offscreen with the scratch profile the smoke test exited 0 in 0.6 s and printed nothing; the build guide relies on it in check_package.py --launch.
- Why not verified: no reference timing; the smoke path may legitimately be that fast.
- What would verify it: compare with the CTest smoke test's duration and log on the same copy.

### L8-03 Default cost exposure after Connect Claude is not stated in the quickstart
- Suspicion: the quickstart says use "is billed to your key" and that "the spend limit of your connection still applies", but not what that limit is by default, that the newest Opus model is chosen, or that cost reads "unknown" until the user enters prices (provider-operations.md "Cost and rate budget"; automatic parameters list 50 requests and 2,000,000 tokens per session for Claude). Whether a money cap exists by default after the one-step connect was not traced.
- Why not verified: needs the connect flow (key, network) or a deeper trace of ai_connection.cpp and the budget defaults.
- What would verify it: test_connect_claude_dialog with a fake key and a stub transport, reading the budget limits installed after Connect.

## First-run path (item 4-6 of the task)

What a first-time user needs, and where the docs stand:

| Topic | Covered? | Where / gap |
|---|---|---|
| How to install | partly | No release or installer exists (README: distribution on hold, OD-4). The only path is building from source with Visual Studio, CMake and Qt (README quick start, build.md); `cmake --install` and the ZIP are described for developers; the installed tree lacks two programs (F8-04). |
| Where projects are saved | no | F8-13 (Documents\MidiGenesis\<title> by default; not stated). workspace-format.md explains the folder format but not the default location. |
| How to recover after a crash | wrong on the page users look at | F8-03; the right text is in workspace-format.md "After a crash". |
| Offline versus online, consent | yes | quickstart steps 3-4, ai-composer.md "Consent", privacy-security.md; clear and consistent, except the panel naming (F8-10) and the outdated api-mcp-setup flow (F8-07). |
| Costs | partly | ai-composer.md "Cost" is clear about own prices and estimates; the only numbers given are stale estimates (F8-02); defaults after Connect not stated (L8-03). |
| Uninstall, update, moving a song to another PC | partly | portable archive is documented (workspace-format.md); no uninstall or update section anywhere. |

Missing docs a user would need: a single "Start here" page for a person who has not built software (today README, docs/README.md, quickstart.md and tutorial.md all compete as the start); "where is my song and how do I open it again"; uninstall and update; a troubleshooting section for song workspaces (lock held by another program, exit 7, `health`, read-only open, stale lock after a crash).

Is there one clear path from install to the first song? No. Friction points, worst first:
1. No installable build: a musician must install Visual Studio, CMake and Qt and build before anything else (README quick start is a build recipe).
2. Three competing starting pages: README quick start (CLI and the classic "Generate > Compose..." menu), tutorial.md (CLI) and quickstart.md (AI-first studio); none says "start here if you just want a song".
3. The AI-first path needs an Anthropic key or a running LM Studio model; the offline path is one paragraph at the end of the quickstart.
4. After the first song: no statement of where it is saved or how to reopen it (F8-13, L8-01).
5. Crash recovery guidance is wrong in Troubleshooting (F8-03).
6. Cost figures are stale and defaults unstated (F8-02, L8-03).
7. Panel names differ between guides, messages and the window (F8-10); four quickstart screens have no picture (F8-20).
8. CLI paper cuts when following guides literally: compose without create breaks the folder (F8-01), midi-export needs an existing folder (F8-05), sample paths (F8-06).

## Environment notes
- Programs: out/rp178/bin copies (Release 04c1082c) with `/c/Qt/6.11.1/msvc2022_64/bin` on PATH; APPDATA, LOCALAPPDATA, USERPROFILE, HOME, TEMP and TMP pointed at out/rp178/area8/profile/; all runs under `timeout 120`; no run hit the limit.
- Studio window not started except `--smoke-test` and the Qt test programs, all with `QT_QPA_PLATFORM=offscreen`. mg_studio_tests writes nothing to stdout in this environment; results were read with `-o FILE,txt`.
- Not exercisable: every provider flow (Connect Claude, LM Studio, consent dialog with a real provider, real runs in provider-operations.md), build and install steps (no building), DAW import.
- Working files (generated MIDI, bundles, workspaces, link checker links.py) are under out/rp178/area8/; the folders wsout/song1, e_compose and e_alb hold the broken workspaces of F8-01.
