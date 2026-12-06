# Performance gate: recorded runs (MG-551)

Host: Intel Core i9-14900K, 32 logical processors, 64 GiB, Windows 11 (26H2, kernel 10.0.26300), Qt 6.11.1, MSVC Release build of revision 8c44571e plus the MG-551 working tree. Not a designated reference host: every result holds for this host and these settings only. Other agents were building on the host throughout (load near 1.0 in most reports).

Manifest: `gate-manifest.json` (60 metrics, baselines from the reports of MG-542, MG-544, MG-545, MG-546, MG-548 and MG-550). Rule: time regresses above baseline x 1.5 + 5 ms, memory above baseline x 1.25 + 16 MiB, only on the same host and the same settings.

## Run run-20261201T175404Z (full)

All six benchmarks, exit 0 except startup_resume_bench (exit 1: the 1,000,000-note .mgproj import fails, a recorded failure). The frame and interaction reports were measured while another agent's frame_budget_bench ran (13:03-13:06 and from 13:07:03 local time); they are labelled contaminated and not compared. Regressions: none. Missing: none. Comparable rows: workspace scale, memory budgets and startup/resume (same host and settings); studio rows are 'different settings' (offscreen platform vs the windows-platform baseline).

| Metric | Value (ms; bytes for memory rows) | Baseline | Target result on this host | Comparison |
|---|---:|---:|---|---|
| studio.paint.p95 | 24.08 | 19.37 | - | different settings |
| studio.edit.p95 | 324.6 | 229.4 | - | different settings |
| studio.save.p95 | 5.494 | 5.502 | - | different settings |
| studio.open.p95 | 1304 | 72.44 | - | different settings |
| studio.generate.p95 | 46.16 | 13.16 | - | different settings |
| studio.playback.p95 | 27.05 | 10.26 | - | different settings |
| scale.v1000.open | 1.508 | 1.308 | - | same host, loaded host |
| scale.v1000.peak_working_set | 1.908e+07 | 1.899e+07 | - | same host, loaded host |
| scale.v5000.open | 2.331 | 1.351 | - | same host, loaded host |
| scale.v5000.peak_working_set | 2.12e+07 | 2.121e+07 | - | same host, loaded host |
| memory.song160.retained_growth | 1.565e+06 | 1.368e+06 | - | same host, loaded host |
| memory.song160.capped_history | 1.567e+07 | 1.567e+07 | - | same host, loaded host |
| memory.notes100k.retained_growth | 7.496e+05 | 1.032e+06 | - | same host, loaded host |
| memory.notes100k.capped_history | 2.16e+07 | 2.16e+07 | - | same host, loaded host |
| memory.notes1m.retained_growth | 5.153e+06 | 9.261e+06 | - | same host, loaded host |
| memory.notes1m.capped_history | 2.16e+08 | 2.16e+08 | - | same host, loaded host |
| startup.song160.open.p95 | 68.44 | 127.2 | - | same host |
| startup.song160.open_after_unclean.p95 | 79.59 | 226.2 | - | same host |
| startup.song160.import_mgproj.p95 | 43.16 | 68.34 | - | same host |
| startup.song160.import_smf.p95 | 8.739 | 10.85 | - | same host |
| startup.song160.import_archive.p95 | 1324 | 1799 | - | same host |
| startup.notes100k.open.p95 | 769.1 | 1249 | - | same host |
| startup.notes100k.open_after_unclean.p95 | 1350 | 1923 | - | same host |
| startup.notes100k.import_mgproj.p95 | 1414 | 1750 | - | same host |
| startup.notes100k.import_smf.p95 | 84.44 | 167.2 | - | same host |
| startup.notes100k.import_archive.p95 | 5908 | 9150 | - | same host |
| startup.notes1m.open.p95 | 1.05e+04 | 1.48e+04 | - | same host |
| startup.notes1m.open_after_unclean.p95 | 1.209e+04 | 7.171e+04 | - | same host |
| startup.notes1m.import_smf.p95 | 704.7 | 1298 | - | same host |
| startup.notes1m.import_archive.p95 | 1.579e+04 | 3.809e+04 | - | same host |

