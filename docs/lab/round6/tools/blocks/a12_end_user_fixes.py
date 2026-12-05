"""Round 6 design block A12: end-user fixes from the RP-178 bug and usability audit (2026-12-04).

Source: docs/lab/eng-support/bug-audit/summary.md and verification.md (103 verified findings; every blocker and major
repeated by the research lead). Engineering accepted the placements on 2026-12-04: the small findings run as chores
(chore/rp178-*), and the eight groups below became MG-828..MG-835 (provisional numbering, groups A-H in this order).
Every feature names the finding ids it closes; each finding's reproduction, file:line and acceptance test are in the
area files docs/lab/eng-support/bug-audit/area-<n>-*.md.
"""
from r6_features import F, PH, THEMES, R
from r6_themes import th, OFF

PH.update({"AF": "Round 6 end-user fixes (RP-178 audit)"})
THEMES.update({"T33": "End-user reliability"})

BA = "docs/lab/eng-support/bug-audit/"

th("T33", "C07-R3, C08-R1, C08-R4, C09-R3, C10-R1, C11-R3, C12-R1, C12-R3, C12-R4, C19-R1, C20-R4",
   "The failure, cancel and recovery paths a person meets in the studio, the workspace CLI and the tool servers behave "
   "as the owner rules and the guides say, and each one is held by a test that fails when it regresses.",
   "A finding of the RP-178 audit still reproduces with its own reproduction after the round, or its named test passes "
   "with the defect planted back.",
   "The RP-178 audit on research/paper b12537c8 (main f75e3cb3): 103 verified findings, area files and the lead's "
   "verification table as the baseline list; the full suite (1187 studio tests) passed with all of them present.",
   OFF, "The owner asked for the software to be easy and fully tested for end users (2026-12-04); the audit found the "
        "failure paths mostly untested (45 of 117 covered) and several owner-rule gaps on cancel, spend and drafts.",
   "Support: the paper may describe the cancel, spend, lock and draft guarantees as tested on the shipped paths. Null: "
   "not applicable (fix features). Contrary: a guarantee cannot be met and is narrowed in the guides and the paper.")

F(252, "Start-screen connection: explain local detection, cancel restores the offer", "AF", [R + "001"], "T33",
  "build", "offline", ["C10-R1", "C11-R2"], [],
  ["src/gui/ai_connection.cpp", "src/gui/start_screen.cpp", "src/core/online_offer.cpp", "tests/gui/"],
  "Close RP-178 F1-01 and F1-02 (" + BA + "area-1-first-run.md). (1) StudioConnectionFlow::onDetected "
  "(src/gui/ai_connection.cpp:559) passes the detection result to the Connect Claude step: for NoServer, NoChatModel, "
  "SeveralModels, TokenRequired and Malformed the dialog's status line shows the detection sentence (local_detect.cpp "
  "texts) and offers 'Open AI settings' and 'Compose offline' next to the key field, so a person who wanted the local "
  "model is never sent to a paid key without a reason. (2) The flow snapshots the online-offer policy (mode and target) "
  "at start and restores it on Cancel (a core OnlineOfferPolicy::withdraw() returns to the previous mode without an "
  "announcement); claudeAccepted_ is reset when nothing connected; the start screen and File > Connect AI then read "
  "'Not connected', never 'Connecting to ...'. Owner rule MG-585: nothing is accepted until the person accepts; no "
  "provider is contacted by either change",
  ["gui.r6_connect_local_not_ready_explained", "gui.r6_connect_cancel_restores_offer",
   "core.r6_online_offer_withdraw"],
  "with a scripted detect runner returning each non-Found state the Connect Claude dialog's status text contains that "
  "state's sentence and an Open AI settings button; cancelling the real studio flow (not a mock flow) leaves "
  "onlineOffer().mode() equal to its value before the flow and the start-screen state text starting with 'Not "
  "connected'; zero outbound connections in both tests; tests named here pass",
  [".autonomy/evidence/<MG>/connection-flow.md"],
  "Behaviour: the person sees why the local model was not offered, and Cancel leaves the session exactly as it was.",
  "A non-Found detection opens the key dialog with an empty status, or Cancel leaves the policy Accepted.",
  "Scripted detect runners for the five non-Found states; the real StudioConnectionFlow under QT_QPA_PLATFORM=offscreen.",
  [("Does any test contact a provider?", "No: scripted detect runners and a scripted Claude connect only."),
   ("Why not reuse test_start_screen::cancelledFlowChangesNothing?", "It uses a MockFlow that never calls accept, so "
    "it cannot see F1-02; the new test drives the real flow.")],
  "Studio and core changes; mg_core stays Qt-free (the withdraw() call is in core, the dialog in src/gui); the "
  "core-release build and tests prove it.")

