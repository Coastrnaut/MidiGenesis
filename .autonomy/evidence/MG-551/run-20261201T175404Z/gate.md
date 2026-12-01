# Performance gate run run-20261201T175404Z

Reference host: none designated (owner-pending). Values hold for the host and settings named here only.

- studio: Intel(R) Core(TM) i9-14900K, 32 logical processors, 64 GiB,Windows 11 Version 26H2 kernel 10.0.26300, Qt 6.11.1, Release; load 1 before / 1 after
- frame: Intel(R) Core(TM) i9-14900K, 32 logical processors, 64 GiB,Windows 11 Version 26H2 kernel 10.0.26300, Qt 6.11.1, Release; load 0.9962 before / 0.4978 after
- interaction: Intel(R) Core(TM) i9-14900K, 32 logical processors, 64 GiB,Windows 11 Version 26H2 kernel 10.0.26300, Qt 6.11.1, Release; load 0.4658 before / 0.7295 after
- scale: Intel(R) Core(TM) i9-14900K, logical processors not recorded, memory not recorded,Windows 11 Version 26H2 kernel 10.0.26300, Qt 6.11.1, Release; load 0.554 before / 0.9589 after
- memory: Intel(R) Core(TM) i9-14900K, 32 logical processors, 64 GiB,Windows 11 Version 26H2 kernel 10.0.26300, Qt 6.11.1, Release; load 0.8993 before / 0.4227 after
- startup: Intel(R) Core(TM) i9-14900K, 32 logical processors, 64 GiB,Windows 11 Version 26H2 kernel 10.0.26300, Qt 6.11.1, Release; load 0.422 before / 0.316 after