Loads: studio load 1 before / 1 after; scale load 0.554 before / 0.9589 after; memory load 0.8993 before / 0.4227 after; startup load 0.422 before / 0.316 after.

Note: studio open p95 1.30 s (p50 216 ms) against the 72 ms baseline is not counted (other platform, load 1.0) but is far outside the allowance; it should be re-measured on a quiet host before it is dismissed as noise.

## Run run-20261201T183644Z (frame and interaction rerun)

Rerun of the two contaminated reports with no other benchmark running (host still loaded by builds: frame load 1 before / 1 after, interaction load 1 before / 0.9856 after). The other four reports were not run (reported as not measured). The OpenGL renderer is now the hardware NVIDIA RTX A6000 (the MG-544 baseline had software llvmpipe in a remote session), so frame rows are 'different settings'; interaction runs offscreen (baseline: windows platform).

| Metric | Value (ms; bytes for memory rows) | Baseline | Target result on this host | Comparison |
|---|---:|---:|---|---|
| frame.song160.scroll.raster.p95 | 2.497 | 0.4995 | met <= 16.7; met <= 33 | different settings |
| frame.song160.scroll.accelerated.p95 | 26.61 | 1.956 | - | different settings |
| frame.song160.zoom.raster.p95 | 6.421 | 2.5 | met <= 16.7; met <= 33 | different settings |
| frame.song160.zoom.accelerated.p95 | 51.62 | 16.92 | - | different settings |
| frame.song160.overlay.raster.p95 | 1.999 | 0.9103 | met <= 16.7; met <= 33 | different settings |
| frame.song160.overlay.accelerated.p95 | 28.76 | 3.806 | - | different settings |
| frame.notes100k.scroll.raster.p95 | 18.65 | 3.996 | missed <= 16.7; met <= 33 | different settings |
| frame.notes100k.scroll.accelerated.p95 | 44.11 | 28.92 | - | different settings |
| frame.notes100k.zoom.raster.p95 | 35.74 | 33.82 | missed <= 16.7; missed <= 33 | different settings |
| frame.notes100k.zoom.accelerated.p95 | 490.4 | 524.4 | - | different settings |
| frame.notes100k.overlay.raster.p95 | 32.41 | 7.8 | missed <= 16.7; met <= 33 | different settings |
| frame.notes100k.overlay.accelerated.p95 | 89.26 | 32.56 | - | different settings |
| frame.notes1m.scroll.raster.p95 | 106.7 | 36.41 | missed <= 16.7; missed <= 33 | different settings |
| frame.notes1m.scroll.accelerated.p95 | 369.1 | 281.8 | - | different settings |
| frame.notes1m.zoom.raster.p95 | 607.4 | 456.1 | missed <= 16.7; missed <= 33 | different settings |
| frame.notes1m.zoom.accelerated.p95 | 6029 | 3687 | - | different settings |
| frame.notes1m.overlay.raster.p95 | 133.4 | 257.5 | missed <= 16.7; missed <= 33 | different settings |
| frame.notes1m.overlay.accelerated.p95 | 415.1 | 872.2 | - | different settings |
| interaction.song160.click_select.p95 | 1.982 | 0.5124 | met <= 100 | different settings |
| interaction.song160.drag_preview.p95 | 2.307 | 0.5887 | met <= 100 | different settings |
| interaction.song160.commit.p95 | 6.35 | 1.923 | met <= 100 | different settings |
| interaction.song160.store_ui_block.p95 | 12.53 | 0.9884 | met <= 100 | different settings |
| interaction.notes100k.click_select.p95 | 14.25 | 7.837 | met <= 100 | different settings |
| interaction.notes100k.drag_preview.p95 | 16.79 | 10.21 | met <= 100 | different settings |
| interaction.notes100k.commit.p95 | 86.91 | 76.42 | met <= 100 | different settings |
| interaction.notes100k.store_ui_block.p95 | 21.69 | 15.05 | met <= 100 | different settings |
| interaction.notes1m.click_select.p95 | 80.19 | 71.46 | met <= 100 | different settings |
| interaction.notes1m.drag_preview.p95 | 71.24 | 75.9 | met <= 100 | different settings |
| interaction.notes1m.commit.p95 | 557.9 | 688.9 | missed <= 100 | different settings |
| interaction.notes1m.store_ui_block.p95 | 67.91 | 72.08 | met <= 100 | different settings |