F(253, "Locks by track identity, not track name", "AF", [R + "001"], "T33", "build", "offline",
  ["C07-R3", "C07-R4"], [],
  ["src/orchestration/state.cpp", "src/workspace/", "tests/r6/locks_identity/"],
  "Close RP-178 F2-02 (" + BA + "area-2-workspace.md): lockViolations (src/orchestration/state.cpp:337) finds tracks "
  "by name, so two tracks with the same name (common after MIDI import) freeze each other and a tempo-only change is "
  "refused. Match tracks by their stable track id (add one where the workspace schema lacks it, with a migration that "
  "assigns ids in stored order and a migration test); keep the name only for messages, and name the track by name and "
  "position in the refusal text. Import keeps duplicate names but gives each track its own id",
  ["core.r6_lock_by_track_id", "core.r6_lock_duplicate_names", "core.r6_lock_id_migration"],
  "in a workspace with two tracks named Piano, locking the second refuses an edit of the second and allows an edit of "
  "the first and a tempo-only change; a workspace stored before the change opens with ids assigned in stored order and "
  "the same locks in force; existing lock tests still pass; tests named here pass",
  [".autonomy/evidence/<MG>/lock-identity.md"],
  "Behaviour: a lock protects exactly the track it was set on.",
  "An edit of an unlocked same-named track is refused, or a migrated workspace loses or moves a lock.",
  "The RP-178 duplicate-name file (two tracks named Piano) and a canon fixture with a renamed track.",
  [("Does the schema change?", "Only if tracks lack a stable id; then a numbered migration with a test, preserving "
    "every stored lock.")],
  "Workspace and orchestration changes in mg_core, Qt-free; the core-release build and tests prove it.")

F(254, "MIDI fidelity: markers, key changes and one export report for every MIDI path", "AF", [R + "001"], "T33",
  "build", "offline", ["C08-R1", "C08-R4"], [],
  ["src/midi/smf.cpp", "src/cli_ws/ws_cli.cpp", "src/cli/main.cpp", "src/cli/mgl_cli.cpp", "src/composer/album.cpp",
   "src/mcp/export_tools.cpp", "tests/r6/midi_fidelity/"],
  "Close RP-178 F3-01, F3-02 and F3-04 (" + BA + "area-3-midi-render.md). (1) Import reads FF 06 markers into song "
  "sections (or reports each one it cannot use) instead of skipping them (smf.cpp:429). (2) Import keeps key changes "
  "and key signatures on any track as song key changes; a file with conflicting keys reports the choice; no key is "
  "invented (the chore that stops invented key and tempo, chore/rp178-smf-export, lands first). (3) Every MIDI export "
  "path (ws export, generate --out, midi-export, mgl compile, album export, MCP export tools) returns the same export "
  "report the legacy bundle prints (same-pitch overlap rewrites, key approximations), on stderr for the CLIs and as "
  "result fields for MCP. Item 3 extends passed MG-648 under a new id; it does not reopen it",
  ["core.r6_smf_import_markers", "core.r6_smf_import_key_changes", "cli.r6_export_report_every_path",
   "unit.r6_mcp_export_report"],
  "a composed song exported to .mid and imported again keeps its section names and bars; a file with a key change at "
  "bar 5 and a key on track 2 imports both; each of the six export paths prints or returns the same rewrite and "
  "approximation lines for the RP-178 overlap fixture; tests named here pass",
  [".autonomy/evidence/<MG>/midi-fidelity.md"],
  "Behaviour: a MidiGenesis song survives export and re-import with its form and keys, and no export changes notes "
  "without saying so.",
  "A round trip loses a section or key change without a report line, or one export path stays silent on a rewrite.",
  "The RP-178 hand-made SMF files (markers, key change, key on track 2, same-pitch overlap) and a composed song.",
  [("Relation to MG-648?", "MG-648 passed for the bundle; this new id extends the report to the other paths "
    "(never a reopen, cycle-time rule 8)."),
   ("Is the export format changed?", "No bytes change for files without markers, key changes or rewrites.")],
  "Core MIDI, CLI and MCP changes; mg_core stays Qt-free; the core-release build and tests prove it.")

