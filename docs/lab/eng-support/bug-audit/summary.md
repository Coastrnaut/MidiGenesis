# RP-178 end-user bug and usability audit: summary

Owner request (2026-12-04): "check through the software and program again for more fixes and bugs, its needs to be easy and fully
tested for end users". Research audit, offline, mock providers only, no product changes. Spec: specs/rp-178-end-user-bug-audit/.
Programs: copies of the main Release build (reports source a77af73-dirty, built 2026-12-04 11:19); source re-checked on
research/paper b12537c8 (main f75e3cb3). Area files: area-1..area-8; lead re-runs: verification.md; brief: BRIEF.md.

## Verified findings by area and severity

| area | blocker | major | minor | polish | total |
|---|---|---|---|---|---|
| 1 first run | 0 | 2 | 6 | 1 | 9 |
| 2 workspace | 1 | 1 | 6 | 1 | 9 |
| 3 MIDI/render | 0 | 5 | 7 | 3 | 15 |
| 4 MGL | 0 | 5 | 10 | 2 | 17 |
| 5 orchestration | 0 | 9 | 3 | 1 | 13 |
| 6 CLI/MCP | 0 | 2 | 11 | 4 | 17 |
| 7 coverage | 0 | 0 | 2 | 0 | 2 |
| 7 (lead, from leads) | 0 | 1 | 0 | 0 | 1 |
| 8 docs | 0 | 4 | 10 | 6 | 20 |
| **all** | 1 | 29 | 55 | 18 | 103 |

F2-03 is merged into F6-02 (same defect) and not counted. F2-04 is counted as minor after the lead correction. All 31 blocker/major
findings were repeated by the lead (run or trace; area 5 by an independent verifier plus a lead spot-check): 29 confirmed, 1 merged (F2-03 into F6-02), 1
downgraded (F2-04 to minor), 0 withdrawn; one major added by the lead from coverage leads (F7-03). See verification.md.

## Blocker and major findings (handed to engineering)

