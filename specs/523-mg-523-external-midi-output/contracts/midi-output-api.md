# Contract: External MIDI output API (MG-523)

## Core (`include/midigenesis/midi/output_schedule.h`)

```cpp
namespace mg::midi::output {
struct TimedMessage { double seconds; std::uint32_t packed; };
std::vector<TimedMessage> scheduleComposition(const Composition& c, double fromSeconds = 0.0);
std::vector<std::uint32_t> safeResetMessages(const std::vector<std::pair<int, int>>& sounding);
inline constexpr int kResetControllersPerChannel = 4;
}
```

## Service layer (`include/midigenesis/qt/midi_devices.h`)

```cpp
class MidiOutputPort { apiName, deviceNames, open(index), send(packed), reset(), close(), isOpen() };
std::unique_ptr<MidiOutputPort> makeWinMmOutputPort();
class MockMidiOutputPort;   // setDevices, setClock, unplug, sent() {packed, atMs}, resets(), openCount()
class MidiOutputService : public QObject {
    Status choose(const QString&);  void turnOff();  QStringList devices();
    Status play(const Composition&, double fromSeconds = 0);   // midi.no_output, midi.empty
    void stop();  void panic();  bool playing() const;  std::size_t soundingNotes() const;
    void setClock(std::function<std::int64_t()>);  void pump();   // MOCK timing hooks
    State state() const;  QString statusText() const;
signals: void stateChanged(); void playingChanged(bool);
};
```

Errors:

- `midi.device_busy`, `midi.device_missing` and `midi.open_failed` come from `choose`.
- `midi.device_lost` comes from a send. It changes the state to Lost.

## Studio

- `MainWindow::Options::midiOutputPortFactory` defaults to WinMM. Tests inject the mock.
- `MainWindow::midiOutput()` returns the output service.
- Transport menu:
  - "Play on e&xternal MIDI device" (`actionPlayExternal`)
  - "MIDI &panic (all notes off)" (`actionMidiPanic`)
- MIDI devices dialog:
  - `midiOutputDevice` (combo)
  - `midiOutputStatus` (label)
