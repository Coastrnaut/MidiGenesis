# MG-593 LLM planning in song sessions: evidence

Worktree agent run, 2026-12-01. Scripted mock providers only (`ai::ScriptedModelProvider`, isMock true); no real
provider was contacted and no result describes a real model. Real validation stays with MG-606/MG-607 (owner cap).

Sequencing divergence: MG-593 is built before MG-592 (its declared predecessor) because the MG-592 flow needs this
planning engine (lead instruction 2026-12-01). MG-585..MG-591 were built in parallel; this feature reaches them only
through seams (the provider handed to the planner; `FallbackAnnouncement` for the MG-590 notice).

| File | What it shows |
|---|---|
| red-phase.log | `core.llm_song_plan` failing against the stub implementation |
| configure.log, build-release.log | Release configure and build of the worktree, /W4 /WX |
| ctest-release.log | the feature test plus regression selections (plan editing, sessions, guided mode, brief, offline fallback, lead composer) |
| core-configure.log, core-build-release.log, ctest-core-release.log | Qt-free core (Release) first build: 5/5 targeted tests passed, but the build reported exit 1 because a CMake list edit made in the same worktree during the build re-ran configure concurrently (MSB8066 "Custom build for tests/CMakeLists.txt"; CPack configure_file race) |
| core-build-release-rerun.log, ctest-core-release-rerun.log | the clean core rerun: build exit 0 (/W4 /WX), 5/5 targeted tests (`core.llm_song_plan`, plan editing, guided mode, session service, brief, offline fallback) |
| source-revision.txt | base commit; the feature's changes are the commit that adds this folder |

What is demonstrated (all by `core.llm_song_plan`, memory store):
- Plan provenance recorded: source, provider, kind, model, mock flag, attempts, repair turns, reported usage, request
  digests, reply/MGL/draft/brief hashes; adoption adds plan, revision, edited flag and session (`provenanceOf`).
- Invalid plans refused with reasons: no MGL, empty, over 64 KiB, MGL errors, no sections, more than 64 sections (plan
  editor diagnostics); one repair turn at most; provider failures, refusals and truncation never repaired.
- Write-ahead: each request is durable before its send (spy provider counts the stored request events at send time); a
  failed record sends nothing.
- Offline engine only on visible fallback: refused without a shown announcement; recorded as `offline_fallback` with the
  announced reason.
- Starting tasks from the approved plan: person only, once; the session's tasks equal the plan preview; guided plan
  approval recorded; tasks without prerequisites are ready, the others queued.
- Reopen: a request without a result is listed uncertain; nothing is resent.

MG-466 divergence ("the song session drafts offline only"): the planning half is closed here (the song session's plan
comes from the connected model); the generation half and the start-screen flow are MG-592.

Field rule (convergence T018): the model supplies the title, tempo, metre and sections, and the key only when the person
left it empty; the person's prompt, genre, mood, target duration, instruments, constraints and enabled kinds are kept;
the person can change any value in the review before approving.

Unrelated failure in the regression selection: `governance.ledger_extend_negative`
(`test_pre_extend_valid_with_round4_planned`: "current feature invalid") exercises the lead's ledger tooling, which this
feature does not touch (no ledger, script or plan change); left for the lead. 118/119 of the selection passed.

Limitations: the request journal of MG-339..341 is task-bound, so plan requests use their own write-ahead events with
the same rules; nothing here measures plan quality.
