# Performance gate run run-20261202T023806Z

Reference host: none designated (owner-pending). Values hold for the host and settings named here only.

- frame: Intel(R) Core(TM) i9-14900K, 32 logical processors, 64 GiB,Windows 11 Version 26H2 kernel 10.0.26300, Qt 6.11.1, Release; load 0.1412 before / 0.058 after
- interaction: Intel(R) Core(TM) i9-14900K, 32 logical processors, 64 GiB,Windows 11 Version 26H2 kernel 10.0.26300, Qt 6.11.1, Release; load 0.0644 before / 0.2655 after
- startup: Intel(R) Core(TM) i9-14900K, 32 logical processors, 64 GiB,Windows 11 Version 26H2 kernel 10.0.26300, Qt 6.11.1, Release; load 0.212 before / 0.264 after

| Metric | Value | Baseline | Regressed | Target | Comparison |
|---|---:|---:|---|---|---|
| studio.paint.p95 | not measured (report missing) | 19.3688 | - | - | - |
| studio.edit.p95 | not measured (report missing) | 229.4105 | - | - | - |
| studio.save.p95 | not measured (report missing) | 5.5023 | - | - | - |
| studio.open.p95 | not measured (report missing) | 72.4378 | - | - | - |
| studio.generate.p95 | not measured (report missing) | 13.161 | - | - | - |
| studio.playback.p95 | not measured (report missing) | 10.2604 | - | - | - |
| frame.song160.scroll.raster.p95 | 0.495 ms | 0.4995 | no | met on this host (<= 16.7 ms); met on this host (<= 33 ms) [raster] | different settings (gl_renderer NVIDIA RTX A6000/PCIe/SSE2 vs Gallium 0.4 on llvmpipe (LLVM 3.6, 256 bits); software_gl False vs True) |
| frame.song160.scroll.accelerated.p95 | 15.5344 ms | 1.9561 | no | - [accelerated (hardware OpenGL: NVIDIA RTX A6000/PCIe/SSE2)] | different settings (gl_renderer NVIDIA RTX A6000/PCIe/SSE2 vs Gallium 0.4 on llvmpipe (LLVM 3.6, 256 bits); software_gl False vs True) |
| frame.song160.zoom.raster.p95 | 2.4602 ms | 2.5003 | no | met on this host (<= 16.7 ms); met on this host (<= 33 ms) [raster] | different settings (gl_renderer NVIDIA RTX A6000/PCIe/SSE2 vs Gallium 0.4 on llvmpipe (LLVM 3.6, 256 bits); software_gl False vs True) |
| frame.song160.zoom.accelerated.p95 | 136.8213 ms | 16.9215 | no | - [accelerated (hardware OpenGL: NVIDIA RTX A6000/PCIe/SSE2)] | different settings (gl_renderer NVIDIA RTX A6000/PCIe/SSE2 vs Gallium 0.4 on llvmpipe (LLVM 3.6, 256 bits); software_gl False vs True) |
| frame.song160.overlay.raster.p95 | 0.7367 ms | 0.9103 | no | met on this host (<= 16.7 ms); met on this host (<= 33 ms) [raster] | different settings (gl_renderer NVIDIA RTX A6000/PCIe/SSE2 vs Gallium 0.4 on llvmpipe (LLVM 3.6, 256 bits); software_gl False vs True) |
| frame.song160.overlay.accelerated.p95 | 16.9812 ms | 3.8057 | no | - [accelerated (hardware OpenGL: NVIDIA RTX A6000/PCIe/SSE2)] | different settings (gl_renderer NVIDIA RTX A6000/PCIe/SSE2 vs Gallium 0.4 on llvmpipe (LLVM 3.6, 256 bits); software_gl False vs True) |
| frame.notes100k.scroll.raster.p95 | 3.7806 ms | 3.9963 | no | met on this host (<= 16.7 ms); met on this host (<= 33 ms) [raster] | different settings (gl_renderer NVIDIA RTX A6000/PCIe/SSE2 vs Gallium 0.4 on llvmpipe (LLVM 3.6, 256 bits); software_gl False vs True) |
| frame.notes100k.scroll.accelerated.p95 | 77.7577 ms | 28.9226 | no | - [accelerated (hardware OpenGL: NVIDIA RTX A6000/PCIe/SSE2)] | different settings (gl_renderer NVIDIA RTX A6000/PCIe/SSE2 vs Gallium 0.4 on llvmpipe (LLVM 3.6, 256 bits); software_gl False vs True) |
| frame.notes100k.zoom.raster.p95 | 31.4265 ms | 33.8244 | no | missed on this host (<= 16.7 ms); met on this host (<= 33 ms) [raster] | different settings (gl_renderer NVIDIA RTX A6000/PCIe/SSE2 vs Gallium 0.4 on llvmpipe (LLVM 3.6, 256 bits); software_gl False vs True) |
| frame.notes100k.zoom.accelerated.p95 | 1867.1166 ms | 524.3729 | no | - [accelerated (hardware OpenGL: NVIDIA RTX A6000/PCIe/SSE2)] | different settings (gl_renderer NVIDIA RTX A6000/PCIe/SSE2 vs Gallium 0.4 on llvmpipe (LLVM 3.6, 256 bits); software_gl False vs True) |
| frame.notes100k.overlay.raster.p95 | 7.936 ms | 7.7996 | no | met on this host (<= 16.7 ms); met on this host (<= 33 ms) [raster] | different settings (gl_renderer NVIDIA RTX A6000/PCIe/SSE2 vs Gallium 0.4 on llvmpipe (LLVM 3.6, 256 bits); software_gl False vs True) |
| frame.notes100k.overlay.accelerated.p95 | 85.4075 ms | 32.5575 | no | - [accelerated (hardware OpenGL: NVIDIA RTX A6000/PCIe/SSE2)] | different settings (gl_renderer NVIDIA RTX A6000/PCIe/SSE2 vs Gallium 0.4 on llvmpipe (LLVM 3.6, 256 bits); software_gl False vs True) |
| frame.notes1m.scroll.raster.p95 | 35.286 ms | 36.4114 | no | missed on this host (<= 16.7 ms); missed on this host (<= 33 ms) [raster] | different settings (gl_renderer NVIDIA RTX A6000/PCIe/SSE2 vs Gallium 0.4 on llvmpipe (LLVM 3.6, 256 bits); software_gl False vs True) |
| frame.notes1m.scroll.accelerated.p95 | 750.1444 ms | 281.8145 | no | - [accelerated (hardware OpenGL: NVIDIA RTX A6000/PCIe/SSE2)] | different settings (gl_renderer NVIDIA RTX A6000/PCIe/SSE2 vs Gallium 0.4 on llvmpipe (LLVM 3.6, 256 bits); software_gl False vs True) |
| frame.notes1m.zoom.raster.p95 | 361.7741 ms | 456.064 | no | missed on this host (<= 16.7 ms); missed on this host (<= 33 ms) [raster] | different settings (gl_renderer NVIDIA RTX A6000/PCIe/SSE2 vs Gallium 0.4 on llvmpipe (LLVM 3.6, 256 bits); software_gl False vs True) |
| frame.notes1m.zoom.accelerated.p95 | 8817.9246 ms | 3686.5723 | no | - [accelerated (hardware OpenGL: NVIDIA RTX A6000/PCIe/SSE2)] | different settings (gl_renderer NVIDIA RTX A6000/PCIe/SSE2 vs Gallium 0.4 on llvmpipe (LLVM 3.6, 256 bits); software_gl False vs True) |
| frame.notes1m.overlay.raster.p95 | 37.9044 ms | 257.5007 | no | missed on this host (<= 16.7 ms); missed on this host (<= 33 ms) [raster] | different settings (gl_renderer NVIDIA RTX A6000/PCIe/SSE2 vs Gallium 0.4 on llvmpipe (LLVM 3.6, 256 bits); software_gl False vs True) |
| frame.notes1m.overlay.accelerated.p95 | 793.18 ms | 872.1716 | no | - [accelerated (hardware OpenGL: NVIDIA RTX A6000/PCIe/SSE2)] | different settings (gl_renderer NVIDIA RTX A6000/PCIe/SSE2 vs Gallium 0.4 on llvmpipe (LLVM 3.6, 256 bits); software_gl False vs True) |
| interaction.song160.click_select.p95 | 0.4108 ms | 0.5124 | no | met on this host (<= 100 ms) | different settings (platform offscreen vs windows) |
| interaction.song160.drag_preview.p95 | 0.5209 ms | 0.5887 | no | met on this host (<= 100 ms) | different settings (platform offscreen vs windows) |
| interaction.song160.commit.p95 | 0.8533 ms | 1.923 | no | met on this host (<= 100 ms) | different settings (platform offscreen vs windows) |
| interaction.song160.store_ui_block.p95 | 0.8986 ms | 0.9884 | no | met on this host (<= 100 ms) | different settings (platform offscreen vs windows) |
| interaction.notes100k.click_select.p95 | 3.4167 ms | 7.8373 | no | met on this host (<= 100 ms) | different settings (platform offscreen vs windows) |
| interaction.notes100k.drag_preview.p95 | 3.6929 ms | 10.207 | no | met on this host (<= 100 ms) | different settings (platform offscreen vs windows) |
| interaction.notes100k.commit.p95 | 11.2257 ms | 76.4227 | no | met on this host (<= 100 ms) | different settings (platform offscreen vs windows) |
| interaction.notes100k.store_ui_block.p95 | 6.1364 ms | 15.0548 | no | met on this host (<= 100 ms) | different settings (platform offscreen vs windows) |
| interaction.notes1m.click_select.p95 | 36.4342 ms | 71.4622 | no | met on this host (<= 100 ms) | different settings (platform offscreen vs windows) |
| interaction.notes1m.drag_preview.p95 | 42.7792 ms | 75.8995 | no | met on this host (<= 100 ms) | different settings (platform offscreen vs windows) |
| interaction.notes1m.commit.p95 | 171.239 ms | 688.8747 | no | missed on this host (<= 100 ms) | different settings (platform offscreen vs windows) |
| interaction.notes1m.store_ui_block.p95 | 35.2235 ms | 72.0765 | no | met on this host (<= 100 ms) | different settings (platform offscreen vs windows) |
| scale.v1000.open | not measured (report missing) | 1.3077 | - | - | - |
| scale.v1000.peak_working_set | not measured (report missing) | 18989056 | - | - | - |
| scale.v5000.open | not measured (report missing) | 1.3513 | - | - | - |
| scale.v5000.peak_working_set | not measured (report missing) | 21209088 | - | - | - |
| memory.song160.retained_growth | not measured (report missing) | 1368064 | - | - | - |
| memory.song160.capped_history | not measured (report missing) | 15672400 | - | - | - |
| memory.notes100k.retained_growth | not measured (report missing) | 1032192 | - | - | - |
| memory.notes100k.capped_history | not measured (report missing) | 21604944 | - | - | - |
| memory.notes1m.retained_growth | not measured (report missing) | 9261056 | - | - | - |
| memory.notes1m.capped_history | not measured (report missing) | 216004944 | - | - | - |
| startup.song160.open.p95 | 36.683 ms | 127.247 | no | - | same host |
| startup.song160.open_after_unclean.p95 | 507.698 ms | 226.159 | YES | - | same host |
| startup.song160.import_mgproj.p95 | 39.118 ms | 68.344 | no | - | same host |
| startup.song160.import_smf.p95 | 8.609 ms | 10.852 | no | - | same host |
| startup.song160.import_archive.p95 | 873.23 ms | 1798.761 | no | - | same host |
| startup.notes100k.open.p95 | 275.806 ms | 1248.72 | no | - | same host |
| startup.notes100k.open_after_unclean.p95 | 267.332 ms | 1923.058 | no | - | same host |
| startup.notes100k.import_mgproj.p95 | 642.085 ms | 1749.792 | no | - | same host |
| startup.notes100k.import_smf.p95 | 51.209 ms | 167.155 | no | - | same host |
| startup.notes100k.import_archive.p95 | 4470.097 ms | 9149.559 | no | - | same host |
| startup.notes1m.open.p95 | 2554.709 ms | 14804.03 | no | - | same host |
| startup.notes1m.open_after_unclean.p95 | 2494.595 ms | 71714.228 | no | - | same host |
| startup.notes1m.import_smf.p95 | 572.287 ms | 1297.737 | no | - | same host |
| startup.notes1m.import_archive.p95 | 15674.245 ms | 38088.405 | no | - | same host |

