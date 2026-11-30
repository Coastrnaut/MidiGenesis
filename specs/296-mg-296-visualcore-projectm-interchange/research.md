# Research: MG-296

## R1 projectM integration surface
- Decision: libprojectM 4.x public C API (`projectm_create`, `projectm_destroy`, `projectm_set_window_size`,
  `projectm_pcm_add_float`, `projectm_load_preset_file`, `projectm_set_preset_locked`,
  `projectm_opengl_render_frame`, `projectm_get_version_components`, `projectm_pcm_get_max_samples`).
- Source: official repository github.com/projectM-visualizer/projectm, release v4.1.8 headers
  (`projectM-4/core.h`, `audio.h`, `render_opengl.h`, `parameters.h`); register source S120.
- Observed facts: `projectm_opengl_render_frame` renders into the default framebuffer (it binds framebuffer 0
  itself, `ProjectM.cpp`); `projectm_pcm_add_float` takes the per-channel sample count; there is no external
  frame-time setter in 4.1.8, so projectM's preset timing uses its own clock.
- Rationale: stable C ABI suited to runtime loading; C++ interface is explicitly non-portable upstream.
- Alternatives: link the import library (rejected: link-time dependency); C++ API (rejected).

## R2 Windows runtime dependency
- Decision: libprojectM on Windows requires GLEW (`find_package(GLEW REQUIRED)` in its CMakeLists); use the
  official GLEW 2.3.1 Windows binaries (github.com/nigels-com/glew, Modified BSD + MIT); the host calls
  `glewInit` (with `glewExperimental` set for the core profile) through the already-loaded `glew32.dll`; register
  source S121.
- Alternative: static GLEW inside projectM (rejected: host could not initialize it).

## R3 Loading policy
- Decision: `LoadLibraryExW(absPath, nullptr, LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR | LOAD_LIBRARY_SEARCH_SYSTEM32)`
  (Microsoft documented flags): dependencies only from the library's directory and System32, never the
  current directory or PATH. Absolute path required.

## R4 Offscreen rendering
- Decision (as implemented, converge T024): a never-shown `QWindow` (OpenGL surface, resized to the frame size)
  + `QOpenGLContext` with a 3.3 core profile request; read back the default framebuffer (back buffer) with
  `glReadPixels` after each sampled frame. Because projectM binds framebuffer 0, an FBO cannot be substituted
  without patching. A `QOffscreenSurface` (first plan) was not used because its default framebuffer size cannot be
  set, while projectM renders a viewport of the requested frame size into it.
- Limitation: readback of a hidden window depends on the driver; the non-blank check detects failure. Without a
  hardware context (e.g. a disconnected remote session) Qt falls back to software OpenGL 3.0 and the host refuses
  with exit 5 (observed and recorded).

## R5 Frame clock
- Decision: integer rule `start(f) = floor(f * rate / fps)` (exact, tiles the audio), cue `sample =
  round(seconds * rate)` (same as the MG-131 alignment points), cue `frame = floor(((sample + 1) * fps - 1) / rate)` (the frame f with `start(f) <= sample < start(f + 1)`).
- Alternative: float seconds per frame (rejected: drift and rounding ambiguity).

## R6 Presets
- Decision: the minimal test presets shipped in the official v4.1.8 source tarball (`presets/tests/*.milk`, same
  LGPL-2.1 distribution), referenced in place; no preset pack downloaded; none committed.

## Licensing
- projectM 4.1.8: LGPL-2.1 (`LICENSE.txt`, `COPYING`, vcpkg manifest `LGPL-2.1-only`); vendored components
  inside the DLL: projectm-eval (MIT), hlslparser (MIT), SOIL2 (public domain / MIT-0 style), GLM (MIT).
- Dynamically loaded, user-installed, not distributed, not committed: LGPL relinking obligation is satisfied
  trivially (user can replace the DLL).
