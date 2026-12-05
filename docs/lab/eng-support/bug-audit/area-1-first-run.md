# RP-178 area 1: First run (start screen, provider setup, consent, offline fallback)
Tree: research/paper b12537c8 (main f75e3cb3) | Programs: Release build of 2026-12-04 11:19 (reports source a77af73-dirty; main was 3c6faaa9) | Date: 2026-12-04 | Auditor: area 1

## Flows walked
| id | flow | walked (yes/code-only/not exercisable) | coverage (covered/partial/none) | tests / proposed test |
|---|---|---|---|---|
| W1-01 | Studio first launch with an empty profile, start screen shown | not exercisable (studio settings live in the registry and AppLocalData; see F1-08); code-only plus test run | covered | mg_studio_tests test_start_screen::shownOnLaunchWithAiFocused, notShownWithSongOrSmoke (15/15 pass) |
| W1-02 | Start screen "Compose with AI (recommended)", the online offer | code-only plus test run | partial (mock flow only for cancel) | test_start_screen::aiJourneyWithinThreeActions; test_ai_connection_e2e::claudeJourney, localJourney (7/7 pass); proposed: real-flow cancel test (F1-02) |
| W1-03 | Compose offline, announced offline state | code-only plus test run | covered | test_start_screen::offlineJourneyOneAction, offlineJourneyTabEnter |
| W1-04 | Announced fallback when the connection fails | code-only plus test run | partial (no accessibility announcement from the start screen) | test_start_screen::failingFlowAnnouncesAndStays, unavailableFlowAnnounces; test_ai_connection_e2e::claudeFailureFallsBackOffline; proposed: F1-03 |
| W1-05 | Paste-key flow with an obviously fake key, stopped before any connection | code-only (pressing Connect with a well-shaped fake key would contact api.anthropic.com, so it was not pressed) plus test run | covered (mock port) | test_connect_claude_dialog::malformedKeySendsNothing, typedErrorShownKeyNeverEchoed (9/9 pass); test_claude_connect (11/11) |
| W1-06 | Malformed key error messages | code-only | partial | test_connect_claude_dialog::malformedKeySendsNothing; proposed: F1-05 |
| W1-07 | LM Studio auto-detect with no server running (no server started) | code-only plus test run | partial (service level only; flow drops the result) | mg_qt_tests test_local_detect (27/27 pass); proposed: F1-01 |
| W1-08 | Consent recording and refusing consent | code-only plus test run | covered | test_consent_dialog (7/7), test_consent (11/11), test_consent_gate (10/10), test_consent_policy (7/7) |
| W1-09 | Switching back to offline (start screen, after AI use) | code-only | partial | test_start_screen::offlineJourneyOneAction; proposed: F1-07 |
| W1-10 | Nothing contacted before acceptance | code-only plus test run | covered | test_ai_connection_e2e::nothingContactedBeforeAcceptance; scripts/offline_probe.py pre-acceptance (not run here, see F1-08) |
| W1-11 | Corrupt settings | not exercisable (no settings-file option in the studio; tests create their own INI) ; code-only | partial | proposed: L1-03 |
| W1-12 | First-run guidance (tour, quick start wizard) | code-only plus test run | covered | test_guided_tour; test_quick_start_wizard (8/8 pass) |
| W1-13 | Keyboard-only operation and accessible names on the start screen | code-only plus test run | partial | test_start_screen::accessibleNamesAndTabOrder; test_first_run_accessibility (8/8 pass); proposed: F1-04 |

## Findings