F(255, "MGL: one validation for CLI and MCP, and a sounding PICKUP", "AF", [R + "001"], "T33", "build", "offline",
  ["C01-R2", "C05-R3"], [],
  ["src/mgl/", "src/mcp/", "docs/mgl/model-reference.md", "tests/r6/mgl_parity/"],
  "Close RP-178 F4-01 and F4-04 (" + BA + "area-4-mgl.md). (1) MCP mgl.validate in midigenesis_mcp and "
  "midigenesis_ws_mcp runs the same compile-stage checks as `midigenesis mgl validate` (for example "
  "mgl.arr.too_many_tracks is an error in both), returns the same codes, severities, lines and hints, and states "
  "`ok:false` whenever the CLI would exit 5. (2) PICKUP places the pickup material in the pickup bar (or the "
  "reference states PATCH ... BAR 0 as the only way and the compiler warns when a THEME starts on the bar after a "
  "PICKUP); the model-reference pickup_melody example sounds its pickup note before the first downbeat",
  ["unit.r6_mcp_validate_matches_cli", "core.r6_mgl_pickup_sounds", "docs.r6_model_reference_pickup"],
  "for every plan in the RP-178 MGL corpus (53 mistake plans plus the guide examples) the MCP and CLI validate results "
  "agree on ok and on the set of (code, severity, line); the pickup_melody example compiles with its first note before "
  "bar 2's downbeat; tests named here pass",
  [".autonomy/evidence/<MG>/mgl-parity.md"],
  "Behaviour: a plan that validates over MCP compiles, and a pickup sounds where the guide says.",
  "MCP says ok for a plan the CLI refuses, or the pickup bar is silent.",
  "The RP-178 MGL corpus (out/rp178/area4 inputs copied into tests/r6/mgl_parity fixtures) and the reference examples.",
  [("Does the MGL language change?", "Only PICKUP placement; existing goldens that depend on it are re-pinned with "
    "the change listed.")],
  "MGL and MCP changes in mg_core and the MCP hosts; Qt-free; the core-release build and tests prove it.")