| id | sev | finding | location | placement |
|---|---|---|---|---|
| F1-01 | major | "Compose with AI" silently discards the local-model detection result and opens the Claude key dialog | `src/gui/ai_connection.cpp:559` | new Round 6 id, group A |
| F1-02 | major | Cancelling the real connection flow leaves the session "accepted" and the start screen showing "Connecting to Claude..." forever | `src/gui/ai_connection.cpp:661` | new Round 6 id, group A |
| F2-01 | blocker | Studio closes and drops unsaved edits after the third failed save retry | `src/gui/mainwindow.cpp:1886` | chore now |
| F2-02 | major | Track locks are matched by track name: two tracks with the same name freeze the whole song | `src/orchestration/state.cpp:337` | new Round 6 id, group B |
| F3-01 | major | MIDI import silently drops section markers, so a MidiGenesis song loses its sections after one round trip | `src/midi/smf.cpp:429` | new Round 6 id, group C |
| F3-02 | major | MIDI import drops key changes and any key signature not at tick 0 of track 0, then uses C major without a warning | `src/midi/smf.cpp:395-400` | new Round 6 id, group C |
| F3-03 | major | Modal keys are written as the tonic's MAJOR signature (D dorian → 2 sharps), and re-import turns the song into D major | `src/midi/smf.cpp:306-313` | chore now |
| F3-04 | major | Same-key overlap rewrites and key approximations are silent in every MIDI export except the legacy bundle | `src/cli_ws/ws_cli.cpp:399` | new Round 6 id, group C |
| F3-05 | major | Bank select is written after the program change, so the bank is lost on export; a CC before the program at tick 0 also breaks role detection | `src/midi/smf.cpp:151-153` | chore now |
| F4-01 | major | MCP mgl.validate says ok:true for plans the compiler then refuses | `src/mcp/mgl_tools.cpp:68` | new Round 6 id, group D |
| F4-02 | major | Every validate path accepts PATCH on a track that does not exist; only compile refuses it | `src/mgl/patch.cpp:109` | chore now |
| F4-03 | major | PATCH after the last section silently extends the song past its reported length | `src/mgl/patch.cpp:112-113` | chore now |
| F4-04 | major | PICKUP leaves the pickup bar silent; the "pickup_melody" reference example plays its pickup note on the downbeat | `src/mgl/examples.cpp:91-100` | new Round 6 id, group D |
| F4-05 | major | `mgl format PLAN --out PLAN` overwrites the source and deletes every comment, exit 0 | `src/cli/mgl_cli.cpp:258` | chore now |
| F5-01 | major | Cancelling an AI plan request poisons the shared provider chain: every later AI request is refused until restart | `src/ai/budget.cpp:226` | new Round 6 id, group E |
| F5-02 | major | Composer session Cancel does not stop the request in flight; closing the window waits for it | `src/gui/composer_session.cpp:361` | new Round 6 id, group E |
| F5-03 | major | Role answers that arrive after 60 s are discarded although the provider timeout is 120-300 s | `src/orchestration/role.cpp:398 and :65` | new Round 6 id, group E |
| F5-04 | major | The "Session cost limit" set in Provider Studio does not limit AI composition | `src/gui/mainwindow.cpp:404` | new Round 6 id, group F |
| F5-05 | major | Cost and tokens panel says "Nothing has been spent" after real provider work | `src/gui/cost_token_panel.cpp:180` | new Round 6 id, group F |
| F5-06 | major | Composer-session provider requests outside the durable tool loop are not journaled (no save-first, no pause on save failure, nothing to recover on reopen) | `src/orchestration/role.cpp:388` | new Round 6 id, group F |
| F5-07 | major | Run controls "Promote draft" replaces main with the draft and silently drops edits made on main since the draft forked | `src/orchestration/collaborative_mode.cpp:222` | new Round 6 id, group G |
| F5-08 | major | Approving any composer-session change records the session's provider as its author, even for offline-made changes | `src/gui/composer_session.cpp:407` | new Round 6 id, group G |
| F5-09 | major | `midigenesis_ws compose --rounds N` never runs a revision round; the reason is hidden | `src/cli_ws/ws_cli.cpp:1390` | new Round 6 id, group G |
| F6-01 | major | A value-less option is taken as the literal value "true" (file named `true`, title "true") | `src/cli/main.cpp:56` | chore now |
| F6-02 | major | Misspelled or unknown options are silently ignored (legacy CLI and most midigenesis_ws commands) | `src/cli/main.cpp:50-61 and every `cmd*`` | chore now |
| F8-01 | major | `midigenesis_ws compose` (and `album set`) on a new or empty folder leaves a broken workspace that `create` then refuses | `src/cli_ws/ws_cli.cpp:422` | chore now |
| F8-02 | major | The song cost estimate in the song-and-album guide is about 4 to 9 times lower than the recorded real run, and the guide says no real run exists | `docs/guides/song-and-album.md:230` | chore now |
| F8-03 | major | Troubleshooting tells users after a crash that the studio cannot recover their work, and does not describe workspace recovery at all | `docs/guides/troubleshooting.md, section "Recovery journal"` | chore now |
| F8-04 | major | The installed package lacks `midigenesis_ws_mcp` and `midigenesis_visualhost`, which the guides tell users to run | `cmake/MidiGenesisInstall.cmake:12` | chore now |
| F7-03 | major | File > New in a song workspace commits an empty song to main without asking (lead finding from L7-01) | `src/gui/mainwindow.cpp:648` | chore now |

Round 6 id groups (accepted 2026-12-04 as MG-828..MG-834, R6-252..R6-258; group H, test-suite honesty, is MG-835 / R6-259): A start-screen connection flow (F1-01, F1-02); B lock identity by track id, not name (F2-02);
C MIDI import/export fidelity and one export report for every MIDI path (F3-01, F3-02, F3-04; F3-04 is a gap in passed MG-648,
so a new id, not a reopen); D MGL validate parity across CLI/MCP and PICKUP placement (F4-01, F4-04); E provider cancel and
timeouts (F5-01, F5-02, F5-03); F budgets, cost panel and request journal for every AI path (F5-04, F5-05, F5-06); G draft
promotion merge, provenance per approval, compose rounds (F5-07, F5-08, F5-09).

