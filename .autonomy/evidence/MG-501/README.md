# MG-501 Loop region audition - evidence (worktree agent, not a gate record)

Spec Kit: specs/501-mg-501-loop-region-audition (specify, clarify, plan, checklist, tasks, analyze, implement,
converge). Converge appended T011 (external MIDI output refuses loops); done.

| Log | What it shows |
|---|---|
| configure.log | `cmake --preset windows-msvc` exit 0 |
| red-phase-build.log, red-phase.log | build with a stub planner (controller and panel loop code present); `core.loop_region` and `test_loop_region_audition` FAIL; source revision on the first line of red-phase.log |
| build-release.log | Release build of the MG-501 targets and regressions, /W4 /WX clean |
| ctest-release-targeted.log | MG-501 tests plus MG-500 (core and Qt), test_transport_service, test_transport_state, test_layered_roll_audition_bridge (7/7) |
| build-release-converge.log, ctest-release-converge.log | after converge task T011 (2/2) |
| core-configure.log, core-build-release.log, ctest-core-release.log | Qt-free core preset in Release: all five candidate comparison checks (MG-497..501) |
| research-check.log | S884 registered |
| ux-capability-check.log | capability map: 0 orphans, 0 stale |
| ctest-governance-docs.log | `ctest -R "^(governance|docs)\."` |

Exact map: tests/core_standalone/loop_region_check.cpp writes the bar starts and seconds by hand for a 14-bar song with
90 BPM from bar 9 (stored as a MIDI tempo of 666667 microseconds per quarter, so a 90 BPM quarter is exactly 0.666667 s;
the first oracle draft used 2/3 s and failed by 2.7 microseconds at bar 11, which is recorded here rather than hidden)
and 3/4 from bar 11; ticks match exactly for every bar and window, seconds within 1 microsecond.

No unrelated change: test_loop_region_audition checks renders and loads unchanged, the PCM fingerprint unchanged, both
input songs byte-identical, a refused request keeping the loop, and clear removing exactly the loop.
[LOGICAL] transport without an output device; [ACTUAL] PCM fingerprint of the product renderer; [MOCK] the external
MIDI port for the refusal; [OWNER-PENDING] listening on speakers.

Not run / not claimed: Debug build, full suites, real audio or MIDI device, human listening.
Configure logs: local user-profile paths replaced by `<user-profile>/`.
