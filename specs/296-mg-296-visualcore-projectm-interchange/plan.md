# Implementation Plan: MG-296 VisualCore/projectM interchange

**Branch**: `worktree-agent-ae2b2a78c18120107` | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

Keep `midigenesis.visual-events` v1 and the MG-131 audiovisual package byte-identical, and add:

1. **Core (Qt-free, `mg_core`)** `include/midigenesis/export/visual_feed.h` / `src/export/visual_feed.cpp`:
   the versioned feed `midigenesis.visual-feed` v1 (integer frame clock, section and beat cues, file hashes),
   its validator, an atomic `exportVisualFeed(avDir, fps)` writing `visual_feed.json` next to the package, a
   16-bit WAV-to-float decoder, and a projectM driver `driveProjectM(api, feed, pcm, options)` that talks to the
   library only through a `ProjectMApi` table of C function pointers (stub-testable, no OS calls in core).
2. **CLI (`midigenesis`, core only)**: `midigenesis av FILE.mid|FILE.mgproj --dir DIR [--name NAME] [--fps N]`
   writes the MG-131 package plus `visual_feed.json`.
3. **Service layer (`mg_qtsupport`)** `include/midigenesis/qt/projectm_library.h` / `src/qt/projectm_library.cpp`:
   Windows runtime loader (`LoadLibraryExW` with `LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR | LOAD_LIBRARY_SEARCH_SYSTEM32`,
   absolute path only) that fills `ProjectMApi`, reports missing entry points, the file SHA-256 and the library
   version, and initializes the GLEW runtime that libprojectM uses on Windows when that module is loaded.
4. **Host tool `midigenesis_visualhost`** (`src/visualhost/main.cpp`, Qt Gui at the boundary): `probe` (load and
   version, no graphics) and `render` (offscreen OpenGL 3.3 core context on a never-shown `QWindow` sized to the frame (see research R4; converge T024) +
   `QOpenGLContext`, drive N frames, read back the default framebuffer, SHA-256 and non-blank count of sampled
   frames, per-frame timings, JSON report).
5. **Tests**: Qt-free `core.visual_feed` (feed rules, negatives, in-process stub driver); an independent stdlib
   oracle `tests/oracles/visual_feed_oracle.py` = the timestamp alignment test (`oracle.visual_feed_alignment`)
   over a package produced by the CLI; Qt test `test_projectm_loader` over test-only stub DLLs (complete and
   incomplete) through the real loader; opt-in `real_projectm.render` (label `real-projectm`) registered only when
   `MIDIGENESIS_PROJECTM_LIBRARY` is set.
6. **Docs/licensing**: `docs/guides/visual-bridge.md` (feed v1 + loader + status), contract, dependency register
   and third-party notices entries (projectM LGPL-2.1, GLEW BSD/MIT: optional, user-installed, dynamically loaded,
   not distributed), research register sources for the projectM C API and GLEW.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX; Python 3 stdlib for the oracle

**Primary Dependencies**: mg_core (`exportAudiovisual`, `visualEvents`, `audio::encodeWav16`, `sha256Hex`, `Json`,
`writeTextAtomic`); Win32 `LoadLibraryExW`/`GetProcAddress`/`FreeLibrary`; Qt 6 Gui (`QGuiApplication`,
`QWindow`, `QOpenGLContext`, `QOpenGLExtraFunctions`) in the host tool only. libprojectM 4.x C API
(runtime only, user-installed).

**Storage**: files: `visual_feed.json` next to the package; host report JSON at a user path.

**Testing**: CTest `core.visual_feed`, `cli.av_package` (fixture setup), `oracle.visual_feed_alignment`,
`test_projectm_loader`, `visualhost.probe_refuses_relative`, opt-in `real_projectm.package` + `real_projectm.render`.

**Target Platform**: Windows x64 native; Debug, Release, core-only Debug.

**Project Type**: library + CLI + optional host tool.

**Performance Goals**: none binding; real-run timings are recorded only.

**Constraints**: core Qt/network/OS-loader free; no link-time projectM; no network; no download; nothing from
projectM committed; default suite independent of a graphics adapter.

**Scale/Scope**: feed for pieces up to the renderer bound (1800 s): at 240 fps at most 432 000 frames; frames are
described by the rule, not listed, so the feed stays small (cues only).

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchain | MSVC/CMake presets; projectM built natively with the same toolchain outside the repo. |
| II Offline deterministic core | Feed and driver are pure; byte-identical feed for identical package; no Qt/network in core. |
| III Optional integrations | projectM optional, disabled by default, loaded only from an explicit user path; license and provenance recorded before use. No download by the product. |
| IV MIDI correctness | MIDI path untouched; package export reused. |
| V Test-first evidence | Red-phase log before implementation; stub tests never reported as real integration; real run labelled and stored separately. |
| VI Honest claims | Counts/timings/checksums only; no visual-quality claim; VisualCore not performed. |
| VII Licenses | MIT preserved; LGPL-2.1 projectM dynamically loaded and not distributed; register entries. |

Gate: PASS (no violations). Re-check after design: PASS.

## Project Structure

```text
include/midigenesis/export/visual_feed.h      (new, core)
src/export/visual_feed.cpp                    (new, core)
include/midigenesis/qt/projectm_library.h     (new, service)
src/qt/projectm_library.cpp                   (new, service)
src/visualhost/main.cpp, CMakeLists.txt       (new, host tool)
src/cli/main.cpp                              (av command)
tests/core_standalone/visual_feed_check.cpp   (new)
tests/stubs/projectm_stub.cpp                 (new, test-only DLLs)
tests/qt/test_projectm_loader.cpp             (new)
tests/oracles/visual_feed_oracle.py           (new)
docs/guides/visual-bridge.md, docs/licenses/*, docs/research/*
```

## Migration

None: v1 interchange, its fixture and the package are unchanged (checked by the existing `test_visual`,
`oracle.visual_*`). The feed is a new file and a new schema with its own version.

## Negative tests

fps 0/241; sample rate outside range; zero-length audio; unknown feed/events version; tampered file hash; feed
already present; cue frame inconsistent; driver missing entry point; driver frame limit; destroy on error;
loader: relative path, missing file, directory, incomplete stub library; host: relative path refused (exit 2).

## Gate

- Timestamp alignment test: `oracle.visual_feed_alignment` reports 0 mismatches (default suite).
- Observed integration: `real_projectm.render` (label `real-projectm`, opt-in) and evidence under
  `.autonomy/evidence/MG-130/real-projectm/` and `.autonomy/evidence/MG-296/` - recorded separately.

## Complexity Tracking

| Item | Why needed | Simpler alternative rejected |
|---|---|---|
| New executable `midigenesis_visualhost` | Offscreen GL needs Qt Gui; CLI must stay core-only | GL in CLI violates the CLI layer rule |
| Test stub DLLs | Exercise the real loader without projectM | In-process stub alone would not test symbol resolution |