F(256, "Provider cancel and timeouts: one cancel stops one request, paid answers are kept", "AF", [R + "001"], "T33",
  "build", "offline", ["C12-R3", "C12-R4"], [],
  ["src/ai/budget.cpp", "src/gui/ai_song_flow.cpp", "src/gui/composer_session.cpp", "src/orchestration/role.cpp",
   "src/orchestration/cancellation.cpp", "tests/r6/provider_cancel/"],
  "Close RP-178 F5-01, F5-02 and F5-03 (" + BA + "area-5-orchestration.md). (1) Cancelling an AI request cancels that "
  "request only: BudgetedProvider's cancelled flag (budget.cpp:228) is per request or reset when the next request "
  "starts, so later plan, role and context requests are sent (today they are refused until reconnect). (2) Composer "
  "session Cancel and window close cancel the in-flight provider request through the existing ProviderBinding "
  "(cancellation.cpp:84) and return within 2 s; an uncertain request is recorded as uncertain, never resent. (3) The "
  "role deadline (role.h maxMillis 60000) is no shorter than the provider timeout (120 s Claude, 300 s local), and an "
  "ok answer that arrives after a deadline is stored as a late result with its cost, not discarded",
  ["core.r6_cancel_is_per_request", "gui.r6_composer_cancel_stops_request", "core.r6_role_late_answer_kept"],
  "with a scripted slow provider: after one cancelled request the next request is sent and answered; composer Cancel "
  "and close return within 2 s and the scripted provider sees the cancel; an answer at 90 s is kept with its token "
  "count and cost; zero real provider calls; tests named here pass",
  [".autonomy/evidence/<MG>/provider-cancel.md"],
  "Behaviour: Cancel stops what the person cancelled, and nothing paid for is thrown away.",
  "A request after a cancel is refused, close waits for the provider timeout, or a late ok answer is dropped.",
  "A scripted provider with programmable delay and cancel observation; the existing mock transport.",
  [("Does this touch the no-resend rule?", "It keeps it: an uncertain request is recorded and held for the person, "
    "never resent automatically."),
   ("Real provider runs?", "No; scripted providers only, 0 USD.")],
  "AI, orchestration and studio changes; mg_core stays Qt-free; the core-release build and tests prove it.")

F(257, "Spend safety: limits, cost panel and request journal on every AI path", "AF", [R + "001"], "T33", "build",
  "offline", ["C12-R1", "C11-R3"], [],
  ["src/gui/mainwindow.cpp", "src/gui/provider_studio.cpp", "src/gui/cost_token_panel.cpp", "src/ai/provider_factory.cpp",
   "src/orchestration/role.cpp", "src/gui/composer_session.cpp", "tests/r6/spend_safety/"],
  "Close RP-178 F5-04, F5-05 and F5-06 (" + BA + "area-5-orchestration.md). (1) The Provider Studio session cost, "
  "request and token limits (budgetLimitsFor, priceTableFor) apply to every product chain: the composer supplier "
  "(mainwindow.cpp:404-447) and the AI song flow pass them to the provider factory instead of the unlimited defaults "
  "(provider_factory.cpp:182-186). (2) Every product chain records spend in the song's budget ledger, so the Cost and "
  "tokens panel shows the real total instead of 'Nothing has been spent'. (3) Every role request, including the "
  "single-request path (role.cpp:388), is journalled before it is sent, paused on a save failure and flagged uncertain "
  "on reopen, as the durable tool loop already does",
  ["gui.r6_composer_respects_session_limits", "gui.r6_cost_panel_shows_spend", "core.r6_role_request_journalled"],
  "with a scripted priced provider: a composer request beyond the session cost limit is refused before sending; after "
  "two scripted requests the cost panel shows their summed cost; a single-request role call leaves an intent record "
  "before the scripted send and an uncertain record when the save fails; zero real provider calls; tests named here pass",
  [".autonomy/evidence/<MG>/spend-safety.md"],
  "Behaviour: the limits the person sets hold on every AI path and the spend shown is the spend made.",
  "A composer request passes a set limit, the panel shows zero after spend, or a role request has no record before "
  "sending.",
  "A scripted provider with a price table; a planted save failure.",
  [("Owner spend rules?", "Unchanged and enforced on more paths; no new spend, 0 USD in tests.")],
  "Studio, AI and orchestration changes; mg_core stays Qt-free; the core-release build and tests prove it.")