### F1-01 [major] "Compose with AI" silently discards the local-model detection result and opens the Claude key dialog
- Impact: A new user who runs LM Studio for local Qwen but has no model loaded, several models listed (common with LM Studio just-in-time loading), a token-protected server or no server at all presses "Compose with AI" and is shown only the paid Claude API key dialog. The reason ("The local server has no chat model loaded. Load one in LM Studio and detect again.", "several chat models", "requires a token", "No local model server was found") is never shown; the person may paste a Claude key and spend money although they wanted the local model.
- Reproduction (run|trace): trace: start_screen.cpp:211 composeWithAi -> ai_connection.cpp:549 accept(localSearchTarget) -> :554 detector start -> :559-562 `onDetected`: `if (r.state == qt::DetectState::Found && r.offer) showOffer(*r.offer); else openClaude();` -> r.detail (local_detect.cpp:102-113 texts for NoServer, NoChatModel, SeveralModels, TokenRequired, Malformed) is never displayed.
- Expected: Detection states other than Found are shown (in the Connect Claude dialog's status line or a small step before it) with the next step: "load a model / choose one in AI settings / add the token / continue with Claude / compose offline".
- Actual: Every non-Found state goes straight to the Claude dialog with no message.
- Location: src/gui/ai_connection.cpp:559
- Fix: In StudioConnectionFlow::onDetected pass r.detail to openClaude (e.g. `openClaude(QString detail)`) and show it in ConnectClaudeDialog's status label with an extra "Open AI settings" button for NoChatModel/SeveralModels/TokenRequired; keep NoServer as a one-line note ("No local model server was found; you can connect Claude or compose offline").
- Acceptance test: tests/gui/test_ai_connection_e2e new `localNotReadyIsExplained`: a detect runner returning SeveralModels (and NoChatModel) makes the Connect Claude dialog's `connectClaudeStatus` text contain the detection sentence; fails today (status empty).
- Dedup: new

### F1-02 [major] Cancelling the real connection flow leaves the session "accepted" and the start screen showing "Connecting to Claude..." forever
- Impact: A first-time user who presses Compose with AI and then Cancel in the Connect Claude dialog (or Cancel in the local-model offer) sees the start screen state "Connecting to Claude..." (or "Connecting to local model on this computer (127.0.0.1)...") although nothing is connecting; the Create card shows the same. The policy also stays Accepted for a provider the person declined, and the MG-590 Retry check is unlocked for the session (claudeAccepted_ = true).
- Reproduction (run|trace): trace: ai_connection.cpp:549 `policy.accept(localSearchTarget())`, :603 `policy_->accept(t)` (Claude) -> dialog Cancel -> :623-628 `cancelled()` -> start_screen.cpp:228-231 Cancelled: `refresh()` only -> :204-205 `connectionStateText(p.mode() == Accepted, ...)` -> shell/start_screen.cpp:87 `"Connecting to " + who + "..."`. Same for File > Connect AI... (studio_shell.cpp:1472 `case Cancelled: return;`). test_start_screen::cancelledFlowChangesNothing asserts mode Offered but uses MockFlow, which never calls accept (tests/gui/test_start_screen.cpp:96-99), so the real flow is untested.
- Expected: Cancel restores the mode the session had before the flow started (Offered, Offline or Fallback) and the label says "Not connected..." (owner rule MG-585: nothing accepted until the person accepts).
- Actual: Mode stays Accepted with the cancelled provider as target; label reads "Connecting to ...".
- Location: src/gui/ai_connection.cpp:661
- Fix: Snapshot the policy (mode, target) in StudioConnectionFlow::start and restore it in cancelled() (add `OnlineOfferPolicy::withdraw()` in core that returns to the previous mode without an announcement); reset claudeAccepted_ when the flow did not connect.
- Acceptance test: tests/gui/test_ai_connection_e2e new `cancelRestoresOffered`: real studio flow, detect runner NoServer, Cancel the Connect Claude dialog -> `onlineOffer().mode() == Offered` and `startConnectionState` text starts with "Not connected"; fails today (Accepted, "Connecting to").
- Dedup: new

### F1-03 [minor] Start-screen fallback announcement is not raised to assistive technology (File > Connect AI is)
- Impact: A screen-reader user who presses Compose with AI and the provider cannot be reached hears only the focus move to "Compose offline"; the "continues offline" announcement is only made visible. The same outcome from File > Connect AI... is posted to the MG-537 alert center (assertive). The owner rule "offline fallback always announced" holds visually but not for screen-reader users on the main first-run path.
- Reproduction (run|trace): trace: start_screen.cpp:232-239 Failed -> :300-303 `showAnnouncement` (setText + setVisible only) versus studio_shell.cpp:1468-1478 `post(...)` -> `alertCenter()->post(AlertKind::Provider, Assertive, ...)`.
- Expected: Same alert as File > Connect AI: an assertive QAccessibleAnnouncementEvent with the fallback message and retry hint.
- Actual: No accessibility event; the label `startAnnouncement` has no name change either.
- Location: src/gui/start_screen.cpp:300
- Fix: In StartScreenDialog::showAnnouncement call `w_->alertCenter()->post(AlertKind::Provider, AlertLevel::Assertive, text)` (status bar mirror included).
- Acceptance test: tests/gui/test_start_screen failingFlowAnnouncesAndStays extended with the accessibility event recorder from test_accessible_alerts.cpp: exactly 1 `QAccessible::Announcement`, assertive, text contains "could not be reached"; fails today (0).
- Dedup: new

### F1-04 [minor] File menu mnemonic Alt+R is used twice ("Sta&rt screen..." and "&Restore Backup as New Workspace...")
- Impact: Keyboard-only users pressing Alt+F, R do not open the start screen: Qt cycles focus between the two items instead of triggering one, so the documented way back to the start screen ("File > Start screen... shows it again") needs an extra Enter, and which item gets focus first depends on order.
- Reproduction (run|trace): trace: src/gui/studio_shell.cpp:1364 `tr("Sta&rt screen...")` inserted into the File menu; src/gui/mainwindow.cpp:688 `tr("&Restore Backup as New Workspace...")` in the same menu. The committed UX inventory (docs/lab/engineering/rounds/round3/ux/inventory.md:227 "duplicate mnemonics (0)") predates the Round 4 start screen.
- Expected: Unique mnemonics per menu.
- Actual: R duplicated.
- Location: src/gui/studio_shell.cpp:1364
- Fix: Keep "Sta&rt screen..." and rename "&Restore Backup as New Workspace..." to "Restore Bac&kup as New Workspace..." (K is unused in the File menu).
- Acceptance test: regenerate the UX inventory from the live studio2 shell (tests/tools/ux_inventory.cpp) and assert `gaps.duplicate_mnemonics == []` for scope menu:File; fails today with R -> actionStartScreen, actionRestoreBackup.
- Dedup: new

### F1-05 [minor] Key shape check accepts any 20+ printable characters, so a wrong secret (another provider's key, a URL) is sent to api.anthropic.com
- Impact: A user who pastes the wrong thing (an OpenAI `sk-proj-...` key, a Claude Console URL, an admin key) gets no local "this is not a Claude API key" message; pressing Connect sends that secret to Anthropic and returns "Claude rejected this API key (invalid, revoked or expired)", which is misleading. The obviously fake `sk-ant-FAKE-RP178-not-a-key` (27 chars) also passes the shape check, so it could not be tested without a network contact.
- Reproduction (run|trace): trace: src/ai/claude_connect.cpp:78-88 `validateKeyShape`: only empty, length 20..512 and characters 0x21..0x7e are checked; connect_claude_dialog.cpp:154 relies on it before contacting.
- Expected: Local refusal with a specific message for text that does not start with `sk-ant-api` (and a separate message for `sk-ant-admin` keys and for `http` URLs); nothing sent.
- Actual: Anything key-like is sent.
- Location: src/ai/claude_connect.cpp:78
- Fix: Add a prefix rule in validateKeyShape (accept `sk-ant-` followed by at least 20 characters; refuse `sk-ant-admin` with "This is an Admin API key; paste a normal API key"; refuse `http`-prefixed text with "This is a link, not a key"); keep the fixed texts free of the key.
- Acceptance test: mg_qt_tests test_claude_connect new `prefixRefusedLocally`: `sk-proj-` + 40 chars and `https://console.anthropic.com/settings/keys` give ConnectErrorKind::KeyFormat with 0 models-port requests; fails today (request made).
- Dedup: new

### F1-06 [minor] "This key can use no Claude models" and malformed model lists are announced as "could not be reached ... check the connection"
- Impact: A key from a workspace without model access is told to check the network; the Connect Claude dialog that held the precise message closes by itself, so the person never sees "Check the key's workspace in the Claude Console".
- Reproduction (run|trace): trace: src/gui/ai_connection.cpp:99-102 `unreachable()` includes `K::NoModels` and `K::Malformed` -> :611-620 closes the dialog and calls `failed(FallbackReason::ConnectionFailed)` -> online_offer.cpp:63-65 "The AI provider could not be reached ... Check the connection or the provider settings".
- Expected: NoModels is a refusal (ProviderRefused, dialog stays open with its message like InvalidKey/NoAccess); only Network/RateLimited/ProviderError are "unreachable".
- Actual: NoModels/Malformed close the dialog and show the network sentence.
- Location: src/gui/ai_connection.cpp:101
- Fix: Remove NoModels from `unreachable` and add it to the `refused` set at :626; for Malformed keep the fallback but use ProviderRefused wording or a dedicated reason.
- Acceptance test: tests/gui/test_ai_connection_e2e new `noModelsKeepsDialog`: mock models port returning an empty list -> `connectClaudeDialog` still visible with status containing "can use no Claude models" and no ConnectionFailed announcement; fails today.
- Dedup: new

### F1-07 [minor] Choosing "Compose offline" is reversed by the next AI action without any announcement
- Impact: After the start screen confirms "You chose to compose offline ... contacts no AI provider", a contextual AI action or the AI composer silently re-accepts the configured provider (with persistent consent from an earlier session nothing is asked) and contacts it. The offline statement is then stale and no "AI is on again" message appears; the state flips without the person seeing it.
- Reproduction (run|trace): trace: src/gui/ai_connection.cpp:316-323 `route()`: `if (!d.allowed && d.code != "offer.consent_missing") { (void)policy_->accept(t); ... }` also when the mode is Offline or Fallback (online_offer.cpp:135 returns "offer.offline"); bindContextActions (:391-405 via `peek`) keeps the provider seam offered even in offline mode.
- Expected: In Offline/Fallback mode an AI action asks once ("You chose to compose offline. Use <provider> for this request?") or at least posts an announcement "AI composing turned on with <provider>" before sending.
- Actual: Silent re-acceptance.
- Location: src/gui/ai_connection.cpp:316
- Fix: In route(), when `policy_->mode()` is Offline or Fallback, require an explicit confirmation (reuse ConsentAsk with a "use AI again" wording) and post an alert through `alertCenter()` when accepted.
- Acceptance test: tests/gui/test_ai_connection_e2e new `offlineChoiceNeedsConfirmation`: chooseOffline, persistent consent already stored, call contextReply -> ask_ invoked once and no request reaches the mock provider when it answers None; fails today (request sent, ask_ not called).
- Dedup: new

### F1-08 [minor] The studio cannot start on a separate or empty profile; settings are in the registry and AppLocalData regardless of environment
- Impact: A user (or support) cannot reproduce or reset the first run (start screen, tour offer, stored offer choice) without editing HKCU\Software\MidiGenesis; the MG-585 `offline_probe.py pre-acceptance` proof reads whatever choice the machine has stored. This audit could not run the studio window without touching the owner's real settings (library.sqlite `markInterruptedJobs`, registry).
- Reproduction (run|trace): trace: src/gui/main.cpp:28-40 parses only `--smoke-test`, `--smoke-offer-pending`, `--workspace`, `--shell`; MainWindow::Options::settingsFile/libraryPath/journalPath (src/gui/mainwindow.h:62-64) are never set from the command line, so `new QSettings()` (registry) and AppLocalData are used; APPDATA/LOCALAPPDATA overrides are ignored by Qt on Windows.
- Expected: `--profile DIR` (or `--settings FILE`) that points settingsFile, libraryPath, journalPath and the recent store at DIR, plus a "Reset first-run choices" action.
- Actual: No option; first run only on a fresh Windows account.
- Location: src/gui/main.cpp:32
- Fix: Parse `--profile DIR` in main.cpp and fill opt.settingsFile = DIR/settings.ini, opt.libraryPath = DIR/library.sqlite, opt.journalPath = DIR/recovery.mgj; use it in offline_probe.py pre-acceptance with a temp dir.
- Acceptance test: new CTest `studio.profile_isolation`: run `midigenesis_studio --smoke-offer-pending --profile <tmp>` offscreen; state line `mode=offered`, <tmp>/settings.ini exists, registry hash of HKCU\Software\MidiGenesis unchanged; fails today (option ignored).
- Dedup: new

### F1-09 [polish] The AI choice says "nothing is contacted until you accept" but pressing it is the acceptance
- Impact: First-run wording mismatch: the button description promises a later accept step, while pressing it immediately probes the loopback LM Studio port and the state line itself says "Nothing is contacted until you choose Compose with AI".
- Reproduction (run|trace): trace: src/shell/start_screen.cpp:75 description "Starts the AI connection: nothing is contacted until you accept" vs :86 "Nothing is contacted until you choose Compose with AI"; ai_connection.cpp:547-549 accepts and probes 127.0.0.1 on press.
- Expected: One consistent sentence, e.g. "Looks for a model running on this computer, then offers Claude. Nothing leaves this computer until you press Connect."
- Actual: Two different statements.
- Location: src/shell/start_screen.cpp:75
- Fix: Replace the compose_ai description text as above (and the start screen accessible description at start_screen.cpp:64).
- Acceptance test: tests/core_standalone/shell_start_screen_check.cpp asserts the compose_ai description contains "this computer" and "until you press Connect"; fails today.
- Dedup: new

## Leads

### L1-01 Enter anywhere on the start screen (except the recent list) accepts AI
- Suspicion: "Compose with AI" is the dialog's default button (start_screen.cpp:92), so Enter on the "Don't show this again" check box starts the AI flow (loopback probe, Claude dialog), contrary to the MG-171 convention the Connect dialog follows ("Enter never grants network consent", connect_claude_dialog.cpp:73).
- Why not verified: needs a keyboard run of the real window; only loopback is contacted, so it may be intended by the AI-first design.
- What would verify it: test_start_screen: focus `startDontShow`, keyClick Enter, check `flowRunning()`/MockFlow.starts == 1.

### L1-02 Connecting silently changes the person's network mode
- Suspicion: StudioConnectCommitPort::applyProfile sets `NetworkMode::ApprovedRemote` (claude_connect_service.cpp:176-185) and useLocalOffer sets LocalOnly when Offline (ai_connection.cpp:187-190); the connect check itself ignores the stored network mode (connectCheckNetwork, claude_connect_service.cpp:17-32). A person who set "offline" in the Models panel is not told it was changed.
- Why not verified: may be intended (fresh profiles default to offline); not observable without the studio.
- What would verify it: set network mode offline in a temp settings.ini, run the e2e Claude journey with the mock port, then check whether any message names the mode change.

### L1-03 Corrupt or unreadable settings reset AI configuration without telling the person
- Suspicion: loadProviderSettings (providersettings.cpp:133-161) and loadOfferChoice (online_offer_store.cpp:15-19) quietly fall back to Offline/Undecided on damaged or future-version data; the safe default is right, but no message says the stored provider setup was ignored.
- Why not verified: the studio has no settings-file option (F1-08), so a garbage INI cannot be fed to the real program; production settings are in the registry.
- What would verify it: a Qt test that writes a garbage settings.ini (and `providers/version=99`), launches MainWindow, and checks for a status/alert naming the reset.

### L1-04 A failed key check leaves no consent record of the contact that happened
- Suspicion: Pressing Connect sends the key to api.anthropic.com, but consent is recorded only in commit() after success (claude_connect_service.cpp:146-150); an invalid-key attempt is an outbound contact without a durable consent/audit entry.
- Why not verified: may be covered by a separate audit log (MG-176/MG-590 status); not traced further.
- What would verify it: run test_connect_claude_dialog typedErrorShownKeyNeverEchoed with a temp settings file and look for any consent/audit entry for the attempt.

## Environment notes
- Programs from out/rp178/bin with PATH=/c/Qt/6.11.1/msvc2022_64/bin, QT_QPA_PLATFORM=offscreen, timeout 120, APPDATA/LOCALAPPDATA/USERPROFILE/HOME/TEMP/TMP under out/rp178/area1/profile.
- The studio window (`midigenesis_studio.exe`) was NOT run: it ignores the profile variables (QSettings registry HKCU\Software\MidiGenesis\MidiGenesis Studio, which exists on this machine, and AppLocalData via the Windows known-folder API), so even `--smoke-offer-pending` would read the owner's stored choice and open the owner's library database (F1-08). A hash of `reg query HKCU\Software\MidiGenesis /s` was taken before and after all test runs and was unchanged (b5de0f7a...).
- Test programs take the test name as the first argument (`mg_studio_tests.exe --list`, `<test> -functions`, `-o file,txt`); `-functions` alone is rejected. Run and passed: mg_studio_tests test_start_screen 15, test_first_run_accessibility 8, test_ai_connection_e2e 7, test_connect_claude_dialog 9, test_consent_dialog 7, test_offline_fallback_panel 4, test_quick_start_wizard 8, test_ai_connection_wiring 6, test_connection_status_indicator 8; mg_qt_tests test_consent_policy 7, test_claude_connect 11, test_consent 11, test_consent_gate 10, test_local_detect 27, test_key_file 12. Logs in out/rp178/area1/run_*.txt. test_local_detect and test_claude_connect::realGuardedTransportOnLoopback use their own loopback stubs (no LM Studio started, no non-loopback contact).
- No key was typed into any program and Connect was never pressed; no network or provider contact was made.
