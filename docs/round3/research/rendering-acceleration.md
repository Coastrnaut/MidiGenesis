# Research notes: MG-429 Rendering acceleration

Sources: S666, S667 (new) and the already registered Qt QOpenGLWidget and 2D painting example pages (AutoCreator
section 3 table). Paraphrased; design inputs only.

| Source | What it says (paraphrase) | Design hypothesis | Alternatives considered | Test |
|---|---|---|---|---|
| S666 GetSystemMetrics (SM_REMOTESESSION) | Nonzero in a Terminal Services client session, zero on the console session | Refuse acceleration in remote sessions; the raster path is predictable there | Probe GL only; ask the user | `core.pianoroll_backend`, `test_layered_roll_accel` |
| S667 Qt for Windows graphics acceleration | Qt loads OpenGL at run time and falls back to a software OpenGL (Mesa llvmpipe, opengl32sw.dll) when OpenGL 2 is missing | A software GL gives no acceleration: Auto keeps raster; GL below 2.0 refused | Treat any context as accelerated | `core.pianoroll_backend`, `roll_render_bench` probe line |

Design notes (project decisions):

- One draw list and one painting routine (`paintRollFrame`, i.e. `paintDrawList`) for both paths; the accelerated
  path is a child QOpenGLWidget that ignores input, so hit testing and editing never depend on the path.
- Default Off. Auto and On are opt-in (API or MIDIGENESIS_ROLL_RENDER). Whether Auto may become the default is an
  owner decision based on the measured benchmark (.autonomy/evidence/MG-429/benchmark.log).
- Any context failure or loss switches to raster for the rest of the session (context_lost); the view, selection,
  gesture and overlays live in the roll and survive.

## Limits

- Measured on this host only. A real remote desktop session and other GPU/driver combinations are owner-pending real
  validation (.autonomy/evidence/MG-429/real-validation.md).
- CTest runs on the offscreen platform, which has no OpenGL context; there the accelerated path is exercised through
  injected probes and the fallback, and GL image comparison is reported only by the native benchmark run.
