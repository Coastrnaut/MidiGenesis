# Performance and memory

All numbers below were measured on one machine with `bench_tool` (tests/tools/bench_tool.cpp).
Raw JSON is in `.autonomy/evidence/MG-124/` and `.autonomy/evidence/MG-075/`. Nothing here is
estimated or extrapolated. Results on other hardware will differ.

## Machine

| Item | Value |
|---|---|
| CPU | Intel Core i9-14900K |
| RAM | 64 GB |
| Disk | Samsung SSD 9100 PRO 4 TB (NVMe) |
| GPU | NVIDIA RTX A6000 (not used: every engine runs on the CPU) |
| OS | Windows 11 Pro 10.0.26300 x64 |
| Build | MSVC 19.51 Release (`/O2`), Qt 6.11.1 |

## Reference song pipeline (MG-124)

Command: `bench_tool pipeline 30 <dir>`. Each of the 30 runs composes the 160-bar
progressive-trance reference song (128 BPM, D minor; about 5 minutes of music, 6,963 notes) with a
different seed. It then analyses the song, renders a 44.1 kHz stereo WAV, exports the full
production bundle, and re-reads the exported MIDI. Times are wall clock per run.

| Stage | p50 | p95 | max |
|---|---|---|---|
| Compose (algorithmic, single thread) | 7.4 ms | 18.1 ms | 19.4 ms |
| Analysis (39 metrics + composite score) | 20.9 ms | 48.7 ms | 52.3 ms |
| WAV render (original oscillator synth) | 1.55 s | 3.40 s | 5.18 s |
| Full bundle export (MIDI, per-track, variations, WAV, MusicXML, JSON, hashes) | 1.69 s | 3.75 s | 3.76 s |
| MIDI re-read of the exported file | 1.3 ms | 2.4 ms | 4.9 ms |

**Memory:** the process peak working set was 272 MiB over the 30 runs. The working set at the
end was 15 MiB, against 12.7 MiB at start.

**Load during this run:** three other compilers were building the project at the same time.
The p95 and max values therefore include contention. The p50 values are the representative
figures.

## Earlier measurements (MG-075)

- Composing the reference song alone, Release, 50 runs: p50 8.63 ms, p95 9.06 ms. This run had no
  concurrent load.
- Worker-protocol round trip against the **mock** worker: p50 53.7 µs. This is IPC overhead only
  and says nothing about model inference speed. No real model is approved or installed.

## Not measured

- Neural or LLM inference latency: no model is approved, so there is nothing real to measure.
- Studio frame times on very large projects, and memory under long editing sessions.
- Other CPUs, GPUs and laptops.

## Reproduce

```powershell
cmake --build --preset windows-msvc-release
$env:PATH = "C:\Qt\6.11.1\msvc2022_64\bin;$env:PATH"
build\windows-msvc\Release\bench_tool.exe pipeline 30 $env:TEMP\mg-bench
build\windows-msvc\Release\bench_tool.exe compose 50
```
