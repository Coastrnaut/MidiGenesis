# Contracts: MG-2118

- export_report.json gains items of kind `tuning_gap` (changed or dropped) for MIDI targets; `controllers` detail becomes
  "<n> of <m> controller events not written" and is left out when n = 0.
- dropAudibility(`tuning_gap`) = audible (unknown kinds are already audible).
- MusicXML: `<wedge>`, `<pedal>` and `<words>` directions inside the existing part and measure structure.