F(258, "Drafts and provenance: promote merges, approvals name their author, compose rounds run", "AF", [R + "001"],
  "T33", "build", "offline", ["C09-R3", "C19-R1", "C06-R1"], [],
  ["src/gui/collaborative_mode.cpp", "src/gui/composer_session.cpp", "src/orchestration/coordinator.h",
   "src/composer/full_song_workflow.cpp", "src/cli_ws/ws_cli.cpp", "tests/r6/drafts_provenance/"],
  "Close RP-178 F5-07, F5-08 and F5-09 (" + BA + "area-5-orchestration.md). (1) Studio 'Promote draft' "
  "(collaborative_mode.cpp:212-228) uses the same three-way merge as `midigenesis_ws promote`, shows conflicts, and "
  "never drops main edits made after the draft was created. (2) Each approval records the author of the approved "
  "change (provider and model for AI proposals, 'person' or 'offline engine' otherwise): SessionProposal carries its "
  "provenance (coordinator.h:101-113). (3) `midigenesis_ws compose --rounds N` runs its rounds on the default presets "
  "(today every round stops at no_candidate), and when a round stops it prints and returns the stop reason and detail "
  "(orch.revision.infeasible with its findings count)",
  ["gui.r6_promote_merges_main_edits", "core.r6_approval_provenance", "cli.r6_compose_rounds_run"],
  "a main edit made after a draft was created survives studio promotion (or is shown as a conflict); an offline "
  "change approved in an AI session is recorded with author 'offline engine'; `compose --rounds 2 --seed 7` creates at "
  "least one review job and draft branch, and a stopped round prints its reason and detail; tests named here pass",
  [".autonomy/evidence/<MG>/drafts-provenance.md"],
  "Behaviour: promoting a draft never loses work, the record says who made each change, and revision rounds run.",
  "Promotion drops a main edit, an offline change is credited to a provider, or compose rounds stop silently.",
  "Workspaces with a draft and a later main edit; scripted AI and offline proposals; the four RP-178 compose inputs.",
  [("Autonomous mode?", "Unchanged: it still works on a draft branch and needs explicit promotion by the person.")],
  "Studio, orchestration, composer and CLI changes; mg_core stays Qt-free; the core-release build and tests prove it.")

F(259, "Test-suite honesty and end-user failure-path tests", "AF", [R + "001"], "T33", "build", "offline",
  ["C20-R4", "C06-R4"], [],
  ["tests/", "tests/r6/end_user_paths/", "scripts/check_test_honesty.py"],
  "Close RP-178 F7-01, F7-02 and lead L7-04 (" + BA + "area-7-coverage.md) and add tests for the failure and edge flows "
  "the audit found untested (" + BA + "verification.md coverage addendum: 117 flows, 45 covered). (1) CLI error-path "
  "tests check the documented exit code, not any non-zero code (cli.usage_exit_code checks 2). (2) Approval-flow "
  "tests fail, not skip, when their fixture stages no change. (3) A governance check lists every "
  "PASS_REGULAR_EXPRESSION test that would pass with a non-zero exit and requires an explicit reason for each (557 "
  "today). (4) Add end-to-end tests for the top failure paths: close after a failed save, File > New with a workspace "
  "open, approve then Undo, AI Regenerate/Vary/Revise from the main window, compose on an empty folder, and import of "
  "each RP-178 SMF edge file, each failing on the defect it guards",
  ["governance.r6_test_honesty", "cli.r6_exit_codes_exact", "gui.r6_end_user_failure_paths",
   "cli.r6_end_user_failure_paths"],
  "each changed or new test fails once on a planted defect (recorded in the evidence) and passes on main; the honesty "
  "check fails on a planted test that ignores its exit code without a reason; no product behaviour changes; tests "
  "named here pass",
  [".autonomy/evidence/<MG>/planted-defects.md"],
  "Behaviour: a test passes only when the behaviour it names works, and the main failure paths a person meets are "
  "tested the way the person meets them.",
  "A named test passes with its planted defect, or a regex test that ignores its exit code passes the honesty check.",
  "Planted defects per test; the RP-178 reproductions as fixtures.",
  [("Does this fix the product defects?", "No: the other RP-178 features of this block and the RP-178 chores fix them; this feature adds the "
    "tests that hold them and fixes the suite itself.")],
  "Tests, fixtures and one governance script; no product source change, mg_core stays Qt-free; the core-release build "
  "and tests prove it.")
