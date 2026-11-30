# Native inference strategy (MG-075)

Status: **evaluation only — no inference backend integrated.** The core stays native MSVC and model-free.

## Measured on the reference host (evidence: `.autonomy/evidence/MG-075/`)
| Item | Value | Kind |
|---|---|---|
| GPU | NVIDIA RTX A6000, 49 140 MiB, compute capability 8.6, driver 596.72 | real hardware (`nvidia-smi`) |
| CUDA toolkit | not installed | probe |
| Python onnxruntime / torch | not installed | probe |
| ONNX Runtime DLL | `C:\Windows\System32\onnxruntime.dll` present (OS component, not evaluated or linked) | probe |
| Algorithmic composition, 160-bar reference song | p50 8.63 ms, p95 9.06 ms (n=10, Release, 1 thread, ~6 981 notes) | real CPU measurement |
| Worker protocol round trip | p50 53.7 µs, p95 65.4 µs (n=200, Release) | **mock worker — IPC overhead only** |

No model-inference latency or throughput is reported because no approved model or backend is installed.

## Options
1. **Isolated worker process (chosen architecture, MG-068).** Any runtime (ONNX Runtime, a Python
   sidecar, a vendor SDK) runs out of process behind the JSON-lines protocol. GUI/core remain native MSVC;
   crashes and leaks are contained; licenses stay separable.
2. **In-process ONNX Runtime (C++ API).** Lowest latency, but adds a large binary dependency and couples
   process stability to the model runtime. Would live only in `mg_qtsupport`/a plugin, never `mg_core`.
3. **Python sidecar (PyTorch/Transformers).** Fastest path to research models; heavy install; must remain
   optional and approved per AutoCreator §2–3.

## Decision
Keep option 1. Before any real backend work the owner must (a) approve a specific model in
`models/manifests/`, (b) approve installing its runtime, and (c) approve
downloading weights. Then benchmark installed backend vs CPU fallback with `bench_tool` and record real
evidence separately from mocks.