Regressions: startup.song160.open_after_unclean.p95. Missing: studio.paint.p95, studio.edit.p95, studio.save.p95, studio.open.p95, studio.generate.p95, studio.playback.p95, scale.v1000.open, scale.v1000.peak_working_set, scale.v5000.open, scale.v5000.peak_working_set, memory.song160.retained_growth, memory.song160.capped_history, memory.notes100k.retained_growth, memory.notes100k.capped_history, memory.notes1m.retained_growth, memory.notes1m.capped_history.
Gate complete: no.

Blockers and owner-pending checks:

- No designated reference host: the 16.7 ms visible-rendering target cannot be claimed beyond 'on this host'.
- The frame-budget baseline (MG-544) measured the accelerated path with software OpenGL (llvmpipe) in a remote session; a run with another renderer or platform is labelled 'different settings' and not compared. GPU reset, Remote Desktop and RemoteFX validation are owner-pending (MG-429, MG-549).
- The studio (MG-542) and interaction (MG-545) baselines were measured on the windows platform; gate runs use the offscreen platform so no window appears on the owner's desktop, so those rows are 'different settings' until an offscreen baseline is recorded (the first offscreen gate run can serve as one).
- Importing a 1,000,000-note .mgproj fails outright (MG-550); not a metric until the import succeeds.
- notes1m interaction commit p95 misses 100 ms (MG-545); notes1m frame p95s miss 33 ms on both paths (MG-544).
- notes100k whole-song zoom misses 33 ms on the raster path (MG-544).
- Archive import takes seconds to tens of seconds on every size (MG-550).
- The baseline host was loaded during most recorded runs (loaded_host true); run-to-run spread is large.

Not gated here:

- MG-543 stress fixtures: the generator's measure mode is a fixture timing log without a report schema; its fixtures are the inputs of the benchmarks gated here.
- MG-547 async jobs and MG-549 render fallback: Qt-free and GUI CTest checks (core.jobs_standalone, test_async_jobs, core.pianoroll_render_fallback, test_render_fallback) run in the Release suite with their own pass rules; their printed timings are not compared with baselines.
