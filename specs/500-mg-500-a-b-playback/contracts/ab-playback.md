# Contract: A/B playback (MG-500)

```cpp
namespace mg::exporter {
enum class AbSide { A, B };
const char* abSideName(AbSide);
struct AbPair { Composition a, b; std::string keyA, keyB; std::vector<std::string> aligned, onlyInB; };
AbPair prepareAbPair(const Composition& original, const Composition& candidate, const PreviewMix& mix,
                     const std::string& idA, const std::string& idB);
struct AbSwitch { double toSeconds; bool resume; std::string text; };
AbSwitch planAbSwitch(const Composition& from, const Composition& to, double positionSeconds, bool playing, AbSide target);
}
```

Qt `mg::gui::AbAuditionController(qt::TransportService*, qt::MidiOutputService* = nullptr)`: `load(...)`,
`setOutput(InApp|ExternalMidi)` (midi.no_output), `play()`, `pause()`, `stop()`, `switchTo(side)`, `toggle()`,
`invalidate()`, `stale()`, `active()`, `position()`, `playing()`, `describe()`, `lastSwitch()`, `setClock(fn)`;
errors `ab.not_loaded`, `ab.stale`. Panel `AbAuditionPanel(controller*)` object names: `abAuditionPanel`,
`abAuditionPlay`, `abAuditionHearA`, `abAuditionHearB`, `abAuditionToggle`, `abAuditionState`, `abAuditionAligned`.
