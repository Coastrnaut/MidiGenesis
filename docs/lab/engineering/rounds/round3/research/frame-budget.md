# Research notes: MG-544 Frame budget

Sources: S754 (web.dev RAIL model), S755 (Microsoft Learn, high-resolution time stamps). Paraphrased; design inputs only.

| Source | What it says (paraphrase) | Design hypothesis | Alternatives considered | Test |
|---|---|---|---|---|
| S754 RAIL | ~16 ms per frame at 60 fps, of which app work should be ~10 ms; input transitions within 100 ms | A work-only time at 16.7 ms leaves no presentation margin; report work-only time and name presentation as excluded | Measure presented frames (no display probe in a remote session) | `perf.frame_budget_checker` |
| S755 QPC time stamps | QPC (steady_clock on MSVC) gives sub-microsecond interval resolution | Timer resolution is not a limit for ms frames; variance comes from load | GetTickCount64 (10-16 ms resolution) | `perf.frame_budget_smoke` |

## Measured on this host (`.autonomy/evidence/MG-544/frame-budget.json`, `frame-budget.log`)

Host: Intel Core i9-14900K, 32 threads, Windows 11 (kernel 10.0.26300), Qt 6.11.1, Release, windows platform plugin,
remote session; the only OpenGL is Qt's software fallback "Gallium 0.4 on llvmpipe" (flagged `software_gl`), so the
"accelerated" rows are software OpenGL, not GPU acceleration. CPU load 0.11 before, 1.00 after (other builds started
during the run): **loaded host**. View 1200x600, row height 8, active track 3; three runs after a warm-up pass; values
are the median of the three run p95 (ms); 240 frames per run (notes1m: 24, see spec clarification).

| Case | Gesture | Raster p95 | 16.7 / 33 ms | Software-GL p95 | 16.7 / 33 ms |
|---|---|---:|---|---:|---|
| song160 (7k) | scroll | 0.50 | met / met | 1.96 | met / met |
| song160 | zoom | 2.50 | met / met | 16.92 | missed / met |
| song160 | overlay | 0.91 | met / met | 3.81 | met / met |
| **notes100k** | **scroll** | **4.00** | **met / met** | 28.92 | missed / met |
| **notes100k** | **zoom** | **33.82** | **missed / missed** | 524.37 | missed / missed |
| **notes100k** | **overlay** | **7.80** | **met / met** | 32.56 | missed / met |
| notes1m | scroll | 36.41 | missed / missed | 281.81 | missed / missed |
| notes1m | zoom | 456.06 | missed / missed | 3686.57 | missed / missed |
| notes1m | overlay | 257.50 | missed / missed | 872.17 | missed / missed |

Reading: on the default raster path the 100k-note song meets 16.7 ms while scrolling and with a proposal overlay, and
misses both targets while zooming out (the zoom gesture reaches the whole 160-bar song, where every note is visible
and drawn). The software OpenGL path is slower than raster everywhere on this host, as MG-429 found; nothing here
measures a hardware GPU. 1M notes misses every target. Run-to-run p95 spread is in the report (e.g. notes100k zoom
software GL 400-657 ms).

## Limits

- Work-only frame time: backing-store flush, compositor and display are excluded (S754: the presented frame needs
  extra time); a met work target does not prove a smooth display.
- This host is not a designated reference host (owner-pending); a hardware-GPU console run is owner-pending.
- A first attempt with 240 frames for notes1m was stopped after 65 minutes without finishing on this loaded host.
