# Stopped gate run run-20261201T173942Z (kept as evidence, not the recorded gate run)

- studio_baseline finished (exit 0, 25.7 s) and frame_budget_bench finished (exit 0, 569.7 s; report written with 18
  rows, load 1.00 before / 0.96 after) on the windows platform with a visible window.
- While frame_budget_bench drew the notes1m cases on the accelerated path (software OpenGL, median p95 6.4 s per zoom
  frame), its window did not process messages for longer than Windows' 5 s limit and showed "(Not Responding)" on the
  owner's Remote Desktop screen. The lead reported it as hung (511 s CPU, then idle) at about 12:49; by the time it was
  checked the process had already exited normally at 12:49:35 with its report written. It was a blocked UI thread
  during multi-second frames, not a deadlock: the report holds every row.
- The run was then stopped on purpose while interaction_latency_bench was running (process killed, no report), so the
  owner's desktop stays free of benchmark windows. No gate summary was written for this run.
- Changes made afterwards: the frame-budget widget is kept off the desktop (Qt::WA_DontShowOnScreen; frames are drawn
  into an image or a framebuffer object, so the measurement itself is unchanged); every other benchmark runs on the
  offscreen platform; each benchmark has a timeout (manifest timeout_s) after which the runner kills it and reports
  its metrics as not measured.
- A check run of the changed frame bench (song160, 60 frames, 1 run) found the OpenGL renderer had changed since the
  MG-544 baseline from software llvmpipe in a remote session to the hardware NVIDIA GPU; the gate therefore labels such
  rows "different settings" instead of comparing them.