## Minor and polish findings

| id | sev | finding | placement |
|---|---|---|---|
| F1-03 | minor | Start-screen fallback announcement is not raised to assistive technology (File > Connect AI is) | minor batch (chore list per area) |
| F1-04 | minor | File menu mnemonic Alt+R is used twice ("Sta&rt screen..." and "&Restore Backup as New Workspace...") | minor batch (chore list per area) |
| F1-05 | minor | Key shape check accepts any 20+ printable characters, so a wrong secret (another provider's key, a URL) is sent to api.anthropic.com | minor batch (chore list per area) |
| F1-06 | minor | "This key can use no Claude models" and malformed model lists are announced as "could not be reached ... check the connection" | minor batch (chore list per area) |
| F1-07 | minor | Choosing "Compose offline" is reversed by the next AI action without any announcement | minor batch (chore list per area) |
| F1-08 | minor | The studio cannot start on a separate or empty profile; settings are in the registry and AppLocalData regardless of environment | minor batch (chore list per area) |
| F1-09 | polish | The AI choice says "nothing is contacted until you accept" but pressing it is the acceptance | minor batch (chore list per area) |
| F2-04 | minor | No command-line way to back up, archive or restore a song, although the CLI's own advice says to restore a backup | chore now |
| F2-05 | minor | Exit codes disagree with the documented table: refusals and parse errors exit 3 (I/O) | covered: MG-662 (unified exit table for the `studio` family;  |
| F2-06 | minor | Lock refusals for deleting or renaming locked material give a misleading reason | minor batch (chore list per area) |
| F2-07 | minor | A killed compose leaves unlabeled half-finished draft branches and `info` does not say the session was interrupted | minor batch (chore list per area) |
| F2-08 | minor | Export writes MIDI bytes into a file named .mgproj (format and extension disagree) | minor batch (chore list per area) |
| F2-09 | minor | The `command` request format is not documented for users; errors do not list valid values | minor batch (chore list per area) |
| F2-10 | polish | Small CLI wording and shape inconsistencies | minor batch (chore list per area) |
| F3-06 | minor | A JSON export cannot be imported again; the error talks about an MGL plan | minor batch (chore list per area) |
| F3-07 | minor | The studio window cannot import a MIDI file | minor batch (chore list per area) |
| F3-08 | minor | Legacy CLI commands that read a .mid drop SysEx, lyrics and unmatched note-offs without any warning | minor batch (chore list per area) |
| F3-09 | minor | Implausible SMF values are accepted silently (absurd tempo, zero/invalid meter, 139,811-bar song) | minor batch (chore list per area) |
| F3-10 | minor | `midigenesis render` overwrites an existing file without asking and writes WAV bytes into any extension; `ws export --format mid` writes MIDI into a .json name | minor batch (chore list per area) |
| F3-11 | minor | SoundFont approval can survive a file change (fingerprint cache keyed on size + mtime); its test is flaky | minor batch (chore list per area) |
| F3-12 | minor | A missing End Of Track refuses the whole file although every note is intact | minor batch (chore list per area) |
| F3-13 | polish | Import and render error messages are developer jargon without the numbers a user needs | minor batch (chore list per area) |
| F3-14 | polish | Imported MIDI songs are titled "Untitled" even when the file has a name | minor batch (chore list per area) |
| F3-15 | polish | Export folder and conflict behaviour differ between the export commands | minor batch (chore list per area) |
| F4-06 | minor | MCP diagnostics drop the fix hint the CLI and studio show | minor batch (chore list per area) |
| F4-07 | minor | `midigenesis_ws import --format mgl` errors have no line:column and no hint, and stop at 5 without saying so | minor batch (chore list per area) |
| F4-08 | minor | MCP mgl.lint returns ok:true for plans that fail validation | minor batch (chore list per area) |
| F4-09 | minor | Semantic and arrangement errors always point to column 1 of the statement, not the offending word | covered: MG-735 (the census measures the locator quality Q2;  |
| F4-10 | minor | The same lex failure exits 4 or 5 depending on how many errors it produces | minor batch (chore list per area) |
| F4-11 | minor | Unicode sharp/flat signs give a generic hint and cascade errors | minor batch (chore list per area) |
| F4-12 | minor | Duplicate diagnostics: the same problem reported twice under different codes, severities or counts | minor batch (chore list per area) |
| F4-13 | minor | A header-only plan validates, compiles, imports and is stored as an empty song with exit 0 | minor batch (chore list per area) |
| F4-14 | minor | Decompile of a compiled pickup plan fails | minor batch (chore list per area) |
| F4-15 | minor | The guide examples given to models trigger lint warnings | minor batch (chore list per area) |
| F4-16 | polish | Flats written in the plan are printed as sharps | minor batch (chore list per area) |
| F4-17 | polish | CLI usage and file messages do not match the guide | minor batch (chore list per area) |
| F5-10 | minor | AI flow treats refusal, malformed output and timeout alike as "AI planning is not available ... fix the connection" | minor batch (chore list per area) |
| F5-11 | minor | Composer session headline names the provider when the roles actually ran offline | minor batch (chore list per area) |
| F5-12 | minor | Session token usage undercounts unreported usage and hides "(not reported)" once any call reported | minor batch (chore list per area) |
| F5-13 | polish | compose output points to the studio for approval although `promote` exists, and the default title names seven tracks for a five-track song | minor batch (chore list per area) |
| F6-03 | minor | `midigenesis_studio.exe --help` / `--version` print nothing and start the full studio | minor batch (chore list per area) |
| F6-04 | minor | Help conventions differ across the five programs (exit code, stream, accepted spellings) | minor batch (chore list per area) |
| F6-05 | minor | `midigenesis_mcp --version --json` ignores `--json` | covered: adjacent: MG-645 (provenance) did not reach this pro |
| F6-06 | minor | ws_mcp permission refusal names the wrong program and flag | minor batch (chore list per area) |
| F6-07 | minor | ws_mcp lists `song.propose` and `song.compose_draft` without `--grant-propose`, contrary to its usage and guide | minor batch (chore list per area) |
| F6-08 | minor | Compose tempo range: CLI and MCP schema promise 20..400 BPM, the engine refuses outside 40..200 | minor batch (chore list per area) |
| F6-09 | minor | midigenesis_ws numbers are parsed loosely: `--seed -1` wraps to 18446744073709551615, `--limit 5abc` accepted | minor batch (chore list per area) |
| F6-10 | minor | Legacy CLI exit codes for bad input disagree with its own table; a typo in `--weights` exits 0 | minor batch (chore list per area) |
| F6-11 | minor | Legacy usage errors dump the full 25-line usage on stdout without saying what is wrong | minor batch (chore list per area) |
| F6-12 | minor | midigenesis_ws with `--json`: usage errors give no JSON | minor batch (chore list per area) |
| F6-13 | minor | MCP `mgl.validate` drops the fix hints that `midigenesis mgl validate` prints | minor batch (chore list per area) |
| F6-14 | polish | MCP tool errors repeat the message under a "(root):" line | minor batch (chore list per area) |
| F6-15 | polish | MCP hosts call a value-less option an "unknown argument" | minor batch (chore list per area) |
| F6-16 | polish | midigenesis_ws `import` of a missing extension-less path says "cannot tell the source format" | minor batch (chore list per area) |
| F6-17 | polish | `compose` "next" text sends the user to the studio although the CLI can promote | minor batch (chore list per area) |
| F7-01 | minor | CLI error-path tests pass on any non-zero exit, so the documented exit codes are not pinned | minor batch (chore list per area) |
| F7-02 | minor | Approval-flow tests skip instead of failing when the fixture stages no change | minor batch (chore list per area) |
| F8-05 | minor | `midigenesis midi-export song.mid --dir out/song1` (song-and-album S8) fails when the folder does not exist, unlike `export` | minor batch (chore list per area) |
| F8-06 | minor | The song-and-album guide uses `samples/morning_canon.mgl`, a path that does not exist for a user | minor batch (chore list per area) |
| F8-07 | minor | api-mcp-setup.md lists shipped features as "not available yet" and describes a setup path the studio no longer leads with | minor batch (chore list per area) |
| F8-08 | minor | song-and-album.md "Not yet available" lists six features that have passed | minor batch (chore list per area) |
| F8-09 | minor | README status table says Round 6 is "planned but not active" two paragraphs after saying it is active | covered: MG-650 (residual not caught by its check) |
| F8-10 | minor | Guides and in-app messages send users to "the Models panel", which the default studio shows as "AI providers > Setup" | minor batch (chore list per area) |
| F8-11 | minor | Troubleshooting exit-code table quotes a message the CLI no longer prints and points to the wrong command for presets | minor batch (chore list per area) |
| F8-12 | minor | Troubleshooting says the studio never adds songs to the library; it does on save and export | minor batch (chore list per area) |
| F8-13 | minor | No guide tells a first-time user where the studio saves a new song or how to reopen it | minor batch (chore list per area) |
| F8-14 | polish | workspace-cli.md album table omits `album metrics` | minor batch (chore list per area) |
| F8-15 | polish | `midigenesis_ws compose --preset pop` titles a 24-bar five-track song "Five-minute seven-track study" | minor batch (chore list per area) |
| F8-16 | polish | tutorial.md Part 2 names the Studio 2.0 areas with their Round 3 names | minor batch (chore list per area) |
| F8-17 | polish | Tutorial and song-and-album examples hide lines the CLI prints first | covered: MG-648 for the report content (the on-screen volume  |
| F8-18 | minor | `midigenesis mgl validate --lint` prints two contradictory warning counts | minor batch (chore list per area) |
| F8-19 | polish | `midigenesis_studio.exe` has no --help or --version and its start options are not documented for users | minor batch (chore list per area) |
| F8-20 | polish | Quickstart still shows "Screenshot pending (MG-609)" on four steps and pre-Round-4 captures on four more | minor batch (chore list per area) |

## End-user test coverage (area 7)

118 flows (W7-01..W7-118): 99 covered, 15 partial, 4 none (W7-101 is a studio album feature that does not exist yet).
17 studio menu actions are referenced by no test; 17 covered flows run only against scripted AI connections or mock MIDI
devices. All 185 studio test programs ran offscreen: 1187 passed, 0 failed, 2 skipped (intentional screenshot runs). Every
partial/none flow has a proposed test in area-7-coverage.md. Top gaps: W7-58 File > New in a workspace (now F7-03), W7-57 File >
New with unsaved changes, W7-73 close-after-failed-save dialog wording (F2-01), W7-20 approve then Undo end to end, W7-44 AI
Regenerate/Vary/Revise from the main window. Suite defects: F7-01 CLI error tests accept any non-zero exit; F7-02 approval
tests skip instead of fail. Lead L7-04: 557 PASS_REGULAR_EXPRESSION settings make CTest ignore the exit code.

The happy paths in the guides are mostly tested; the failure and edge paths are not. The 117 flows the other seven area
auditors walked (mostly error, recovery and edge paths) are 45 covered, 56 partial, 14 none and 2 recorded otherwise
(verification.md, coverage addendum, with a proposed test per gap). "Fully tested for end users" therefore needs tests for
the failure paths first: the full suite passes (1187 studio tests, 0 failed) while all 30 blocker/major findings are present, so no existing test catches any of them.

## Leads not verified (28)

- L1-01 Enter anywhere on the start screen (except the recent list) accepts AI
- L1-02 Connecting silently changes the person's network mode
- L1-03 Corrupt or unreadable settings reset AI configuration without telling the person
- L1-04 A failed key check leaves no consent record of the contact that happened
- L2-01 Tempo and key changes are allowed while tracks are locked
- L2-02 Studio `--workspace` on a missing or mistyped folder silently creates a new empty song
- L2-03 A pending edit refused at close is dropped with no message
- L2-04 Library entry for two copies of one song mixes their facts
- L3-01 `midigenesis analyze` scores a one-note imported file 1.0 with the hard gate passed
- L3-02 FluidSynth: tracks that share a MIDI channel play with the last track's program
- L3-03 SoundFont paths with non-ASCII characters
- L3-04 Overlapping same-pitch notes are paired first-in-first-out on import
- L3-05 `midigenesis --help` prints the usage and exits 2
- L4-01 Studio MGL editor shows the fix hint only as a tooltip
- L4-02 MCP source limit (256 KiB) is a quarter of the CLI/import limit (1 MiB); empty source gives a schema error
- L4-03 Lint theme rules ignore PICKUP offsets
- L5-01 Tool proposals staged by a tool loop that then fails still go to review
- L5-02 Offline compose candidates are authored "agent:lead"
- L6-01 `--grant-merge` accepts a branch that does not exist or looks like a path
- L6-02 `midigenesis_ws command --request -` with stdin that never closes
- L6-03 Decompiled tempo shows floating-point noise
- L7-01 File > New on an attached song workspace commits an empty score
- L7-02 The shutdown-failure prompt reuses the "Unsaved changes" box
- L7-03 No studio path to open a workspace folder
- L7-04 `PASS_REGULAR_EXPRESSION` tests ignore the exit code
- L8-01 Reopening a song workspace that is no longer in the recent list
- L8-02 `midigenesis_studio.exe --smoke-test` returned in 0.6 s with no output
- L8-03 Default cost exposure after Connect Claude is not stated in the quickstart

## "Easy for end users" (area 8)

There is no single path from install to the first song: no installable build, three pages compete as the start, and no guide
says where a song is saved or how to reopen it. Fixing F8-01..F8-04 plus one "first song in 5 minutes" page is the cheapest gain.

## Handoff record

| date | what | to | placement | engineering reply |
|---|---|---|---|---|
| 2026-12-04 | studio `--help` opens the window (area 6, F6 studio help) | engineering session | chore now | queued as chore/studio-help-flag (merged into the same change: `--version`, unknown option exit 2) |
| 2026-12-04 | studio has no separate profile (F1-08) | engineering session | chore now | folded into chore/studio-help-flag (`--profile DIR`, MIDIGENESIS_PROFILE) |
| 2026-12-04 | F2-01, F7-03, F2-04 | engineering session | chore now | accepted: chore/rp178-studio-close-new (running) |
| 2026-12-04 | F3-03, F3-05 (+ OPP-14 no invented key/tempo) | engineering session | chore now | accepted: chore/rp178-smf-export (running; replaces chore/smf-no-invented-key-tempo) |
| 2026-12-04 | F6-01, F6-02 (+F2-03) | engineering session | chore now | accepted: chore/rp178-cli-options (queued) |
| 2026-12-04 | F4-02, F4-03, F4-05 | engineering session | chore now | accepted: chore/rp178-mgl-validate (queued) |
| 2026-12-04 | F8-01 | engineering session | chore now | accepted: chore/rp178-ws-failed-create (queued) |
| 2026-12-04 | F8-02, F8-03, F8-04 | engineering session | chore now | accepted: chore/rp178-docs-install (queued) |
| 2026-12-04 | 73 minor/polish | engineering session | chore list per area | accepted: chore/rp178-area-N-minor (after the chores above) |
| 2026-12-04 | group A: F1-01, F1-02 | engineering session | new Round 6 id | MG-828 / R6-252 (provisional; scheduled first) |
| 2026-12-04 | group B: F2-02 | engineering session | new Round 6 id | MG-829 / R6-253 |
| 2026-12-04 | group C: F3-01, F3-02, F3-04 | engineering session | new Round 6 id | MG-830 / R6-254 (extends passed MG-648, not a reopen) |
| 2026-12-04 | group D: F4-01, F4-04 | engineering session | new Round 6 id | MG-831 / R6-255 |
| 2026-12-04 | group E: F5-01, F5-02, F5-03 | engineering session | new Round 6 id | MG-832 / R6-256 (scheduled first) |
| 2026-12-04 | group F: F5-04, F5-05, F5-06 | engineering session | new Round 6 id | MG-833 / R6-257 (scheduled first) |
| 2026-12-04 | group G: F5-07, F5-08, F5-09 | engineering session | new Round 6 id | MG-834 / R6-258 |
| 2026-12-04 | group H: F7-01, F7-02, L7-04, failure-path coverage gaps | engineering session | new Round 6 id | MG-835 / R6-259 |