| Metric | Value | Baseline | Regressed | Target | Comparison |
|---|---:|---:|---|---|---|
| studio.paint.p95 | 24.0769 ms | 19.3688 | no | - | different settings (platform offscreen vs windows) |
| studio.edit.p95 | 324.6349 ms | 229.4105 | no | - | different settings (platform offscreen vs windows) |
| studio.save.p95 | 5.4939 ms | 5.5023 | no | - | different settings (platform offscreen vs windows) |
| studio.open.p95 | 1303.5021 ms | 72.4378 | no | - | different settings (platform offscreen vs windows) |
| studio.generate.p95 | 46.1579 ms | 13.161 | no | - | different settings (platform offscreen vs windows) |
| studio.playback.p95 | 27.0539 ms | 10.2604 | no | - | different settings (platform offscreen vs windows) |
| frame.song160.scroll.raster.p95 | 1.622 ms | 0.4995 | no | met on this host (<= 16.7 ms); met on this host (<= 33 ms) [raster] | contaminated (another agent's frame_budget_bench ran 13:03-13:06 local time during this report (12:55-13:06:40)) |
| frame.song160.scroll.accelerated.p95 | 2.9984 ms | 1.9561 | no | - [accelerated (hardware OpenGL: NVIDIA RTX A6000/PCIe/SSE2)] | contaminated (another agent's frame_budget_bench ran 13:03-13:06 local time during this report (12:55-13:06:40)) |
| frame.song160.zoom.raster.p95 | 8.3268 ms | 2.5003 | no | met on this host (<= 16.7 ms); met on this host (<= 33 ms) [raster] | contaminated (another agent's frame_budget_bench ran 13:03-13:06 local time during this report (12:55-13:06:40)) |
| frame.song160.zoom.accelerated.p95 | 90.2853 ms | 16.9215 | no | - [accelerated (hardware OpenGL: NVIDIA RTX A6000/PCIe/SSE2)] | contaminated (another agent's frame_budget_bench ran 13:03-13:06 local time during this report (12:55-13:06:40)) |
| frame.song160.overlay.raster.p95 | 2.1333 ms | 0.9103 | no | met on this host (<= 16.7 ms); met on this host (<= 33 ms) [raster] | contaminated (another agent's frame_budget_bench ran 13:03-13:06 local time during this report (12:55-13:06:40)) |
| frame.song160.overlay.accelerated.p95 | 19.7304 ms | 3.8057 | no | - [accelerated (hardware OpenGL: NVIDIA RTX A6000/PCIe/SSE2)] | contaminated (another agent's frame_budget_bench ran 13:03-13:06 local time during this report (12:55-13:06:40)) |
| frame.notes100k.scroll.raster.p95 | 14.7424 ms | 3.9963 | no | met on this host (<= 16.7 ms); met on this host (<= 33 ms) [raster] | contaminated (another agent's frame_budget_bench ran 13:03-13:06 local time during this report (12:55-13:06:40)) |
| frame.notes100k.scroll.accelerated.p95 | 73.2359 ms | 28.9226 | no | - [accelerated (hardware OpenGL: NVIDIA RTX A6000/PCIe/SSE2)] | contaminated (another agent's frame_budget_bench ran 13:03-13:06 local time during this report (12:55-13:06:40)) |
| frame.notes100k.zoom.raster.p95 | 65.8017 ms | 33.8244 | no | missed on this host (<= 16.7 ms); missed on this host (<= 33 ms) [raster] | contaminated (another agent's frame_budget_bench ran 13:03-13:06 local time during this report (12:55-13:06:40)) |
| frame.notes100k.zoom.accelerated.p95 | 487.2057 ms | 524.3729 | no | - [accelerated (hardware OpenGL: NVIDIA RTX A6000/PCIe/SSE2)] | contaminated (another agent's frame_budget_bench ran 13:03-13:06 local time during this report (12:55-13:06:40)) |
| frame.notes100k.overlay.raster.p95 | 8.1087 ms | 7.7996 | no | met on this host (<= 16.7 ms); met on this host (<= 33 ms) [raster] | contaminated (another agent's frame_budget_bench ran 13:03-13:06 local time during this report (12:55-13:06:40)) |
| frame.notes100k.overlay.accelerated.p95 | 50.9091 ms | 32.5575 | no | - [accelerated (hardware OpenGL: NVIDIA RTX A6000/PCIe/SSE2)] | contaminated (another agent's frame_budget_bench ran 13:03-13:06 local time during this report (12:55-13:06:40)) |
| frame.notes1m.scroll.raster.p95 | 49.8211 ms | 36.4114 | no | missed on this host (<= 16.7 ms); missed on this host (<= 33 ms) [raster] | contaminated (another agent's frame_budget_bench ran 13:03-13:06 local time during this report (12:55-13:06:40)) |
| frame.notes1m.scroll.accelerated.p95 | 346.4987 ms | 281.8145 | no | - [accelerated (hardware OpenGL: NVIDIA RTX A6000/PCIe/SSE2)] | contaminated (another agent's frame_budget_bench ran 13:03-13:06 local time during this report (12:55-13:06:40)) |
| frame.notes1m.zoom.raster.p95 | 857.3474 ms | 456.064 | no | missed on this host (<= 16.7 ms); missed on this host (<= 33 ms) [raster] | contaminated (another agent's frame_budget_bench ran 13:03-13:06 local time during this report (12:55-13:06:40)) |
| frame.notes1m.zoom.accelerated.p95 | 10331.4557 ms | 3686.5723 | no | - [accelerated (hardware OpenGL: NVIDIA RTX A6000/PCIe/SSE2)] | contaminated (another agent's frame_budget_bench ran 13:03-13:06 local time during this report (12:55-13:06:40)) |
| frame.notes1m.overlay.raster.p95 | 45.6529 ms | 257.5007 | no | missed on this host (<= 16.7 ms); missed on this host (<= 33 ms) [raster] | contaminated (another agent's frame_budget_bench ran 13:03-13:06 local time during this report (12:55-13:06:40)) |
| frame.notes1m.overlay.accelerated.p95 | 336.8725 ms | 872.1716 | no | - [accelerated (hardware OpenGL: NVIDIA RTX A6000/PCIe/SSE2)] | contaminated (another agent's frame_budget_bench ran 13:03-13:06 local time during this report (12:55-13:06:40)) |
| interaction.song160.click_select.p95 | 0.7346 ms | 0.5124 | no | met on this host (<= 100 ms) | contaminated (another agent's frame_budget_bench ran from 13:07:03 during this report (13:06:40-13:17)) |
| interaction.song160.drag_preview.p95 | 0.8607 ms | 0.5887 | no | met on this host (<= 100 ms) | contaminated (another agent's frame_budget_bench ran from 13:07:03 during this report (13:06:40-13:17)) |
| interaction.song160.commit.p95 | 3.4673 ms | 1.923 | no | met on this host (<= 100 ms) | contaminated (another agent's frame_budget_bench ran from 13:07:03 during this report (13:06:40-13:17)) |
| interaction.song160.store_ui_block.p95 | 1.269 ms | 0.9884 | no | met on this host (<= 100 ms) | contaminated (another agent's frame_budget_bench ran from 13:07:03 during this report (13:06:40-13:17)) |
| interaction.notes100k.click_select.p95 | 9.8637 ms | 7.8373 | no | met on this host (<= 100 ms) | contaminated (another agent's frame_budget_bench ran from 13:07:03 during this report (13:06:40-13:17)) |
| interaction.notes100k.drag_preview.p95 | 10.2308 ms | 10.207 | no | met on this host (<= 100 ms) | contaminated (another agent's frame_budget_bench ran from 13:07:03 during this report (13:06:40-13:17)) |
| interaction.notes100k.commit.p95 | 62.939 ms | 76.4227 | no | met on this host (<= 100 ms) | contaminated (another agent's frame_budget_bench ran from 13:07:03 during this report (13:06:40-13:17)) |
| interaction.notes100k.store_ui_block.p95 | 10.0733 ms | 15.0548 | no | met on this host (<= 100 ms) | contaminated (another agent's frame_budget_bench ran from 13:07:03 during this report (13:06:40-13:17)) |
| interaction.notes1m.click_select.p95 | 103.0211 ms | 71.4622 | no | missed on this host (<= 100 ms) | contaminated (another agent's frame_budget_bench ran from 13:07:03 during this report (13:06:40-13:17)) |
| interaction.notes1m.drag_preview.p95 | 79.5753 ms | 75.8995 | no | met on this host (<= 100 ms) | contaminated (another agent's frame_budget_bench ran from 13:07:03 during this report (13:06:40-13:17)) |
| interaction.notes1m.commit.p95 | 792.0195 ms | 688.8747 | no | missed on this host (<= 100 ms) | contaminated (another agent's frame_budget_bench ran from 13:07:03 during this report (13:06:40-13:17)) |
| interaction.notes1m.store_ui_block.p95 | 76.9004 ms | 72.0765 | no | met on this host (<= 100 ms) | contaminated (another agent's frame_budget_bench ran from 13:07:03 during this report (13:06:40-13:17)) |
| scale.v1000.open | 1.5084 ms | 1.3077 | no | - | same host, loaded host |
| scale.v1000.peak_working_set | 19075072 bytes | 18989056 | no | - | same host, loaded host |
| scale.v5000.open | 2.331 ms | 1.3513 | no | - | same host, loaded host |
| scale.v5000.peak_working_set | 21204992 bytes | 21209088 | no | - | same host, loaded host |
| memory.song160.retained_growth | 1564672 bytes | 1368064 | no | - | same host, loaded host |
| memory.song160.capped_history | 15672400 bytes | 15672400 | no | - | same host, loaded host |
| memory.notes100k.retained_growth | 749568 bytes | 1032192 | no | - | same host, loaded host |
| memory.notes100k.capped_history | 21604944 bytes | 21604944 | no | - | same host, loaded host |
| memory.notes1m.retained_growth | 5152768 bytes | 9261056 | no | - | same host, loaded host |
| memory.notes1m.capped_history | 216004944 bytes | 216004944 | no | - | same host, loaded host |
| startup.song160.open.p95 | 68.439 ms | 127.247 | no | - | same host |
| startup.song160.open_after_unclean.p95 | 79.595 ms | 226.159 | no | - | same host |
| startup.song160.import_mgproj.p95 | 43.162 ms | 68.344 | no | - | same host |
| startup.song160.import_smf.p95 | 8.739 ms | 10.852 | no | - | same host |
| startup.song160.import_archive.p95 | 1324.018 ms | 1798.761 | no | - | same host |
| startup.notes100k.open.p95 | 769.087 ms | 1248.72 | no | - | same host |
| startup.notes100k.open_after_unclean.p95 | 1349.564 ms | 1923.058 | no | - | same host |
| startup.notes100k.import_mgproj.p95 | 1413.874 ms | 1749.792 | no | - | same host |
| startup.notes100k.import_smf.p95 | 84.44 ms | 167.155 | no | - | same host |
| startup.notes100k.import_archive.p95 | 5908.276 ms | 9149.559 | no | - | same host |
| startup.notes1m.open.p95 | 10499.865 ms | 14804.03 | no | - | same host |
| startup.notes1m.open_after_unclean.p95 | 12087.3 ms | 71714.228 | no | - | same host |
| startup.notes1m.import_smf.p95 | 704.737 ms | 1297.737 | no | - | same host |
| startup.notes1m.import_archive.p95 | 15791.696 ms | 38088.405 | no | - | same host |

Regressions: none. Missing: none.
Gate complete: yes.

Blockers and owner-pending checks:

- No designated reference host: the 16.7 ms visible-rendering target cannot be claimed beyond 'on this host'.
- The frame-budget baseline (MG-544) measured the accelerated path with software OpenGL (llvmpipe) in a remote session; a run with another renderer or platform is labelled 'different settings' and not compared. GPU reset, Remote Desktop and RemoteFX validation are owner-pending (MG-429, MG-549).
- The studio (MG-542) and interaction (MG-545) baselines were measured on the windows platform; gate runs use the offscreen platform so no window appears on the owner's desktop, so those rows are 'different settings' until an offscreen baseline is recorded (the first offscreen gate run can serve as one).
- Importing a 1,000,000-note .mgproj fails outright (MG-550); not a metric until the import succeeds.
- notes1m interaction commit p95 misses 100 ms (MG-545); notes1m frame p95s miss 33 ms on both paths (MG-544).
- notes100k whole-song zoom misses 33 ms on the raster path (MG-544).
- Archive import takes seconds to tens of seconds on every size (MG-550).
- The baseline host was loaded during most recorded runs (loaded_host true); run-to-run spread is large.

Measured under concurrent load (reported, not compared):

- frame: another agent's frame_budget_bench ran 13:03-13:06 local time during this report (12:55-13:06:40)
- interaction: another agent's frame_budget_bench ran from 13:07:03 during this report (13:06:40-13:17)

Not gated here:

- MG-543 stress fixtures: the generator's measure mode is a fixture timing log without a report schema; its fixtures are the inputs of the benchmarks gated here.
- MG-547 async jobs and MG-549 render fallback: Qt-free and GUI CTest checks (core.jobs_standalone, test_async_jobs, core.pianoroll_render_fallback, test_render_fallback) run in the Release suite with their own pass rules; their printed timings are not compared with baselines.