## Follow-up 2026-12-02: 1,000,000-note path (owner "Optimize 1M-note path")

Same host, same settings for every pair below (offscreen interaction and startup, windows platform with the widget off the desktop for frames, hardware NVIDIA RTX A6000 OpenGL). "Before" executables are built from main at 0c98beca (with the 1M .mgproj import fix), "after" from this follow-up; both were run through `scripts/run-performance-gate.ps1 -Only frame,interaction,startup` (and `-Build` for the before executables) into `.autonomy/evidence/MG-551/followup-perf-20261201/{before,after}/`. Other agents built on the host throughout; every run's CPU load (before/after the benchmark) is given, and runs with load above about 0.3 are labelled loaded. The earlier MG-551 runs above are not compared with these (different load and revision).

Changes (see `docs/lab/engineering/rounds/round3/migration.md`): one head read per open (the recovery scan and Recover reuse the verified head), identical-result validation speedups (no million-node id trees, errors-only envelope check, current score read in place), incremental roll scene with identity-table reuse, lazy proposal fingerprint, draw-list batch memo, and exact border-strip outlines on the raster paint engine.

| Metric (p95, ms) | Before | After | Runs (load) |
|---|---:|---:|---|
| startup.notes1m.open | 4382 | 2555 | before run-20261202T012548Z (0.08/0.08); after run-20261202T023806Z (0.21/0.26, the more loaded run) |
| startup.notes1m.open_after_unclean | 6506 | 2495 | same runs |
| startup.notes100k.open | 589 / 598 | 267 / 285 | interleaved A/B before, after, before, after on a quiet host (load 0.01-0.13), `ab-startup-notes100k/` |
| startup.notes100k.open_after_unclean | 829 / 856 | 271 / 319 | same A/B |
| startup.notes100k.import_mgproj | 731 / 762 | 609 / 677 | same A/B |
| startup.notes100k.import_archive | 5014 / 4803 | 4421 / 4907 | same A/B (no change beyond spread) |
| interaction.notes1m.commit | 334.1 | 171.2 | before run-20261202T012548Z (0.44/0.10); after run-20261202T023806Z (0.06/0.27) |
| interaction.notes100k.commit | 27.73 | 11.23 | same runs |
| interaction.notes1m.click_select | 51.54 | 36.43 | same runs |
| interaction.notes1m.drag_preview | 36.67 | 42.78 | same runs (unchanged path; spread) |
| interaction.notes1m.store_ui_block | 36.99 | 35.22 | same runs |
| frame.notes1m.scroll.raster | 38.2 | 35.29 | before run-20261202T012548Z (0.16/0.52); after run-20261202T023806Z (0.14/0.06) |
| frame.notes1m.overlay.raster | 64.0 | 37.9 | same runs |
| frame.notes1m.zoom.raster | 386.6 | 361.8 | same runs |
| frame.notes100k.zoom.raster | 32.53 | 31.43 | same runs |
| frame.notes100k.scroll.raster | 3.80 | 3.78 | same runs |

Accelerated (OpenGL) rows: the first after run (four fills per outline on the OpenGL engine too) doubled them (song160 scroll 3.4 to 15.5 ms); the strips are now limited to the raster engine and the rerun (run-20261202T043754Z, loaded 0.60/0.51) is back at the before level (song160 scroll 3.0 ms, notes1m scroll 186 ms against 192 ms in before run-20261202T050343Z, load 0.25/0.32). A second before run (run-20261202T030646Z) had interaction and startup at load 0.40-0.77 and is labelled loaded; it is kept as evidence and not used above. Profiles of the slow paths (ad-hoc harness, not kept in the repository): `profile-notes1m-*.txt` (for example the editor refresh after a release 250 ms before, 31-40 ms after; validateEnvelope 655 ms before, 127 ms after on a quiet host).

