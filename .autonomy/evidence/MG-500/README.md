# MG-500 A/B playback - evidence (worktree agent, not a gate record)

Spec Kit: specs/500-mg-500-a-b-playback (specify, clarify, plan, checklist, tasks, analyze, implement, converge).
Converge appended T013 (song owner preempted exactly once; same-side switch is a no-op); done.

| Log | What it shows |
|---|---|
| configure.log | `cmake --preset windows-msvc` exit 0 |
| red-phase-build.log, red-phase.log | build with stub pair/switch planning (the first attempt in the file history failed to compile the test's PCM hash helper, fixed in the test); `core.ab_audition` and `test_ab_audition` FAIL; source revision on the first line of red-phase.log |
| build-release.log | Release build of the MG-500 targets and the transport/MIDI regression targets, /W4 /WX clean |
| ctest-release-targeted.log | MG-500 tests plus test_transport_service, test_transport_cache, test_transport_state, test_midi_output (6/6) |
| build-release-converge.log, ctest-release-converge.log | after converge task T013 (2/2) |
| core-configure.log, core-build-release.log, ctest-core-release.log | Qt-free core preset in Release, `core.ab_audition` and `core.compare_sync` |
| research-check.log | S883 registered |
| ux-capability-check.log | capability map: 0 orphans, 0 stale |
| ctest-governance-docs.log | `ctest -R "^(governance|docs)\."` |

Evidence classes printed by test_ab_audition:

- [LOGICAL] the TransportService ran without an output device (`useDevice = false`): positions, play state, owner and
  event order (Stopped before Played on every switch; no Preempted between the two sides).
- [ACTUAL] SHA-256 fingerprints of PCM rendered by the product renderer on this host (A and B differ; switching back
  to A reuses the identical fingerprint without a new render).
- [MOCK] the MG-523 MockMidiOutputPort with a MOCK clock: after a switch the safe reset precedes the other side's
  messages, only B note-ons follow it, and nothing is left sounding after stop.
- [OWNER-PENDING] listening on speakers or a hardware synthesizer: not performed, not claimed.

Not run / not claimed: Debug build, full suites, real audio device, real MIDI device, human listening.
Configure logs: local user-profile paths replaced by `<user-profile>/`.
