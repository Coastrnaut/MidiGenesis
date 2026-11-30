# MG-130 real-validation: observed projectM integration (recorded with MG-296)

Status: **observed** on the development host, 2026-11-30. This is separate from the MG-296 timestamp
alignment test (`oracle.visual_feed_alignment`, default suite). Facts only (counts, timings, checksums); no claim
about visual quality. VisualCore integration: **not performed** (VisualCore not available on this host).

## What ran

- Library: libprojectM **4.1.8**, built from the official v4.1.8 source release (LGPL-2.1) with MSVC, installed
  outside the repository at `%LOCALAPPDATA%\MidiGenesis\third_party\projectm\4.1.8\install\bin\projectM-4.dll`,
  SHA-256 `e3331b8d18133255a54b12c8691e2679b31b0c405cbb80a6908d86eb8b2b73d3`; runtime dependency GLEW 2.3.1
  (official binaries) next to it. Acquisition record: `.autonomy/evidence/MG-296/third-party-acquisition.md`.
- Piece: `midigenesis generate --preset synthwave --seed 296 --form intro:4,verse:8,chorus:8,outro:4`, then
  `midigenesis av` (MG-131 package + MG-296 feed, 30 fps): 58.6 s, 44.1 kHz stereo, 1758 feed frames, 4 section cues,
  96 beat cues. `visual_feed.json` and `av_manifest.json` here are that package (preview.wav SHA-256
  `adb65bbba6990ee3905f43c0cf065404126dfa2749eef05a1035ab94d13f801a`, feed SHA-256
  `e7c870d9d6b9e5ea510c26e35f86f0d9a2b1e900a6510ec63d321d424b00eaa4`).
- Host: `midigenesis_visualhost render` (Release), loading the library at runtime from the configured absolute path,
  OpenGL 3.3 core context on a never-shown window, presets = the 38 minimal test presets shipped in the official
  projectM source release (`presets/tests`, referenced in place, not copied).
- Command: `cmake --preset windows-msvc -DMIDIGENESIS_PROJECTM_LIBRARY=... -DMIDIGENESIS_PROJECTM_PRESETS=...`,
  `ctest --preset windows-msvc-release -L real-projectm -V` (option reset to empty afterwards).

## Result (`projectm_run_report.json`, log `ctest-real-projectm-release.log`)

| Fact | Value |
|---|---|
| CTest | `real_projectm.package`, `real_projectm.render`: 2/2 passed |
| GL | `3.3.0 NVIDIA 596.72`, renderer `NVIDIA RTX A6000/PCIe/SSE2`, core profile; GLEW init `ok` |
| Frames rendered | 1758 of 1758 (whole piece), 640x360 |
| PCM submitted | 2 584 260 samples per channel (= all audio samples, per-frame ranges from the feed) |
| Preset loads | frame 0 `000-empty.milk` (section 0), 288 `001-line.milk` (1), 864 `100-square.milk` (2), 1440 `101-per_frame.milk` (3) = feed section cue frames 0/288/864/1440 |
| Sampled frames | 60 (every 30th + last), 60 non-blank, 60 distinct SHA-256 |
| Frame time (ms) | min 0.188, median 0.237, p95 0.335, max 54.3 (first frames include shader compilation); total 679 ms |
| Library reported version | 4.1.8 (also `probe-release.log`) |

Frame checksums are not reproducible across runs (projectM uses its own clock and randomness: run 1 frame 0
differs from the final run's frame 0); they demonstrate non-blank, changing output only.

## Attempts (all kept)

1. `run1-debug-host-gpu-session-report.json`: earlier manual run with the Debug host from the in-progress tree
   (before GL strings were captured and before path normalization): 240 frames, 9/9 sampled frames non-blank
   and distinct, version 4.1.8, same library hash and same package (feed SHA-256 above). GL strings empty there
   (host bug, fixed).
2. `attempt1-failed-forward-slash-path.log`: first CTest run failed: Windows error 126 because the CMake-supplied
   path used forward slashes, which `LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR` does not accept. Fixed in the loader
   (path normalized) with a test.
3. `attempt2-release-ctest-software-gl-refused.log`: while the owner's session was disconnected only Qt's software
   fallback (Mesa llvmpipe, OpenGL 3.0) was available; the host refused with exit 5 (no pass recorded).
4. `ctest-real-projectm-release.log` + `projectm_run_report.json`: final passing run after the session became
   active again.

Environment dumps (PATH) and the user-profile prefix are redacted from the logs.
