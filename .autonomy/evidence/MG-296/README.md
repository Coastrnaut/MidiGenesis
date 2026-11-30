# MG-296 evidence

Acceptance: "Timestamp alignment test and observed integration separate."

| Item | Evidence | Result |
|---|---|---|
| Third-party acquisition before use | `third-party-acquisition.md` | projectM 4.1.8 (LGPL-2.1) source tarball SHA-256 verified against the published digest; GLEW 2.3.1 binaries likewise; outside the repository |
| Red phase | `red-phase-build.log` | new tests compiled, link failed on the 12 missing feed/driver symbols (implementation absent) |
| Timestamp alignment test (default suite) | `ctest-release-full.log` (`cli.av_package`, `oracle.visual_feed_alignment`, `core.visual_feed`) | 0 mismatches over 1758 frames, 4 section cues, 96 beat cues; independent stdlib oracle; mutation of one cue sample is detected |
| Stub-driven loader/driver (no projectM) | `ctest-release-full.log` (`test_projectm_loader`, `visualhost.*`) | passed; stubs are never reported as projectM |
| Observed projectM integration (opt-in, label `real-projectm`) | `projectm_run_report.json` here and `.autonomy/evidence/MG-130/real-projectm/` | 1758/1758 frames on NVIDIA RTX A6000 (GL 3.3 core), 60/60 sampled frames non-blank and distinct, preset loads on the section cue frames; no quality claim |
| Historical gates | `ctest-release-full.log` (`test_visual`, `oracle.visual_fixture`, `oracle.visual_av`, `oracle.visual_av_delayed`) | passed; `tests/fixtures/visual_events_v1.json` unchanged |
| Builds | `build-debug.log`, `build-release.log` (/W4 /WX, -j 16) | exit 0, no warnings |
| Full Release suite | `ctest-release-full.log` | 330/330 passed (real-projectm tests not registered) |
| Core-only (no Qt) | `core-only-debug.log` | build exit 0; 164/164 passed incl. `core.visual_feed`, `cli.av_package`, `oracle.visual_feed_alignment` |
