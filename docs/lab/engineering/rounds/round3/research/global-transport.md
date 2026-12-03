# Research notes: MG-396 Global transport

Sources: S678, S679 (docs/lab/engineering/research/sources.json). Paraphrased; design inputs only.

| Source | What it says (paraphrase) | Design hypothesis | Alternatives considered | Test |
|---|---|---|---|---|
| S678 Live 12 manual 3.1, 3.6 | One control bar holds transport and tempo; switching the main views during playback changes only the interface | One header transport for all workspaces keeps playback, position, loop, tempo, key and meter visible across view changes | Transport per page; menu-only transport | `test_global_transport` (switches during playback) |
| S679 WCAG 2.2 SC 1.4.2 | Audio that plays by itself must be pausable or stoppable | Playback starts only on Play; Stop and Play/Pause reachable by key and button in every workspace | Auto-play after composing (rejected) | `test_global_transport` (nothing plays by itself) |

Design notes (project decisions):

- Play/Pause and Stop are dispatcher commands in both shells (keys unchanged); Return to start and Loop (Ctrl+L) are
  Studio 2.0 Transport menu commands; the header buttons dispatch the same commands.
- The readout is derived from the song and the transport snapshot (bar.beat.tick, tempo, key, meter at the playhead);
  other owners show the song start and are named; tempo, key and meter are not edited here.
- Loop = selected bars, else the whole song rounded up to whole bars; refused with a reason when the song is not loaded.

## Limits

- Logical transport only in tests (no audio device); speaker output is owner-pending and not claimed.
