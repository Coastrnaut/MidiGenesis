# MG-505 Revision request - evidence (worktree agent, not a gate record)

Spec Kit: specs/505-mg-505-revision-request (specify, clarify, plan, checklist, tasks, analyze, implement, converge).
Converge appended T012 (the host's sender now runs on a worker thread; the dispatch is recorded before and finished
after on the UI thread, signalled by revisionFinished) and T013 (panel resend of an uncertain request with and without
the charge acknowledgement); both done.

| Log | What it shows |
|---|---|
| configure.log | re-run of `cmake --preset windows-msvc` to pick up the new sources |
| red-phase-build.log, red-phase.log | build with stub definitions; `core.revision_request` FAILS and the panel test does not link (stub; stale moc list fixed afterwards by removing the autogen timestamp); source revision on the first line of red-phase.log |
| build-release.log, ctest-release-targeted.log | Release build and `core.revision_request`, `test_revision_request_panel`, `core.inline_correction`, `core.region_instructions`, `core.candidate_store`, `core.preference_feedback`, `core.candidate_annotations` (7/7) |
| build-release-converge.log, ctest-release-converge.log | after converge tasks T012/T013 (2/2) |
| core-build-release.log, ctest-core-release.log | Qt-free core preset in Release, five candidate comparison and correction core checks (5/5) |
| research-check.log | S893 registered |
| ux-capability-check.log | capability map: 0 orphans, 0 stale |

During implementation: the first run aborted because the test used a provider profile id that is not of the opaque
'pp_' + 16 hex form; the test now uses `pp_00000000000000a1` (an unexpected exception is now reported by the check).
The panel's spoken names "Typed edit" / "Amount of the typed edit" were renamed because the naming scan flags names
ending in the control type.

What the fixtures are: scripted candidates and scripted provider replies built with `roleResultDocument`, labelled mock;
the test sender is a local function. No provider (Claude or local Qwen) was contacted, and no provider attempt rows
were created. The consent check in tests is a stand-in function for the host's consent gate.

Not run / not claimed: Debug build (lead gate and CI), full suites, a real provider revision (optional owner check),
screen-reader session, human walkthrough.
Configure logs: local user-profile paths replaced by `<user-profile>/`.
