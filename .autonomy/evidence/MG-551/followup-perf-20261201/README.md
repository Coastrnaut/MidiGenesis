# MG-551 follow-up: 1,000,000-note path (owner "Optimize 1M-note path", 2026-12-01)

Host: Intel Core i9-14900K, 32 logical processors, 64 GiB, Windows 11 26H2, Qt 6.11.1, MSVC Release. Other agents built on
the host throughout; loads are recorded per run and in `docs/round3/performance/gate.md`.

- `profile-notes1m-before.txt`, `profile-notes1m-after-step1.txt`, `profile-notes1m-paint-split.txt`,
  `profile-notes1m-after.txt`: ad-hoc profiling harness output (timings of the codec, validation, scene build, open,
  editor refresh, drag release and paint split by batch class). The harness was a temporary executable and is not kept.
- `red-phase.log`: the new recovery and scene checks against the implementation with reuse disabled (both fail).
- `outline-strips-red.log`: the pixel-identity check catching the remaining differences of a first strip rule (1x2 and
  2x1 outlines); the final rule keeps those on drawRect.
- `before/`, `after/`: gate runs (`scripts/run-performance-gate.ps1 -Only frame,interaction,startup`); `before/NOTE.md`
  explains the recorded revision of the baseline executables.
- `ab-startup-notes100k/`: interleaved before/after/before/after startup runs on a quiet host.
- `green-core-release.log` (440/440 Qt-free core Release tests), `green-release-targeted.log` (207/207 Release tests
  matching roll, scene, workspace, recovery, document, envelope, validation, startup, journeys and perf smokes).
