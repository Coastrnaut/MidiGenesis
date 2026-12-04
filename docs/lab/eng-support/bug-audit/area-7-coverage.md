# RP-178 area 7: end-user test-coverage map
Tree: research/paper 78e708ea (main 7ab065e2) | Programs: Release build of 2026-12-04 11:19 (reports source 46d75dd-dirty; main was 04c1082c) | Date: 2026-12-04 | Auditor: area 7

Method. Flows come from docs/guides (quickstart, tutorial, song-and-album, workspace-cli, ai-composer,
composer-session, api-mcp-setup, troubleshooting, professional, privacy-security, workspace-format, listening-loop,
pairwise-judge, campaigns, visual-bridge, instrument-preview) and from the studio menus in src/gui/mainwindow.cpp
(123 `action*` object names). Tests come from: `mg_studio_tests.exe --list` (196 programs, 843 functions),
`mg_qt_tests.exe --list` (294 programs, 2458 functions), `mg_core_tests.exe --list` (298 programs), the CTest names
registered in tests/**/*.cmake and CMakeLists.txt (about 1,050 names including generated ones; the configured
tree build/windows-msvc is from 2026-12-02, so Round 6 names were taken from the sources), the Python checks, and the
`Tested by` lines of the guides (all 53 test names the guides cite exist). Function lists were dumped offscreen
(`<runner> <program> -functions`) into out/rp178/area7/*.functions. Every studio Qt Test program was also run once
offscreen in the scratch profile (results under Environment notes).

Rule used: **covered** = a test drives the same entry point the person uses (window action or panel control inside
`MainWindow`, the program with the same arguments, the in-process CLI runner with the same argv, or the MCP tool by
name) and checks the outcome the guide promises; **partial** = the service or panel is tested but not through the
person's entry point, or an important promised outcome is not asserted; **none** = no test exercises the flow.
"walked" = yes when I ran the program or the test for it in this audit, code-only when mapped from sources.

## Flows walked

### First run, connection and consent
| id | flow | walked | coverage | tests / proposed test |
|---|---|---|---|---|
| W7-01 | First launch of the studio window: start screen appears with Compose with AI focused, state "Not connected" in words | code-only | partial | `test_start_screen::shownOnLaunchWithAiFocused` (in-process `MainWindow`); `studio.startup` runs the real exe but with `--smoke-test`, which skips the start screen (src/gui/main.cpp:52-55). Proposed `studio.startup_start_screen`: run `midigenesis_studio --smoke-start-screen` (offscreen, empty profile) and require stdout `start_screen=shown focus=compose_ai connection=Not connected`. |
| W7-02 | First launch, choose Compose offline, make a song from a short description (Create song, Ctrl+Enter) | yes (tests run) | covered | `test_start_screen::offlineJourneyOneAction`, `offlineJourneyTabEnter`, `test_simple_mode::firstSongJourneyAttached`, `ux.studio2_first_song` |
| W7-03 | Start screen: Esc closes without choosing; File > Start screen... shows it again | code-only | covered | `test_start_screen::escapeRecordsNothing`, `test_guided_tour::helpRestartsInEveryState`, `test_journey_followups::newSongCommandOnFirstLaunch` |
| W7-04 | Start screen: "don't show again" is remembered across restarts | code-only | covered | `test_start_screen::dontShowAgainRemembered` |
| W7-05 | Short guided tour offered once; keyboard completion; skip with Esc | code-only | covered | `test_guided_tour` (11 functions) |
| W7-06 | Compose with AI: consent dialog says what is sent, to whom; decline sends nothing and announces offline | code-only | covered | `test_consent_dialog`, `test_ai_connection_e2e::nothingContactedBeforeAcceptance`, `core.online_offer`, `release.offline_pre_acceptance` |
| W7-07 | Paste a Claude key, Connect: key checked by listing models, stored in Credential Manager, masked, newest Opus picked | code-only | covered (mock transport) | `test_connect_claude_dialog::onePasteOneConfirmConnects`, `test_claude_connect::connectsNewestOpusAcrossPages`, `keyNeverLeaksAnywhere` |
| W7-08 | Rejected or malformed key: not stored, dialog says why, paste again | code-only | covered | `test_connect_claude_dialog::typedErrorShownKeyNeverEchoed`, `malformedKeySendsNothing`, `test_claude_connect::typedFailuresStoreNothing` |
| W7-09 | Local model: LM Studio found on loopback, "Local model ready" / "no model loaded" / "not found" | code-only | covered (scripted loopback) | `test_local_detect` (20+ functions), `test_connection_status_indicator`, `test_ai_settings_page::detectOnOpenAndUseOffer` |
| W7-10 | Tools > Settings (Ctrl+,) AI section: replace, test, remove key; pin a model | code-only | covered | `test_ai_settings_page::keyReplaceTestRemove`, `pinnedModelIsSavedAndCleared`, `test_settings_window::aiPageOnePath` |
| W7-11 | Key file with several accounts: load, switch account, fail over on rejected key, never on rate limit | code-only | covered | `test_key_file_panel` (7 functions) |
| W7-12 | Reopen the studio after accepting: nothing is contacted automatically | code-only | covered | `test_consent_gate::resumeNeverReauthorizes`, `test_connection_status_indicator::startsOfflineWithoutRetry`, `test_ai_song_flow::journey` (reopen, mock calls 0) |
| W7-13 | Revoke consent; later re-grant does not resurrect the old one | code-only | covered | `test_consent_gate::revocationIsFinalEvenAfterRegrant` |
| W7-14 | Inspect the exact payload before sending; Cancel sends nothing | code-only | covered | `test_payload_inspector_dialog::studioInspectorCancelSendsNothingSendTransmitsShownBytes`, `test_privacy_payload` |

### AI song (quickstart steps 5-8, ai-composer guide)
| id | flow | walked | coverage | tests / proposed test |
|---|---|---|---|---|
| W7-15 | Write a brief; brief saved before anything is asked; Ask AI for a plan | code-only | covered | `test_ai_song_flow::journey`, `test_brief_panel::planStoresFirst`, `typingSendsNothing` |
| W7-16 | Review the plan in the Plan card, edit it in the Plan editor, approve and generate | code-only | covered | `test_ai_song_flow::journey`, `test_plan_card_panel`, `test_plan_editor_panel::previewSaveRejectAlternativeStart` |
| W7-17 | Invalid plan sent back once with reasons, then refused with the reason; repair it | code-only | covered | `core.llm_song_plan`, `core.refused_plan`, `test_refused_plan_view::viewAndRepair` |
| W7-18 | Generation progress shows real task counts ("N of M tasks finished"), AI activity button shows work and cost | code-only | covered | `test_ai_activity_view`, `core.ai_activity`, `test_ai_song_flow::journey` ("Step 5 of 5") |
| W7-19 | Cancel step during generation; uncertain request never resent | code-only | covered | `test_cancellation_sqlite`, `test_streaming_studio::cancelledStreamDoesNotTouchTheScore`, `stalledStreamTimesOutWithoutCommit`, `test_retry_policy_sqlite` |
| W7-20 | Approve one candidate, then Edit > Undo takes back exactly that change (quickstart step 8) | code-only | partial | Approval at window level in `test_ai_song_flow::journey`, undo only at panel/document level (`test_composer_session::staleApprovalAndUndo`, `test_composer_workbench::fullJourneyPreservesUndoAndLocks`). Proposed `test_ai_song_flow::approveThenUndoInWindow`: after `approveRow`, trigger `actionUndo` in the window; pass when main head token equals the pre-approval token's score hash and the Approvals row returns to pending or "undone". |
| W7-21 | Reject a candidate: nothing changes | code-only | covered | `test_composer_workbench::rejectDropsTheProposal`, `test_approval_inbox_panel::decideAndCompareByKeyboard` |
| W7-22 | Role tools on (default) / off per role in Role settings; tool changes are proposals only | code-only | covered | `test_composer_role_tools` (5), `core.role_tool_use`, `test_mcp_role_tools` |
| W7-23 | AI fails (no key, rejected, rate limit, no local model, budget used up): cause named, Continue offline offered, never silent | code-only | covered | `test_offline_fallback_panel::listChooseAndReopen`, `test_connection_status_indicator::everyFailureFallsBackAnnouncedWithRetry`, `budgetStopAndGoingOffline`, `test_ai_song_flow::fallbackIsAnnouncedBeforeOffline`, `core.offline_fallback` |
| W7-24 | Spend limits: cost cap, request cap, worst-case output checked before sending | code-only | covered | `test_budget` (15+), `test_provider_budget_sqlite`, `test_budget_link_sqlite`, `test_cost_token_panel` |
| W7-25 | Guided / collaborative / autonomous modes; autonomous works on a draft branch and needs explicit promotion | code-only | covered | `test_guided_sqlite`, `test_collaborative_sqlite`, `test_autonomous_sqlite`, `test_run_policy_panel`, `test_journey_followups::autonomousPromoteControl` |
| W7-26 | Close the studio during an AI run, reopen: interrupted work shown, resumes at the next turn, nothing resent | code-only | covered | `test_composer_resume_run::interruptedRunResumesAtTheNextTurn`, `test_resume_routing_sqlite`, `qt.real_song_resume_commits_once`, `test_crash_before_dispatch`/`after_dispatch`/`after_candidate`/`during_approval` |
| W7-27 | Pause and resume a session | code-only | covered | `test_pause_resume_sqlite`, `test_pause_resume`, `test_session_controls_bar::lifecycleCloseReopen` |
| W7-28 | Hand a role's task to another provider (handoff dialog) without silent switching | code-only | covered | `test_provider_handoff_dialog::previewConsentApplyReopen`, `test_key_file_panel::studioDoesNotSwitchOnRateLimit` |
| W7-29 | Real Claude / real Qwen produce a song (not a mock) | not exercisable (offline audit) | partial (by policy) | Real arms are opt-in tools (`provider_smoke`, `hybrid_run`, `real_validation`), not CTest steps; every CTest path uses scripted transports. Proposed: keep as the owner-run `real_validation --cap` record; no CTest change. |

### Manual editing (piano roll, arrangement, locks)
| id | flow | walked | coverage | tests / proposed test |
|---|---|---|---|---|
| W7-30 | Switch to Edit (Ctrl+2), pick the active track (Tracks panel or Alt+Up/Down) | code-only | covered | `test_workspace_switcher`, `test_layered_roll_focus`, `test_studio::classicRollKeyboardCursorAndTrackSwitch` |
| W7-31 | Draw a note with B, drag to set length, Esc cancels | code-only | covered | `test_layered_roll_create` (4) |
| W7-32 | Move/resize notes by mouse and keyboard; Delete removes | code-only | covered | `test_layered_roll_move`, `test_layered_roll_selection`, `core.pianoroll_move` |
| W7-33 | Copy, paste, duplicate notes | code-only | covered | `test_layered_roll_clipboard` (4) |
| W7-34 | Bulk edit across tracks needs confirmation | code-only | covered | `test_layered_roll_multiedit::unconfirmedBulkRefusedThenConfirmed` |
| W7-35 | Try to edit a locked note / locked track: refused, song unchanged | code-only | covered | `test_layered_roll_create::lockedTrackRefuses`, `test_layered_roll_move::lockedNoteRefused`, `test_studio::pianoRollEditsAndLocks`, `test_region_lock_panel::workspaceLockIsPersonsAndEnforced`, `core.section_lock_notes` |
| W7-36 | Undo a refused locked-note edit attempt: undo stack has no phantom step | code-only | partial | Refusal is asserted, but no test then presses Ctrl+Z and checks that the step before the attempt is undone (not a no-op step). Proposed `test_layered_roll_move::lockedRefusalAddsNoUndoStep`: record `document()->undoText()`/head revision, attempt the locked move, trigger `actionUndo`; pass when the undone step is the earlier edit and the head moves back one version. |
| W7-37 | Lock/unlock a region, track, chord | code-only | covered | `test_region_lock_panel::addRemoveAndNames`, `test_track_manager_panel::lockedAndColour`, `test_harmony_lane_panel::lockedChordRefused` |
| W7-38 | Velocity and expression lanes | code-only | covered | `test_velocity_lane`, `test_expression_lane` |
| W7-39 | Grid, snap, zoom, guides, drum lanes | code-only | covered | `test_layered_roll_snap`, `test_layered_roll_navigation` (+ scale variants), `test_layered_roll_guides`, `test_layered_roll_drums` |
| W7-40 | Piano keyboard strip audition | code-only | covered | `test_layered_roll_keyboard`, `test_key_audition` |
| W7-41 | Timeline navigation, edit sections (resize, split) | code-only | covered | `test_timeline_view` (11), `test_section_edit_panel` (4), `test_accessible_arrangement` |
| W7-42 | Add, rename, reorder, remove a track (removal confirmed) | code-only | covered | `test_track_manager_panel` (4), `core.track_ops` |
| W7-43 | Harmony, motif and energy lanes, opened from View > Panels | code-only | partial | Panels tested directly (`test_harmony_lane_panel`, `test_motif_lane_panel`, `test_energy_curve_panel`); the menu actions `actionShowHarmonyLane`, `actionShowMotifLane`, `actionShowEnergyCurve`, `actionShowTrackManager`, `actionShowInspector`, `actionShowNotifications` are referenced by no test. Proposed `test_panels_tab::everyShowActionOpensItsPanel`: for every `actionShow*` in the window, trigger it and require the named dock or anchor visible and focused. |
| W7-44 | AI Regenerate / AI Vary / AI Revise from the roll context menu or Edit/toolbar; preview, then a candidate in Approvals | code-only | partial | `test_context_ai_actions::menusToolbarAndCreate` drives `ContextAiActions` with its own fixture; window actions `actionAiRegenerate`, `actionAiVary`, `actionAiRevise` are referenced by no test. Proposed `test_context_ai_actions::windowActionsReachTheDialog`: in a `MainWindow` with an attached workspace and a selection, trigger `actionAiVary`; pass when the preview dialog opens with "Nothing has been stored or sent" and, after Create, one patch waits in Approvals and main is unchanged. |
| W7-45 | Generate > Compose (Ctrl+G), Regenerate selection (Ctrl+R), Make variations | code-only | covered | `test_studio::wizardValidation`, `trackControlsAndRegeneration`, `makeVariationsAction`, `variationsAndDashboard` |
| W7-46 | Edit the MGL plan in the MGL editor: validate, format, preview, apply, undo | code-only | covered | `test_mgl_editor` (11), `test_mgl_workspace` (5) |
| W7-47 | Register planner (Tools > Register planner...) | code-only | partial | `test_register_planner_dialog` (5) opens the dialog directly; `actionRegisterPlanner` is untested. Proposed: add to the `everyShowActionOpensItsPanel` style test: trigger the action, require the dialog with "nothing changed" state. |
| W7-48 | Track mixer, instrument preview and browser, apply a program (one undo step) | code-only | covered | `test_track_mixer` (6), `test_instrument_preview` (5), `test_instrument_browser_panel` |
| W7-49 | Arrangement templates: preview, apply as alternative branch | code-only | covered | `test_arrangement_template_panel` (4), `test_template_panel` |
| W7-50 | Generator browser: search, preview, compare, apply, undo; locked target refused | code-only | covered | `test_generator_browser` (5) |
| W7-51 | Record MIDI from a keyboard into the armed track; keep or discard the take | code-only | covered (mock device) | `test_midi_recording` (9), `test_midi_input` (11) |

### Listening and transport
| id | flow | walked | coverage | tests / proposed test |
|---|---|---|---|---|
| W7-52 | Play/Pause (Space), Stop, Return to start, bar steps, loop | code-only | covered | `test_global_transport` (6), `test_playback_accessibility`, `test_loop_region_audition` |
| W7-53 | Play on an external MIDI device; MIDI panic; lost device stops playback | code-only | covered (mock clock/device) | `test_midi_output` (7), `test_ab_audition::externalMidiSwitchSendsSafeResetFirst` |
| W7-54 | Use FluidSynth + a SoundFont for preview; fallback is visible | code-only | partial | `test_instrument_preview::sourceSelectorRightsAndVisibleFallback`, `test_fluidsynth_loader` use stubs; `real_fluidsynth.render` runs only when the library and SoundFont are configured. Proposed: keep optional; add a CTest note that prints `real_fluidsynth: not configured` instead of silently not registering. |
| W7-55 | A/B audition of current song vs candidate at the same position | code-only | covered | `test_ab_audition`, `test_compare_metrics_panel::compareByKeyboard` |

### Versions, branches, saving and recovery
| id | flow | walked | coverage | tests / proposed test |
|---|---|---|---|---|
| W7-56 | Save (Ctrl+S); autosave badge; every finished change is a version | code-only | covered | `test_studio_autosave` (7), `test_project_header` (6) |
| W7-57 | Start a new song (File > New) while a classic file song has unsaved changes | code-only | none | `test_studio::launchRoutingAndLayout`/`librarySaveExportAndOpen` trigger `actionNew` only on saved or fresh documents; File > New never asks (src/gui/mainwindow.cpp:648). Proposed `test_studio::newWithUnsavedChangesAsks`: dirty document, trigger `actionNew`; pass when the close decider is consulted (Cancel keeps the music and the path). |
| W7-58 | File > New while a song workspace is open | code-only | none | No test. Code: `actionNew` calls `setComposition(Composition{})`, which in an attached workspace commits an empty score as a new version (src/gui/document.cpp:354-357). Proposed `test_document_workspace::newOnAttachedSongDoesNotEmptyMain`: attached window with a song, trigger `actionNew`; pass when main's score hash is unchanged (a new song or the start screen opens instead) - fails today if the empty commit happens. See L7-01. |
| W7-59 | Open a .mgproj; corrupted file refused with "Could not open", song intact | code-only | covered | `test_studio::sessionResilience`, `librarySaveExportAndOpen` |
| W7-60 | Open an existing song workspace folder from the studio (made by `midigenesis_ws create` or another PC) | code-only | partial | Only `--workspace DIR` on the command line, recent songs and the library reach a workspace (File > Open accepts `*.mgproj` only, src/gui/mainwindow.cpp:650). `test_start_screen::recentSongs` covers recent entries. No test launches the exe with `--workspace`. Proposed `studio.startup_workspace`: `midigenesis_studio --smoke-test --workspace <fixture copy>` exits 0 and the workspace lock file is released afterwards. See L7-03. |
| W7-61 | Undo across sessions (close, reopen, Ctrl+Z) | code-only | covered | `test_document_workspace` (reopened.undo), `test_workspace_versions`, `core.workspace_persistent_undo_standalone` |
| W7-62 | Switch branch (Ctrl+Alt+B); pending edit stays on the branch it was made on | code-only | covered | `test_studio_branch_switch` (7) |
| W7-63 | Merge part of another branch, with conflicts | code-only | covered | `test_studio_merge`, `core.workspace_selective_merge_standalone` |
| W7-64 | Restore an older version | code-only | covered | `test_studio_restore::restoreByIdAndName`, `windowCommand` |
| W7-65 | Search the history (Ctrl+Alt+H) and reopen a result | code-only | covered | `test_studio_history_search` |
| W7-66 | Promote a candidate / alternative to main | code-only | covered | `test_studio_promotion` |
| W7-67 | Candidate decisions (Edit > Candidate decisions...): keep as alternative, accept part, reject, restore, export | code-only | partial | `test_candidate_decisions_panel` (4) drives the panel; `actionCandidateDecisions` is referenced by no test. Proposed: trigger `actionCandidateDecisions` in an attached window; require the panel visible with the inbox rows of the workspace. |
| W7-68 | Back up now, named backup, backup status, restore backup as a new workspace | code-only | covered | `test_studio_backup` (5), `test_workspace_backup`, `test_workspace_restore` |
| W7-69 | Export / import a portable archive | code-only | covered | `test_studio_backup::exportArchiveFromTheStudio`, `importArchiveFromTheStudio`, `test_workspace_archive*`, `fault_portable_import` |
| W7-70 | Storage and cleanup within a budget | code-only | covered | `test_studio_storage`, `core.workspace_storage_budget_standalone` |
| W7-71 | Reopen after a crash: Recover / Export... / read-only choice; the same song is shown | code-only | covered | `test_studio_recovery` (4), `test_studio::startupOffersRecovery`, `test_workspace_crash`, `test_workspace_powerloss` |
| W7-72 | Disk full / locked file while saving: reason shown, Retry save, Save Recovery Copy | code-only | covered | `test_studio_disk_fault::lockedSaveShowsReasonAndRecoveryCopy`, `test_notifications::saveFailureBannerResolves`, `test_workspace_disk_faults`, `test_fault_disk_access` |
| W7-73 | Close the studio when the final store fails: retry / close anyway / cancel | code-only | partial | `test_studio_shutdown::failureCancelAndCloseAnyway` injects the decider lambda; the dialog the person actually sees is the classic "Unsaved changes / Save changes before closing?" Save/Discard/Cancel box reused with other meanings (src/gui/mainwindow.cpp:615-618, 1885-1890). No test checks the wording. Proposed `test_studio_shutdown::failureDialogNamesRetryAndCloseAnyway`: with the default decider and a failing store, find the `QMessageBox`; pass when its buttons read Retry / Close anyway / Cancel and its text names the failure. See L7-02. |
| W7-74 | Second window on the same song is read-only and writes nothing | code-only | covered | `test_studio_shutdown::readOnlySecondWindowWritesNothing`, `test_project_header::secondWindowIsReadOnly`, `test_aux_windows::readOnlyWorkspaceRefusesEdits` |
| W7-75 | Open an old workspace after upgrading (schema migration) | code-only | covered | `test_workspace_migration`, `workspace_migration_child` |
| W7-76 | Open progress for a large workspace; cancel before writes | code-only | covered | `test_open_progress` (4) |
| W7-77 | Transcripts: opt in, list, delete without deleting music, excluded from archive | code-only | covered | `test_transcript_controls` (4), `test_transcript_dpapi`, `test_workspace_portable_transcripts` |

### Review and export
| id | flow | walked | coverage | tests / proposed test |
|---|---|---|---|---|
| W7-78 | Review page (Ctrl+4), History (Ctrl+5), Compare candidates side by side | code-only | covered | `test_review_hub` (7), `test_compare_metrics_panel`, `test_timeline_compare_panel`, `test_side_by_side_panel` |
| W7-79 | Evaluation dock: metrics, plot, export JSON/CSV | code-only | covered | `test_evaluation` (7) |
| W7-80 | Guided export: full song MIDI, one file per track, audio previews; Replace files explicit; Cancel writes nothing | code-only | covered | `test_export_assistant` (3), `core.export_assistant_standalone` |
| W7-81 | Export production MIDI (stems, stems.json, DAW checklist) and export bundle, reproduce the bundle | code-only | covered | `test_studio::exportProductionMidi`, `exportBundleReproducible`, `test_production_midi`, `oracle.export_bundle` |
| W7-82 | Open the exported MIDI in a DAW: no same-pitch overlaps, part names first | code-only | covered | `test_smf_export_v2` (9), `midi.roundtrip_probe_self_check`, `oracle.*` |

### Command line (`midigenesis`)
| id | flow | walked | coverage | tests / proposed test |
|---|---|---|---|---|
| W7-83 | Generate a song from a preset or a prompt; prompt aliases | code-only | covered | `cli.generate`, `cli.prompt*`, `cli.aliases_resolve_*`, `docs.check` (runs the tutorial's `mg-verify` blocks) |
| W7-84 | Validate, analyze, render WAV | code-only | covered | `cli.validate_generated`, `cli.analyze*`, `cli.render` |
| W7-85 | Export a bundle and reproduce it | code-only | covered | `cli.export`, `cli.reproduce` |
| W7-86 | Batch, campaign interrupted and resumed | code-only | covered | `cli.batch`, `cli.campaign_interrupted`, `cli.campaign_resume` |
| W7-87 | MGL validate / lint / format / compile / decompile / inspect | code-only | covered | `cli.mgl_*` (50+), `core.mgl_lint`, `mgl.decompile`, `mgl.r6_decompile_overlap_lossless` |
| W7-88 | Brief adherence report | code-only | covered | `core.brief_adherence`, `cli.adherence` |
| W7-89 | Blind listening package and rank; pairwise judge with test judges | code-only | covered | `cli.listening_loop_*`, `cli.judge_flip_*` |
| W7-90 | Production MIDI export from the CLI | code-only | covered | `cli.midi_export*` |
| W7-91 | Wrong usage / unknown preset / missing file: documented exit code 2/5/3 and an `error:` line | yes | partial | `cli.usage_exit_code`, `cli.bad_preset`, `cli.missing_file`, `cli.midi_export_usage`, `cli.campaign_resume_missing`, `cli.generate_strategy_unknown_*` use `WILL_FAIL TRUE` only: any non-zero exit (or a crash) passes. Reproduced the documented codes by hand (2, 5, 3, 5, 2, 3). See F7-01. |

### Workspace command line (`midigenesis_ws`) and albums
| id | flow | walked | coverage | tests / proposed test |
|---|---|---|---|---|
| W7-92 | create, info, history, validate (clean and damaged) | code-only | covered | `test_ws_cli::infoReportsWorkspace`, `historyAndLimits`, `validateCleanAndDamagedCopy`, `createOnlyInNewOrEmptyDirectory` |
| W7-93 | Export one version as mid / mgproj / json; refusals; --overwrite | code-only | covered | `test_ws_cli::exportMgprojRoundtripsScoreHash`, `exportMidiParses`, `exportRefusals` |
| W7-94 | Writes refused (exit 7, holder named) while the studio has the song open; reads still work | code-only | covered | `workspace.ws_cli_process` (real exe + lock holder), `test_ws_cli::writesRefusedWhileHeld` |
| W7-95 | Import a legacy .mgproj / .mid / .mgl (+ recovery journal) into a new workspace | code-only | covered | `test_ws_cli::importProjectAndJournal`, `importRefusalsLeaveNothing` |
| W7-96 | Song library rebuild / list / resolve / forget | code-only | covered | `test_ws_cli::libraryRebuildResolveAndInterrupted` |
| W7-97 | Workspace health (exit 0/5/7) | code-only | covered | `test_ws_cli::healthReportAndGuardedWrites` |
| W7-98 | compose a full song offline with revision rounds; listen via export --branch; approve in the studio | code-only | covered | `workspace.ws_compose_cli`, `core.revision_route_compose` |
| W7-99 | merge / promote from the command line (preview, --apply with --base, stale and conflict refusals) | code-only | covered | `cli.r6_ws_promote_merge` |
| W7-100 | Album: set, add-track, sequence (preview/apply), check, history, export (overwrite refused) | code-only | covered | `workspace.album_cli`, `core.album`, `core.album_metrics` |
| W7-101 | Album in the studio | not exercisable | none (feature absent) | song-and-album.md lists album work as CLI-only. Proposed once the feature exists: `test_album_panel::sequenceApplyIsStaleSafe`. |
| W7-102 | Round 5 scripted CLI journey (brief to song to export) | code-only | covered | `workspace.round5_cli_journey`, `core.round5_journeys` |

### MCP (Claude Code and other assistants)
| id | flow | walked | coverage | tests / proposed test |
|---|---|---|---|---|
| W7-103 | Register `midigenesis_mcp` with Claude Code (print-config), list tools, call a tool | code-only | covered | `mcp.print_config*`, `mcp.stdio_*`, `mcp.end_to_end`, `mcp.tool_catalog_current` |
| W7-104 | Legacy MCP: read-only by default, grants open exactly their class, no shell/network/file tools | code-only | covered | `test_mcp_permissions` (9), `mcp.stdio_bad_grant`, `mcp.stdio_grant_project_mutate` |
| W7-105 | Workspace MCP host: song.info/read/history; song.propose refused without the grant; lock taken with the grant | code-only | covered | `workspace.ws_cli_process` (real exe), `core.mcp_song_workspace` |
| W7-106 | Workspace MCP host: `song.compose_draft`, `song.merge`/`song.promote` with `--grant-merge` over stdio | code-only | partial | `compose_route_check` and `r6_mcp_promote_merge_check` call the tools in-process; `cli.r6_ws_promote_merge` has the exe path compiled in (`MG_WS_MCP_EXE`) but `--grant-merge` and `song.compose_draft` are never sent over stdio to the real `midigenesis_ws_mcp`. Proposed `workspace.ws_mcp_stdio_draft_merge`: start the exe with `--grant-propose --grant-merge main`, call `song.compose_draft` then `song.merge` preview and apply; pass when the apply returns a revision on main authored by the person and `provider_calls` is 0. Dedup: MG-683 journeys. |
| W7-107 | MCP song.export returns an approved candidate as MGL + MIDI | code-only | covered | `core.mcp_authoring_standalone`, `core.round5_journeys` |

### Accessibility, appearance, help
| id | flow | walked | coverage | tests / proposed test |
|---|---|---|---|---|
| W7-108 | Keyboard-only first song (attached and file) | code-only | covered | `test_first_run_accessibility` (6), `test_keyboard_journey`, `test_focus_traversal` |
| W7-109 | Screen-reader names, announcements without focus moves | code-only | covered | `test_accessible_naming`, `test_accessible_alerts`, `test_composer_accessibility`, `test_accessibility_gate` |
| W7-110 | Themes (system, light, dark, high contrast), non-color cues, contrast | code-only | covered | `test_theme_tokens` (5), `test_noncolor_cues`, `test_contrast_audit` |
| W7-111 | Text size (View > Text size) and DPI scaling | code-only | covered | `test_text_scale::followsSystemAndPersists` (uses `actionTextSize200`), `test_dpi_scaling_*`, `test_responsive_layout_*` |
| W7-112 | Reduce motion, follow playhead | code-only | covered | `test_reduced_motion` (4) |
| W7-113 | F1 keyboard reference; remap a shortcut; command palette (Ctrl+K) | code-only | covered | `test_shortcut_help` (7), `test_keyboard_action_map`, `test_command_palette` (5) |
| W7-114 | Simple vs professional level, page tabs, panels tab, save/reset layout | code-only | covered | `test_professional_mode`, `test_studio_pages`, `test_panels_tab`, `test_workspace_switcher` |
| W7-115 | Classic shell (`--shell=classic`) still offers every command | code-only | covered | `test_shell_parity::everyClassicCommandAndPanelIsReachable`, `studio.startup_classic` |

### Extensions and visuals
| id | flow | walked | coverage | tests / proposed test |
|---|---|---|---|---|
| W7-116 | Tools > Extensions: enable explicitly; Generate into selected track (extension) | code-only | partial | `test_studio::extensionsDialogExplicitEnable`, `test_extensions`, `test_sandbox`; the run path `actionGenerateExtension` is only listed, not triggered with a sample extension. Proposed `test_studio::extensionGeneratesIntoSelectedTrack`: enable `sample_extension.exe`, trigger the action; pass when the selected track gains notes as one undo step and locked tracks refuse. |
| W7-117 | Visual bridge: package and render with projectM | code-only | partial | `visualhost.probe_refuses_relative`, `visualhost.render_missing_package`, `test_visualization_integration`, `test_projectm_loader` (stub DLLs); `real_projectm.*` only when projectM is configured. Proposed: keep optional; `visualhost.render_stub_package` with `projectm_stub.dll` producing frames. |
| W7-118 | Troubleshooting: studio does not start (missing DLL / platform plugin) | not exercisable | none | No test; the message comes from the Windows loader. Proposed `release.package_runs_standalone` on the packaged folder (distribution_check already lists DLLs; add a launch with an empty PATH). |

## Findings

### F7-01 [minor] CLI error-path tests pass on any non-zero exit, so the documented exit codes are not pinned
- Impact: People and scripts rely on the exit codes in troubleshooting.md (2 usage, 3 I/O, 5 validation). A change that
  returns 1, or a crash, on these paths keeps CTest green; the test named `cli.usage_exit_code` does not check the code.
- Reproduction (trace): tests/playback/CMakeLists.txt:111-112 `add_test(NAME cli.usage_exit_code COMMAND midigenesis)` +
  `WILL_FAIL TRUE`; likewise tests/cli/CMakeLists.txt:154-155 and 166 (`cli.generate_strategy_unknown_*`,
  `cli.bad_preset`, `cli.missing_file`, `cli.campaign_resume_missing`), tests/generators/CMakeLists.txt:98-100
  (`cli.midi_export_usage`, `cli.midi_export_missing_input`). Run today: `midigenesis.exe` → exit 2;
  `generate --preset nope` → 5; `validate no-such.mid` → 3; `generate --strategy kazoo=arp_up` → 5; `midi-export` → 2;
  `campaign --resume nosuch` → 3 (the product is right; the tests would not notice if it changed).
- Expected: each error-path test asserts the documented code and the `error:` line.
- Actual: `WILL_FAIL TRUE` inverts only success/failure; the code and message are unchecked.
- Location: tests/playback/CMakeLists.txt:111
- Fix: run these through a small wrapper (`cmake -P` script or `python -I tests/scripts/expect_exit.py --code 2 --stderr "usage:" -- <cmd>`) and drop `WILL_FAIL`.
- Acceptance test: `cli.usage_exit_code` fails when `midigenesis` with no arguments exits 1 (inject by running a stub exe that exits 1) and passes with exit 2.
- Dedup: new (MG-658 hardens Round 5 requirements, not these Round 1 CLI paths)

### F7-02 [minor] Approval-flow tests skip instead of failing when the fixture stages no change
- Impact: The person's core loop "approve a staged change" is guarded by tests that call `QSKIP` when the fixture
  produces nothing to approve; a skipped Qt Test exits 0, so CTest reports Passed and the approval path goes untested
  without anyone noticing.
- Reproduction (trace): tests/gui/test_session_workspace.cpp:71, :97, :149, tests/gui/test_composer_session.cpp:121,
  tests/gui/test_document_workspace.cpp:206: `if (row < 0) QSKIP("no staged change on this fixture");`. Today all
  three run 22 functions with `0 skipped` (offscreen run in out/rp178/area7/), so the guard is latent.
- Expected: a fixture that stops staging changes fails the test.
- Actual: it would be reported as passed.
- Location: tests/gui/test_session_workspace.cpp:71
- Fix: replace the `QSKIP` with `QVERIFY2(row >= 0, "fixture staged no change")`; optionally add `SKIP_REGULAR_EXPRESSION "SKIP"` to the studio CTest registration so any skip is shown as Skipped, not Passed.
- Acceptance test: run `mg_studio_tests test_session_workspace` with a fixture seed that stages nothing; it must report FAIL (now: SKIP, exit 0).
- Dedup: new

## Top 15 gaps by user risk
1. W7-58 File > New on an open song workspace: untested and, by code, commits an empty song as a new version on main (L7-01).
2. W7-57 File > New on an unsaved file song: no question, no test.
3. W7-73 Close when the final store fails: the real dialog's wording ("Save changes before closing?" Save/Discard/Cancel) means retry / close anyway / cancel; tests inject the answer and never see it (L7-02).
4. W7-20 Approve then Edit > Undo in the window (the quickstart promise) is not driven end to end.
5. W7-44 AI Regenerate / Vary / Revise through the window actions and roll context menu in a real `MainWindow`.
6. W7-60 Opening an existing workspace folder from the studio (no File > Open path; `--workspace` exe start untested).
7. W7-36 Undo after a refused locked edit (no phantom undo step) not asserted.
8. W7-106 Workspace MCP host over stdio: `song.compose_draft`, `--grant-merge` merge/promote not exercised on the real exe.
9. W7-01 Real studio exe never tested through the start screen (smoke mode skips it).
10. W7-91 CLI exit codes not pinned (F7-01).
11. W7-67 Edit > Candidate decisions... menu entry untested.
12. W7-116 Extension "Generate into selected track" never run with the sample extension.
13. W7-43 Six View > Panels actions (harmony, motif, energy lanes, track manager, inspector, notifications) untested.
14. W7-47 Tools > Register planner... menu entry untested.
15. W7-118 Packaged studio launched without the build's PATH (missing DLL guidance) untested.

## Totals
118 flows: 99 covered, 15 partial, 4 none (W7-57, W7-58, W7-101 feature absent, W7-118). W7-29 (real providers)
is partial by policy. Counting only flows the product offers today (without W7-101): 99 covered / 15 partial / 3 none.
"Covered" here means an automated test drives the flow; it says nothing of listening quality, and 17 of the covered
flows rely on scripted transports or mock devices (W7-07, -09, -51, -53 and the AI journey W7-15..-28).

## Leads

### L7-01 File > New on an attached song workspace commits an empty score
- Suspicion: `actionNew` (src/gui/mainwindow.cpp:648) calls `doc_->setComposition(Composition{}, "New")`; with a
  workspace attached `setComposition` routes to `commitEdit` (src/gui/document.cpp:354-357), so main gets a new
  version with no tracks. Undo would bring the song back, but the person asked for a new song, not an empty version of
  this one.
- Why not verified: needs driving the studio window; this area only maps tests.
- What would verify it: the W7-58 proposed test, or `midigenesis_ws history DIR` after pressing Ctrl+N in an attached studio (a new version authored by the person, 0 tracks).

### L7-02 The shutdown-failure prompt reuses the "Unsaved changes" box
- Suspicion: when the final store fails on close, `closeDecider_` shows "Save changes before closing?" with
  Save / Discard / Cancel (src/gui/mainwindow.cpp:615-618) but the answers mean retry / close anyway / cancel
  (src/gui/mainwindow.cpp:1885-1890). "Discard" suggests losing edits while the code closes without a normal-close record.
- Why not verified: needs a store failure in a live window (offscreen dialog inspection).
- What would verify it: the W7-73 proposed test.

### L7-03 No studio path to open a workspace folder
- Suspicion: File > Open filters `*.mgproj` (src/gui/mainwindow.cpp:650); a workspace made by `midigenesis_ws create`
  or copied from another PC is reachable only through `--workspace` on the command line, the start-screen recent list
  or the library index. Importing a `.mid` into the studio has no menu path either (only `midigenesis_ws import`).
- Why not verified: menu check only; the library dock may list workspaces after `library rebuild`.
- What would verify it: area 1/2 walk of the studio window offscreen: try to open `out/.../song.mgworkspace` without arguments.

### L7-04 `PASS_REGULAR_EXPRESSION` tests ignore the exit code
- Suspicion: many CTest entries (557 `PASS_REGULAR_EXPRESSION` settings under tests/; Python checks such as `workspace.album_cli`, `workspace.ws_cli_process`) pass on
  the "...: OK" line alone; CTest ignores the exit code when a pass regex is set, so a script that prints OK and then
  crashes or exits non-zero still passes.
- Why not verified: no case found where OK is printed before a later failing check; the scripts reviewed print OK last.
- What would verify it: a governance check that every script printing `: OK` does so as its final statement and that `FAIL` lines force a non-zero exit before it.

## Environment notes
- Test lists: out/rp178/area7/mg_studio_tests.list (196), mg_qt_tests.list (294), core.list (298), *.functions (843 and 2458 functions), ctest_names.txt (source), ctest_all.tsv (configured tree of 2026-12-02), action_cov.txt (each `action*` name and how many test files reference it: 17 referenced by none).
- Studio suite offscreen run (all 185 `test_*` programs of mg_studio_tests, scratch profile, `MIDIGENESIS_TEST_SYSTEM_PREFS=neutral`, 120 s each): 1187 passed, 0 failed, 2 skipped (`test_layered_roll_gate` and `test_responsive_layout` capture modes, evidence runs by design), no timeouts. Per-program lines in out/rp178/area7/studio_totals.txt.
- `--help` / `-help` on the Qt test runners is not supported (`no test program named '-help'`); `--list` and `<program> -functions` work. Helper programs inside the runners (`workspace_fault_fixture`, `workspace_sqlite_fixture`) treat `-functions` as an output path and created a folder `-functions/` (62 entries) in the current directory out/rp178/; I moved it to out/rp178/area7/stray-functions-dir. Harmless, but anyone listing functions across all programs should skip non-`test_` programs.
- No network, no provider, no build; scratch profile under out/rp178/area7/profile.
