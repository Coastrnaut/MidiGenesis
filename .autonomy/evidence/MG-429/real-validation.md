# MG-429 real validation: native GPU and remote desktop

Recorded 2026-12-01 by the implementing agent. Only what was observed on this machine is stated.

## Observed on this host (see benchmark.log for the raw output)

- Host: Intel Core i9-14900K, 32 hardware threads, Windows 11 (10.0.26300).
- The session this run executed in reports `GetSystemMetrics(SM_REMOTESESSION) = 1`, i.e. a Terminal Services
  (remote desktop) client session. In it, the only OpenGL implementation Qt could load was Qt's bundled software
  fallback: "Gallium 0.4 on llvmpipe (LLVM 3.6, 256 bits)", vendor VMware, OpenGL 3.0.
- Remote-session fallback (real, not injected): with preference Auto the roll chose "Software rendering (remote
  session)" (reason remote_session) - native run of test_layered_roll_accel on the Windows platform plugin.
- With preference On and an injected good probe, the real QOpenGLWidget surface was created on this platform and stayed
  accelerated (llvmpipe); hit testing at 10,000 points and click selection were identical to the software path, and a
  simulated context loss returned to software with view and selection unchanged.
- Benchmark (60 frames, 1200x600 view, ~8 bars x 75 rows): software raster vs OpenGL-on-llvmpipe painting the same
  draw list: 10k notes median 1.69 ms vs 3.86 ms; 50k median 7.66 ms vs 18.54 ms; 100k median 15.02 ms (p95 23.55 ms)
  vs 33.33 ms (p95 44.19 ms). The software OpenGL path is slower than raster here, which is why Auto refuses software
  renderers and the default stays Off.
- Output semantics: both paths receive the identical command stream (test_layered_roll_accel). The image comparison
  of the first frame exceeded the clarified tolerance (2% of pixels with a channel difference > 48): 4.2% at 10k and
  12.7% at 50k/100k notes on llvmpipe. Pixel equivalence of the GL path is therefore NOT demonstrated on this host;
  the likely contributors are text rendering, dashed outlines and fill patterns rasterized by the GL paint engine
  (not investigated further). This is reported as a miss, not a pass.
- Update 2026-12-01 (T012, t012-analysis.md): investigated. Grid lines were drawn one pixel to the left by the GL
  paint engine (fixed by filling axis-aligned lines as the raster engine's exact pixel rectangle); the remaining
  difference is ClearType raster labels vs greyscale GL glyphs. After the fix, outside label text boxes 0.0004-0.0016%
  of pixels differ by more than 48 in a channel and the whole frame differs in luminance on 0.0004-0.0026%; the
  whole-frame per-channel figure is 3.0% / 12.0% / 12.0% (text only). Acceptance restated in the spec clarifications.

## Not observed (owner-pending real validation)

- No hardware-accelerated OpenGL driver was available in this session, so no GPU-accelerated measurement exists. Any
  benefit of the accelerated path on real GPU hardware is unmeasured and not claimed.
- The remote session observed here is the agent's own session; a deliberate owner check (connect by Remote Desktop to
  a machine with a GPU driver, start the studio roll with MIDIGENESIS_ROLL_RENDER=auto and =on, confirm software
  fallback and correct editing) and a local console run with a GPU driver (benchmark + image comparison) remain owner
  tasks: `roll_render_bench --frames 60` and the native `test_layered_roll_accel`.
