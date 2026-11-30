# Contract: `midigenesis midi-export`

```
midigenesis midi-export FILE.mid|FILE.mgproj --dir DIR [--name NAME] [--articulations none|keyswitch-basic|cc-basic|MAP.json]
                        [--lanes LANES.json] [--exclude-muted]
```

- Success (exit 0), stdout one line:
  `midi-export <folder> stems=<n> excluded=<m> keyswitches=<k> lane_events=<e> song_sha256=<hex>`
- Exit 2: usage (missing FILE or --dir, unknown flag value form, `--name` empty).
- Exit 3: I/O (unreadable map/lanes file, destination exists `production.exists`, cannot create folder).
- Exit 4: input composition parse failure.
- Exit 5: validation (`artmap.*`, `lanes.*`, `production.empty`, collisions/conflicts); stderr `error: [code] message`.
- Never writes outside `DIR/<name>`; never opens a network connection.

# Contract: core API (`midigenesis/export/production_midi.h`)

- `Result<ArticulationMap> builtinArticulationMap(name, ppq)`; `Result<ArticulationMap> parseArticulationMap(text, ppq)`
- `Result<std::vector<ControllerLane>> parseControllerLanes(text, const Composition&)`
- `Result<ProductionSmf> buildProductionSmf(const Composition&, const ProductionOptions&)` (in memory: song + per-track stats)
- `Result<ProductionResult> exportProductionMidi(const Composition&, const std::string& parentDir, const ProductionOptions&)`
- `std::string gmProgramName(int program)`

# Contract: studio

File menu action object name `actionExportProductionMidi`, text "Export production &MIDI...", status tip set;
`MainWindow::exportProductionMidiTo(dir, name)` returns `Status` and shows the result in the status bar.
