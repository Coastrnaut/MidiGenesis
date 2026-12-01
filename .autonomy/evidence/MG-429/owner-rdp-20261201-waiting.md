# MG-429 / MG-544 remote-desktop benchmarks: waiting for a quiet host

Recorded 2026-12-01 by the owner-validation automation agent. **No remote-desktop timing result is recorded.**

## Runs attempted and stopped

1. Run started about 18:03Z (frame_budget_bench PID 66372). The lead stopped it because another worktree's
   frame_budget_bench (agent-ad690b600902df4d1) was running at the same time, and because the bench window was
   shown on the owner's Remote Desktop screen ("Not Responding"). Marked **interrupted, reason: concurrent
   benchmark on the host**. Its timing numbers are discarded and not used.
2. Rerun started 18:06:52Z with frame_budget_bench made off-screen by a local, uncommitted
   `Qt::WA_DontShowOnScreen` line (the same change another agent is making) and a wait for other worktrees'
   benchmarks. Another agent's interaction_latency_bench started at nearly the same moment. The lead stopped the
   rerun (frame_budget_bench PID 29080). Marked **interrupted, reason: concurrent benchmark on the host**. Its
   timing numbers are discarded. Host load at its start: CPU 84%, 49 compiler/linker/MSBuild processes (other
   agents compiling).

## Non-timing observation from these runs (configuration only)

In this Remote Desktop session (SM_REMOTESESSION=1), the roll's render probe reported "OpenGL 4.6, renderer NVIDIA
RTX A6000/PCIe/SSE2, vendor NVIDIA Corporation" (adapters: Microsoft Remote Display Adapter 10.0.26100.9818 and
NVIDIA RTX A6000 driver 32.0.15.9672). So a hardware OpenGL context is available over Remote Desktop on this host,
unlike the earlier session recorded in real-validation.md (llvmpipe). With preference Auto, the roll still chose
"Software rendering (remote session)", as designed.

## To do when the lead reports a quiet host

Run once, with nothing else benchmarking, and record host load:
`roll_render_bench --frames 60`, native `test_layered_roll_accel`, and `frame_budget_bench --out <file> --frames 120 --runs 3`
(off-screen, killed after 1800 s), then `python -I scripts/frame_budget_check.py <file> --record`.
`Invoke-OwnerRenderBenchmarks` in scripts/owner/owner-common.ps1 runs exactly these.
