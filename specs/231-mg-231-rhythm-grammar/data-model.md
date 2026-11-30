# Data model: MG-231

- **RhythmEvent**: `start`, `duration` (ticks, > 0), `layer` (0 low register, 1 high register), `accent` (0 none, 1 medium, 2 strong).
- **RhythmFigure**: `pulse` (ticks) and `events` sorted by (start, layer); within one layer events never overlap.
- **Rendering**: layer -> register half and chord-tone pitch; accent -> velocity 68 / 92 / 112.
- **Errors**: `rhythm.infeasible`, `rhythm.unknown_strategy`; parameter `variant` in [0, 2].