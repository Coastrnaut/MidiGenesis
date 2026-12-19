# Data model: MG-1496

- **InfillControls**: `std::optional<int> low, high` (both or neither, 0 <= low <= high <= 127); `std::optional<int>
  polyphony` (>= 1); `std::vector<int> density` (empty = off; size 1 or endBar - startBar; each >= 0);
  `std::optional<double> busyness` (0..1).
- **RegenSpec::controls**: `std::optional<InfillControls>`; unset = off.
- **RegenReport** counters: `controlsFolded`, `controlsLeftOutRange`, `controlsLeftOutBusyness`,
  `controlsLeftOutDensity`, `controlsLeftOutPolyphony` (all 0 when off).
- Position of a note: sixteenth index = floor(tick in bar / (ppq/4)); strength 2 when tick in bar is a multiple of the
  beat (ticksPerBeat), 1 when a multiple of half a beat, else 0.
