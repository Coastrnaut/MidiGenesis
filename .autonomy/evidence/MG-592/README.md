# MG-592 AI song creation flow: evidence

Worktree agent run, 2026-12-01/02. A scripted mock provider (`ai::ScriptedModelProvider`, isMock true) was injected at
the flow's provider seam; no real provider was contacted and nothing here describes a real model. The real-provider run
of this flow is MG-606/MG-607 (owner spend cap).

Sequencing divergence: built after MG-593 (LLM planning in song sessions), which the plan orders after it, because the
flow uses that planner. MG-585..MG-591 were built in parallel: the start screen (MG-586) calls
`MainWindow::composeWithAi()`; the connection work (MG-587..MG-590) replaces `AiSongFlow::setProviderSource` (default:
the composer session's consent-gated provider, `ComposerSessionService::grantProvider()`).

| File | What it shows |
|---|---|
| red-phase.log, build-release-red.log | `core.ai_song_flow` and `test_ai_song_flow` failing against the core stub (the whole Release build compiled) |
| configure.log, build-release.log | Release configure and build, /W4 /WX |
| ctest-release.log | the feature tests plus composer accessibility, composer access catalogue, dock consolidation, composer journey (MG-466), composer session, plan card, plan editor, brief, focus traversal, naming, keyboard action map, journey follow-ups, plan editing, composer checks, accessibility gate, shell parity, UX and docs checks |
| core-build-release.log, ctest-core-release.log | Qt-free core (Release) build and `core.ai_song_flow` / `core.llm_song_plan` / plan editing |
| source-revision.txt | base commit; the feature's changes are the commit that adds this folder |

What `test_ai_song_flow` demonstrates (offscreen window over a real SQLite song workspace):
1. Compose with AI opens the AI composer; its first tab "Compose with AI" lists the five steps as text.
2. The brief is saved before anything is asked; the plan request is recorded and the checked plan stored before the
   flow shows it (the counts of stored request/result events are read inside the `planReady` handler).
3. The proposal appears in the plan card (source named, "mock") and in the plan editor (unsaved draft); main unchanged.
4. Approval of the person's edited plan: plan saved, provenance "model, edited", session started with the guided plan
   approval and ready tasks; the composer session generates through the roles from the approved plan (mock labelled).
5. Staged changes are listed for approval (persisted by MG-330 before the session view lists them); one approval
   changes main by one version authored by the person.
6. Reopening derives the step from the saved work; the new mock is never called.
7. Fallback: with no connection the reason is announced in the step tab (and the MG-537 alert center); Continue
   offline appears and only then makes the built-in plan (source offline_fallback with the reason); nothing is sent.

MG-466 divergence ("the full draft is still made by the offline workflow; the plan editor is pre-filled but not
started"): closed by MG-593 + MG-592 - the song session's plan comes from the connected model through the planner, the
plan editor's reviewed plan is started as the song session, and the song is generated through the roles from it. The
MG-466 journey test itself is historical evidence and is unchanged.

Follow-up found on the SQLite path (MG-452): `PlanEditor::save`, `reject`, `createAlternative` and `start` read the
plan record back while their committed write transaction object was still alive; the SQLite store allows one
transaction at a time (`ws.store.busy`), so a save on a song workspace failed after committing. The transaction is now
released before the read-back (memory-store behaviour unchanged). Found by `test_ai_song_flow`; covered by it and
`core.plan_editing`.

Entry point hand-off (convergence T017): `MainWindow::composeWithAi()` is the entry point; the start screen button
(MG-586) and the menu / command-palette bindings (MG-584/MG-598, owners of the command catalogue) call it. Until they
land, the AI composer's first tab "Compose with AI" (View > Panels > Composer session) is the reachable path.

Limitations: generation reuses the MG-221/MG-330 composer session (coordinator roles over the MGL plan); the durable song
session started at approval records the plan's tasks and approval. Nothing here measures musical quality, and the
offscreen run is not a screen-reader walkthrough.

## Amendment 2026-12-02: Round 4 integration

`AiSongFlow::setProviderSource` now uses the studio's connection (`StudioAiConnection::songConnection`): the configured
Claude or local profile through the MG-482 factory chain (consent gate, budget from the MG-588 derived parameters, audit;
entry points `studio_compose_claude` / `studio_compose_local`), after the MG-585 online-offer and consent checks, instead
of the composer-session provider default. The start screen enters `composeWithAi()` after Connected, and File > Compose
with AI (`actionComposeWithAi`, Alt+F, P) is the menu and palette entry. `test_ai_connection_e2e` drives start screen ->
Compose with AI -> fake key -> mock models list -> plan through the chain -> approve -> generation, and the local path
(mock loopback LM Studio, context 66048) with the plan request going to that loopback server only. Evidence:
`.autonomy/evidence/MG-586/integration-20261202/`.
