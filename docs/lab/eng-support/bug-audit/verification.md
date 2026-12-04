# RP-178 lead verification (FR-005, FR-006)

Lead re-runs and traces of every blocker/major finding; programs from out/rp178/bin (copied 2026-12-04 from the
main Release build; the programs report source 46d75dd-dirty, see summary), Qt 6.11.1 on PATH, scratch dir
out/rp178/lead. Source traces on research/paper 78e708ea (main 7ab065e2 merged). Dedup: grep of
docs/lab/engineering/rounds/round6/round6-plan.md, docs/lab/engineering/rounds/round7/backlog.md and the four chores
(plus chore/studio-help-flag queued 2026-12-04).

| finding | lead check | outcome | dedup |
|---|---|---|---|
| F6-01 option without value read as "true" | run: `midigenesis generate --out` → `wrote true bars=160 ...`, rc 0, file `true` (59,182 bytes); `midigenesis_ws create W --title` → rc 0, `info W` shows `title true` | confirmed (major) | new |
| F6-02 unknown options silently ignored | run: `midigenesis generate --tempoo 200 --out t.mid` → rc 0, tempo meta event 128.0 BPM (the default), no warning | confirmed (major) | new (MG-767 covers exit classes of the new `studio auto` group only) |
| F1-01 local detection result discarded | trace: src/gui/ai_connection.cpp:559-562 `onDetected`: any state other than Found calls `openClaude()`; `r.detail` is never read | confirmed (major) | new |
| F1-02 cancel leaves session Accepted | trace: ai_connection.cpp:549 accepts the local target and :603 the Claude target before the dialog; `cancelled()` (:659-663) restores nothing; start_screen.cpp:228-231 only refreshes, so `connectionStateText(Accepted, ...)` shows "Connecting to ..." | confirmed (major) | new |
| F3-01 section markers dropped on import | run (own file `kc.mid`, markers "intro"/"verse" on track 0): `midigenesis_ws import kc.mid --into i1 --json` → `"warnings": [], "dropped": []`; re-export has no FF 06 event | confirmed (major) | new |
| F3-02 key changes / non-track-0 keys dropped | run (same file, C major at 0 and D major at tick 1920): re-export holds only `FF 59 00 00` at tick 0; no warning | confirmed (major) | new; adjacent to chore "SMF invented key/tempo" (which covers files with no key) |
| F3-03 modal key written as tonic major | run: `midigenesis generate --seed 3 --key D:dorian --out dor.mid` → key signature `FF 59 02 00` (D major) | confirmed (major) | new; MG-648 lists it only in the bundle report |
| F3-04 overlap rewrites silent outside the bundle export | run (own file `ov.mid`, two same-pitch C4 notes at 0-480 and 240-720): `ws import` → `"warnings": []`; `ws export` prints only `exported version #2 ...`; output note-off at tick 239 (first note shortened from 480 to 239) | confirmed (major) | gap in passed MG-648 ("no export silently drops"): new id, not a reopen |
| F3-05 bank select after program change | run (own file: `B0 00 00, B0 20 01, C0 21` at tick 0): re-export order `C0 00, C0 21, B0 00 00, B0 20 01` | confirmed (major) | new |
| F4-01 MCP mgl.validate skips compile-stage checks | run (auditor input `err/huge_sections.mgl`, auditor driver `mcpcmp.py` read first: local stdio only): CLI exit 5 with `error mgl.arr.too_many_tracks`; MCP `ok: true` with the same code only as a warning | confirmed (major) | new (MG-7xx fix-it work, round6-plan line 795, adds fields only) |
| F4-02 PATCH on unknown track passes validate | run: `midigenesis mgl validate err/patch_unknown_track.mgl` → `ok ... warnings=0`, rc 0; `mgl compile` → `error mgl.patch.unknown_track`, rc 5 | confirmed (major) | new |
| F4-03 PATCH past the last section extends the song silently | run: `mgl compile err/patch_past_end.mgl --seed 1` → `bars=4`; decompile → `SECTION ALL 9 BARS` with `NOTE C4 AT BAR 9` | confirmed (major) | new |
| F4-04 PICKUP bar silent; reference example misplaces the pickup | run: compile `ex/model-reference_8.mgl --seed 7` → `METER 1/4` then `METER 4/4 AT BAR 2`, first MELODY note `F4 AT BAR 2` (downbeat), pickup bar empty; compile warns `mgl.compile.theme_loop` only | confirmed (major) | new (MG-766 transition pickups are engine fills, not PICKUP) |
| F4-05 `mgl format --out` over the source deletes comments, rc 0 | run: copy of `ex/grammar_1.mgl` (1 `//` line); `mgl format inplace.mgl --out inplace.mgl` → note `mgl.fmt.comments_dropped: 2 comments`, rc 0; afterwards 0 comment lines | confirmed (major; kept major: plan content intact, loss limited to comments, note printed) | new |
| F2-01 studio closes after the third failed save retry | trace: src/gui/mainwindow.cpp:1886-1897: the retry loop runs at most 3 times and then falls through to `saveLayout(); e->accept();` even when `st` is still failed; the close dialog (mainwindow.cpp:615-617) labels retry/close-anyway as Save/Discard; attached documents write no journal (document.cpp:478 `if (ws_) return okStatus();`) and `dirty()` is `autosave->hasPending()` (document.cpp:99), so edits not yet committed are lost | confirmed (blocker: data loss) | new |
| F2-02 locks matched by track name | run (own file `dup2.mid`, two tracks named Piano; auditor driver drvlib.py/drv4.py read first: local subprocess only): lock tracks[1] → ok; edit a note of unlocked tracks[0] → exit 7 `ws.service.locked ... track:Piano`; src/orchestration/state.cpp:337 finds tracks by name | confirmed (major) | new |
| F2-03 unknown options ignored (ws) | same defect as F6-02 (ws_cli.cpp:66 option parser); `export --brach idea` exporting main is the sharpest user case | merged into F6-02 (major) | F6-02 |
| F2-04 no CLI backup/restore although the CLI advises it | trace: ws_cli.cpp:285-286 advice "restore a backup or archive into a new workspace"; `midigenesis_ws --help` lists no backup, archive or restore command. Correction on re-check: the studio has File > Back Up Now (mainwindow.cpp:676) and File > Restore Backup as New Workspace (mainwindow.cpp:688), so the advised recovery exists, only not in the CLI and the CLI text does not name it | downgraded to minor (CLI-only gap; advice should name the studio command or a CLI `restore` should be added) | new |
| F8-01 compose/album set on an empty folder leaves an unusable half-workspace | run: `mkdir nf2; midigenesis_ws compose nf2` → `error: ws.service.no_workspace`, rc 3, but `nf2` now holds workspace.lock and workspace.sqlite; `create nf2 --title T` → `ws.cli.exists ... (nothing was changed)`, rc 7; `info nf2` → error text but rc 0; `health nf2` → `can save yes`. (A folder that does not exist gives a clean `ws.lock.dir` error and leaves nothing.) | confirmed (major) | new |
| F8-02 cost estimate 4-9x below the recorded run | trace: docs/guides/song-and-album.md:234 "about 0.10 to 0.25 USD" per song versus .autonomy/evidence/MG-642/real-song/summary.json `campaign_totals.claude`: 6 requests, `known_cost_usd` 0.93228 | confirmed (major: users plan spend on it) | new |
| F8-03 troubleshooting says the studio cannot recover after a crash | trace: docs/guides/troubleshooting.md:62-64 ("does not offer the *Recover* prompt at startup") versus src/gui/mainwindow.cpp:206-208 (startup `checkRecovery()`) and :104-122 (workspace "Recover song" prompt) | confirmed (major: users told their work is gone) | new |
| F8-04 installed package lacks two programs the guides use | trace: cmake/MidiGenesisInstall.cmake names no `midigenesis_ws_mcp` or `midigenesis_visualhost` (grep 0 hits); docs/guides/song-and-album.md:218 tells users to run `midigenesis_ws_mcp` | confirmed (major) | new |
| F5-01 cancel leaves the provider chain cancelled | independent verifier trace: ai_song_flow.cpp:405-407 → cached chain (ai_connection.cpp:245, 280-285) → budget.cpp:228 `cancelled_ = true`; nothing clears it, so budget.cpp:343 refuses every later plan, role and context request until reconnect (`configurationChanged`, ai_connection.cpp:207/221); lead spot-check of budget.cpp:228/343 agrees | confirmed (major) | new |
| F5-02 composer Cancel does not stop the sent request | verifier trace: composer_session.cpp:361-374 sets only the coordinator flag (coordinator.h:164); `ProviderBinding` (cancellation.cpp:84) has no GUI caller; destructor waits on the watcher (:104-107); timeouts 120 s Claude (claude.h:30), 300 s LM Studio (llm.h:32) | confirmed (major) | new |
| F5-03 role answers after 60 s discarded | verifier trace: role.h:44 `maxMillis = 60000` never overridden (coordinator.cpp:420-457); ok answers dropped at role.cpp:398 and :65-70 after tokens are counted | confirmed (major: paid answers lost) | new |
| F5-04 Provider Studio session limits not applied to composer | verifier trace: `budgetLimitsFor`/`priceTableFor` used only in provider_studio.cpp:539/580; composer supplier (mainwindow.cpp:404-447) passes none, factory defaults unlimited (provider_factory.cpp:182-186) | confirmed (major) | new |
| F5-05 cost panel says nothing spent | verifier trace: only batch_campaign.cpp:589 opens `ProviderBudgetLedger`; cost_token_panel.cpp:180 prints "Nothing has been spent through MidiGenesis" | confirmed (major) | new |
| F5-06 single-request role calls not journalled before send | verifier trace: durable path only when `cfg.tools && runner && origin_=="plan" && durableSession_` (composer_session.cpp:332); role.cpp:388 has no intent record | confirmed (major: owner rule "save prompts before requests") | new |
| F5-07 studio Promote replaces main without merge | verifier trace: collaborative_mode.cpp:212-228 commits the whole draft as a Merge against main's token; service.cpp:471-500 checks parents and staleness only; CLI `promote` merges | confirmed (major: later main edits dropped) | new |
| F5-08 approvals credited to the session provider | verifier trace: composer_session.cpp:407 passes session-wide profile/model; `SessionProposal` (coordinator.h:101-113) has no provenance | confirmed (major: provenance rule) | new |
| F5-09 `compose --rounds N` never runs a round | verifier re-run: `compose --rounds 2 --seed 7` and three other input sets with `--rounds 3` → `critique_stop: no_candidate`, 0 review jobs, no draft; stop detail not printed (ws_cli.cpp:1378-1393; full_song_workflow.cpp:437) | confirmed (major) | new |
| F7-03 (lead finding from L7-01/W7-57/W7-58) File > New in a song workspace commits an empty song to main without asking | trace: src/gui/mainwindow.cpp:648 `actionNew` → `doc_->setComposition(Composition{}, "New")` → src/gui/document.cpp:354-357 `if (ws_) { commitEdit(c, label, nullptr); return; }`: an attached document commits an empty composition as a new main revision; no confirmation in either mode (file mode pushes to undo history, so Undo recovers there) | confirmed (major: main head becomes an empty song; earlier revisions stay in history) | new |

