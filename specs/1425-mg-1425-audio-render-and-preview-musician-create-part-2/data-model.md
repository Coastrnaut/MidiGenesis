# Data Model: MG-1425

- **Loop region**: `start`, `end` seconds; valid when `end - start >= 0.001`.
- **Pass schedule**: ordered `(secondsFromLoopStart, packed)`; first the program changes at 0, then controls and notes with
  `start <= t < end`; note-offs at `min(noteEnd, end) - start`; ends with no note sounding.
- **Queued change (preview)**: PCM of the same channel count and sample rate + content key; replaced by a newer queue; cleared by setPcm/stop.
- **Queued change (external)**: a composition; replaced by a newer queue; applied at the next wrap; cleared by stop.
- **Pass counter**: number of passes started since `playLoop` (external) / number of swaps applied (preview).

State (external): Connected+idle → playLoop → Looping(pass k) → wrap → Looping(pass k+1) … → stop (safe reset) → idle; send failure → Lost.