Remaining misses on this host:
- notes1m commit p95 171 ms still misses 100 ms. What remains at the drag release: the full song copy for the edit (about 12 ms), copying the 15 unchanged tracks of the scene and re-pointing the identity table (about 24 ms), the editor refresh around it, and the frame drawn afterwards (about 35 ms). The store itself runs on the writer thread (MG-547); the writer's own store of a 1M-note version still takes seconds (decode, encode and a second decode after the commit) and so does undo; neither is a gated row.
- notes1m frames: scroll 35 ms (just above 33 ms), overlay 38 ms, whole-song zoom 362 ms; every notes1m row misses 16.7 ms. At whole-song zoom about 900,000 notes are drawn one by one (ghost fills with alpha cannot be merged without changing pixels); meeting the target needs a level-of-detail rendering that changes what is drawn when notes are narrower than a pixel, which this follow-up did not do (it keeps the draw list and the pixels identical).
- notes100k whole-song zoom 31.4 ms meets 33 ms in this pair but sits at the edge (32.5 ms before; 33.9 ms in the loaded after rerun); it misses 16.7 ms.
- notes1m open 2.5 s: the remaining time is one verified decode of the head (JSON parse about 0.5 s, re-encode for the canonical check about 0.4 s, hashing, validation) plus the services; archive import is unchanged.

## Section 7 targets on this host

- Raster frames (16.7 ms / 33 ms): song160 meets both; notes100k scroll 18.7 ms and overlay 32.4 ms miss 16.7 ms and meet 33 ms; notes100k zoom 35.7 ms misses both; every notes1m row misses both.
- Accelerated path on the hardware GPU: slower than raster in every row here (for example song160 scroll 26.6 ms against 2.5 ms raster); no target is claimed for it on this host.
- Input feedback (100 ms): every song160 and notes100k row meets it (notes100k commit 86.9 ms is the closest); notes1m commit 558 ms misses it.

## Blockers

- No designated reference host: the 16.7 ms visible-rendering target cannot be claimed beyond 'on this host'.
- The frame-budget baseline (MG-544) measured the accelerated path with software OpenGL (llvmpipe) in a remote session; a run with another renderer or platform is labelled 'different settings' and not compared. GPU reset, Remote Desktop and RemoteFX validation are owner-pending (MG-429, MG-549).
- The studio (MG-542) and interaction (MG-545) baselines were measured on the windows platform; gate runs use the offscreen platform so no window appears on the owner's desktop, so those rows are 'different settings' until an offscreen baseline is recorded (the first offscreen gate run can serve as one).
- Importing a 1,000,000-note .mgproj fails outright (MG-550); not a metric until the import succeeds. Follow-up 2026-12-01: the import now works within the documented project bounds (256 MiB, 12,000,000 JSON elements; `core.project_large_import`); not re-measured, so the row stays failed until the next gate run.
- notes1m interaction commit p95 misses 100 ms (MG-545); notes1m frame p95s miss 33 ms on both paths (MG-544).
- notes100k whole-song zoom misses 33 ms on the raster path (MG-544).
- Archive import takes seconds to tens of seconds on every size (MG-550).
- The baseline host was loaded during most recorded runs (loaded_host true); run-to-run spread is large.

Not gated: MG-543 stress fixtures: the generator's measure mode is a fixture timing log without a report schema; its fixtures are the inputs of the benchmarks gated here. MG-547 async jobs and MG-549 render fallback: Qt-free and GUI CTest checks (core.jobs_standalone, test_async_jobs, core.pianoroll_render_fallback, test_render_fallback) run in the Release suite with their own pass rules; their printed timings are not compared with baselines.