## Notes
- The programs in out/rp178/bin report source `46d75dd-dirty` (area 6), not 04c1082c as the brief assumed (04c1082c was main's
  head when the build finished). Every confirmed finding above was re-checked against the current source on research/paper
  78e708ea (main 7ab065e2) by file:line; no finding is fixed on current main.
- Correction: F2-04 was first recorded as "no studio command restores a backup"; the studio has File > Restore Backup as New
  Workspace (mainwindow.cpp:688), so the finding is downgraded to minor (CLI-only gap).

## Coverage addendum (T014): flows walked in areas 1-6 and 8

117 flows walked in the other areas: 45 covered, 56 partial, 14 none, 2 other (status written differently). The partial and none flows follow, each with the area auditor's proposed test; they complement area 7's 118 doc-derived flows (overlap not removed).

| flow | what | coverage | proposed test (from the area file) |
|---|---|---|---|
| W1-02 | Start screen "Compose with AI (recommended)", the online offer | partial | test_start_screen::aiJourneyWithinThreeActions; test_ai_connection_e2e::claudeJourney, localJourney (7/7 pass); proposed: real-flow cancel test (F1-02) |
| W1-04 | Announced fallback when the connection fails | partial | test_start_screen::failingFlowAnnouncesAndStays, unavailableFlowAnnounces; test_ai_connection_e2e::claudeFailureFallsBackOffline; proposed: F1-03 |
| W1-06 | Malformed key error messages | partial | test_connect_claude_dialog::malformedKeySendsNothing; proposed: F1-05 |
| W1-07 | LM Studio auto-detect with no server running (no server started) | partial | mg_qt_tests test_local_detect (27/27 pass); proposed: F1-01 |
| W1-09 | Switching back to offline (start screen, after AI use) | partial | test_start_screen::offlineJourneyOneAction; proposed: F1-07 |
| W1-11 | Corrupt settings | partial | proposed: L1-03 |
| W1-13 | Keyboard-only operation and accessible names on the start screen | partial | test_start_screen::accessibleNamesAndTabOrder; test_first_run_accessibility (8/8 pass); proposed: F1-04 |
| W2-04 | export: refuse overwrite without --overwrite, refuse inside the workspace (case and `..` variants), missing fo | partial | test_ws_cli; proposed: format/extension mismatch (F2-08) |
| W2-06 | locks: edit / add / delete / mute / rename on a locked track and a locked note | partial | region_locks_check, section_lock_notes_check; proposed: duplicate track names (F2-02) |
| W2-08 | undo / redo / restore through `revision.restore` (durable stacks), redo past the top, bogus target | partial | core.workspace_service_standalone; proposed: exit codes (F2-05) |
| W2-10 | compose (rounds 1) then reopen, history, re-compose | partial | workspace_cli.cmake compose tests; proposed: killed compose (F2-07) |
| W2-13 | interrupted writes: compose killed (SIGKILL) at 0.5 / 1.2 / 2.0 / 2.8 s; reopen, validate, health, re-run | partial | test_workspace_crash, test_workspace_powerloss; proposed: F2-07 |
| W2-15 | paths with spaces and non-ASCII (create, import, history, export, validate, health) | none | proposed: ws_cli test with `sp ace/Ünïcødé 曲` paths |
| W2-16 | unknown and misspelled options on every subcommand | none | proposed: F2-03 acceptance test |
| W2-18 | studio close with pending edits after a failed save (retry / close anyway / cancel) | partial | test_studio_shutdown covers cancel and close anyway only; proposed: F2-01 |
| W2-20 | studio opens a CLI-made workspace (`--smoke-test --workspace`), CLI validates afterwards; studio on a missing  | partial | studio smoke CTest; L2-02 |
| W2-21 | backup / archive / restore from the command line | none | F2-04 |
| W3-01 | `midigenesis_ws compose` then `export --format mid | other | yes |
| W3-02 | Re-import the exports with `midigenesis_ws import` (mid, mgproj, json) | partial | core.workspace_legacy_import_check; json one-way (F3-06) |
| W3-03 | Round-trip compare (notes, tempo, meter, key, names, channels, programs, drums ch10, overlaps, zero-length, en | partial | midi.roundtrip_probe_*; markers and key changes are lost (F3-01, F3-02) |
| W3-08 | No tempo, tempo changes, absurd tempo (1 µs/quarter) | partial | no test for implausible tempo (F3-09) |
| W3-09 | 3/4, 7/8, meter change mid-bar, meter 0/1, denominator 2^9 | partial | import.meter_misaligned tested; bad meters silently changed (F3-09) |
| W3-10 | Key signature at tick 0, key change, key on track 2, modal keys | partial | core.r6_export_drop_report (export side only); import side none (F3-02, F3-03) |
| W3-11 | Huge delta (2^28 ticks), 64 and 1000 tracks, SysEx, lyrics/text/markers | partial | test_midi importWarningsNoSilentLoss; markers none (F3-01) |
| W3-13 | Bank select + program change at tick 0 | none | propose `core.smf_bank_select_order` (F3-05) |
| W3-14 | Legacy `render` (oscillator) incl. too long, existing target, missing folder, wrong extension | partial | cli.render; no overwrite/extension test (F3-10) |
| W3-16 | Studio window: import a .mid | none | no studio action exists (F3-07) |
| W3-17 | DAW compatibility doc vs behaviour (docs/guides/daw-compatibility.md) | partial | governance.daw_reaper_reports; doc claim "the rewrite is reported, not silent" holds only for `midigenesis export` (F3-04) |
| W4-02 | Same examples through `mgl compile --seed 7` | partial | proposed: compile every model-reference example and assert pickup/notes placement (F4-04) |
| W4-03 | Same examples through `mgl validate --lint` and `--lint --json` | partial | `mgl_lint_check`; proposed: guide examples lint-clean (F4-15) |
| W4-04 | `mgl format` -> re-parse -> `format --check` -> second format byte-equal -> compiled MIDI byte-equal | partial | mgl_check format cases |
| W4-05 | Canonical JSON form round trip (`format --json`, back to text, compile JSON) | partial | schema/format fixtures |
| W4-07 | Encodings: BOM, CRLF, CR-only, tab indent (columns checked on errors), UTF-16, binary junk, unicode sharp/flat | partial | proposed: unicode accidental hint test (F4-11) |
| W4-08 | Limits: empty file, whitespace only, header only, 2.6 MB file, 2000 sections + 16 tracks, harmony groups neste | partial | `mgl fuzz` (300 iterations, seed 178: exit 0) |
| W4-09 | MCP `midigenesis_mcp`: initialize, tools/list (76 tools), mgl.validate / mgl.lint / mgl.format on all 67 plans | partial | tests/core_standalone/mcp_check.cpp; proposed: CLI/MCP parity test (F4-01) |
| W4-10 | MCP `mgl.compile_candidate` in a session (`--grant candidate.write`, session-only project) | partial | mcp_check |
| W4-11 | `midigenesis_ws_mcp --workspace` tools/list and mgl.validate | partial | same as W4-09 |
| W4-12 | `midigenesis_ws import --format mgl` (ok, errors, BOM, CRLF, empty, header-only, 2.6 MB, binary) | partial | proposed: import diagnostics carry line:column (F4-07) |
| W4-13 | `mgl decompile` of compiled examples, pickup plan and patch-past-end plan | partial | MG-665 decompile tests |
| W4-14 | `mgl format PLAN --out PLAN` / `--out existing`, stdout vs `--out` line endings, usage text | none | proposed: format same-path refusal (F4-05) |
| W4-15 | Studio MGL editor (diagnostic list, underline, hint display, format button) | partial | mg_qt_tests MGL editor cases; see L4-01 |
| W5-01 | `midigenesis_ws compose` offline full song + `--rounds 1..3` critique rounds | partial | compose_route_check, full_song_check, compose_cli_check.py check only that `critique_stop` is non-empty; proposed: cli.compose_rounds_effective (F5-09) |
| W5-03 | Studio AI song flow: ask plan → cancel → ask again | none | test_ai_song_flow (journey, fallbackIsAnnouncedBeforeOffline, accessibleNames: 4 passed offscreen); proposed: gui.ai_flow_cancel_then_retry (F5-01) |
| W5-04 | Composer session Cancel during a provider request; window close during a request | partial | test_composer_session::rejectAndCancel cancels only while the plan awaits approval; test_budget_http cancels a BudgetedProvider once and never sends again |
| W5-05 | Budget exhausted mid-session (calls, tokens, step budget) | partial | coordinator tests cover the step budget; no test checks the status headline or token accounting with unreported usage (F5-11, F5-12) |
| W5-06 | User cost / request / token limits from the Provider Studio panel applied to AI composition | none | test_studio_prefs covers only budgetLimitsFor itself (F5-04) |
| W5-07 | Cost and tokens panel after real provider work | none | provider_budget_check covers the ledger, not its wiring (F5-05) |
| W5-08 | Provider times out / returns malformed JSON / refuses (role single request and tool loop) | partial | role_tool_use_check, resilience tests; the 60 s role time budget vs provider timeouts is untested (F5-03) |
| W5-09 | Save fails while billable work is pending (pause) | partial | workspace_disk_fault_check, fault_autosave_uncertain_check cover RequestJournal::recordIntent; the composer single-request path never reaches it (F5-06) |
| W5-14 | Run controls "Promote draft" into main | partial | test_autonomous_mode / test_collaborative_mode promote onto an unchanged main only (F5-07) |
| W5-15 | Approval provenance of composer-session proposals | none | (F5-08) |
| W6-01 | legacy CLI: no args, `--help`, `-h`, `help`, `/?`, unknown option, `--version [--json]` | partial | presets/aliases_rejects_arguments only; propose `cli.help_exit_zero` |
| W6-02 | legacy `generate`: missing `--out`, value-less `--out`, bad/negative seed, tempo out of range, bad key/form/pr | partial | cli.r6_param_integrity, cli.bad_preset; propose `cli.option_needs_value`, `cli.unknown_option` |
| W6-03 | legacy `validate`/`analyze`/`render`/`catalog`/`presets`/`strategies`/`preview`/`pipeline`/`export` error path | partial | cli.missing_file, cli.analyze_profile_unknown (asserts exit 0) |
| W6-04 | legacy subcommand groups `mgl`, `judge`, `listen`, `adherence` (no args, `--help`, bad subcommand) | partial | mgl tests; none for help streams |
| W6-06 | midigenesis_ws: help/version/unknown, `create`/`info`/`history`/`validate`/`export`/`health`/`import`/`library | partial | tests/workspace_qt/test_ws_cli.cpp, compose_cli_check.py, album_cli_check.py |
| W6-07 | midigenesis_ws `compose` (bad tempo, negative seed, misspelled option, offline compose with `--json`) | partial | compose_cli_check.py; propose `ws.cli.compose_number_parse` |
| W6-08 | midigenesis_ws `--json` on success and on refusal, parsed with `python -I` | partial | usage errors with `--json` not covered |
| W6-09 | studio `--help`, `--version`, `--shell bogus` (offscreen, timeout 20) and src/gui/main.cpp | none | propose `gui.studio_help_console` |
| W6-11 | midigenesis_ws_mcp arguments: help/version/unknown/value-less/missing workspace/`--grant-merge ../x` | partial | no usage test for ws_mcp found |
| W6-15 | ws_mcp song tools read-only and with `--grant-propose` (`song.info/read/history/propose/compose_draft/export`, | partial | song tool tests in tests/workspace_qt |
| W6-16 | Same action CLI vs MCP: `mgl validate` vs `mgl.validate`; `compose` vs `song.compose_draft` | none | propose a parity test |
| W8-03 | tutorial options: --title, --form, analyze --weights/--all, adherence with the sample brief | partial | docs.check (adherence only described in prose) |
| W8-04 | troubleshooting exit-code table, every example | none | proposed: docs.troubleshooting_exit_examples runs each row |
| W8-05 | song-and-album S0-S8 commands (aliases, mgl validate/lint/compile, analyze, adherence, render, midi-export, ju | partial | docs.song_album_guide_mg640 checks names, does not execute |
| W8-07 | workspace-cli compose example (`compose out/song1 ...`) | partial | proposed: compose on a missing and on an empty dir leaves nothing |
| W8-09 | albums: set, show, check, sequence, metrics | partial | docs.song_album_guide_mg640 |
| W8-11 | midigenesis_ws_mcp --help/--version | partial | proposed: install-tree check that it ships (F8-04) |
| W8-14 | provider-operations real runs (mg_qt_tests hybrid_run / provider_smoke) | other | - |
| W8-15 | build.md install and ZIP package | none | proposed: check_package lists every shipped program the guides name |
| W8-17 | first-time user topics: install, save location, crash recovery, offline/online and consent, costs | partial | see "First-run path" below |
| W8-18 | in-app help and messages versus guide names (Models panel, Local only, start screen texts) | partial | F8-10 |
