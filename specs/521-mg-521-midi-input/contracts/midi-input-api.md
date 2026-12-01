# Contract: MIDI input API (MG-521)

## Core (`include/midigenesis/midi/live.h`, Qt-free)

```cpp
namespace mg::midi::live {
enum class MessageKind : std::uint8_t { NoteOff, NoteOn, PolyPressure, ControlChange, ProgramChange, ChannelPressure, PitchBend };
struct ShortMessage { MessageKind kind; int channel; int data1; int data2; std::int64_t timeMs; };
std::optional<ShortMessage> decodeShort(std::uint32_t packed, std::int64_t timeMs);  // nullopt: system/invalid
std::uint32_t packShort(int status, int data1, int data2);                          // status | d1<<8 | d2<<16
std::uint32_t pack(const ShortMessage& m);                                          // NoteOff packs as 0x8n
std::string noteName(int pitch);                                                    // "C4 (60)", "F#3 (54)"
std::string describe(const ShortMessage& m);                                        // "Note on C4 (60) velocity 100, channel 1"
}
```

## Service layer (`include/midigenesis/qt/midi_devices.h`)

```cpp
namespace mg::qt {
QStringList disambiguateDeviceNames(const QStringList& raw);  // "A","A" -> "A","A (2)"
class MidiInputPort {
public:
    using MessageFn = std::function<void(std::uint32_t packed, std::int64_t timeMs)>;  // any thread
    using ClosedFn = std::function<void(const QString& reason)>;                         // any thread
    virtual ~MidiInputPort() = default;
    virtual QString apiName() const = 0;      // "WinMM" | "mock"
    virtual QStringList deviceNames() = 0;    // raw names, index order
    virtual Status open(int index, MessageFn onMessage, ClosedFn onClosed) = 0;
    virtual void close() = 0;                 // idempotent; no callbacks after it returns
    virtual bool isOpen() const = 0;
};
std::unique_ptr<MidiInputPort> makeWinMmInputPort();
class MockMidiInputPort;  // setDevices, setBusy, inject(packed, ms), unplug(), openCount(), openedIndex()
class MidiInputService : public QObject {  // GUI thread
    enum class State { Off, Connected, Lost, Failed };
    QStringList devices();
    Status choose(const QString& name);   // "" = None
    void turnOff();
    void checkPresence();
    State state() const; QString deviceName() const; QString reason() const; QString statusText() const;
    qint64 messageCount() const; std::optional<midi::live::ShortMessage> lastMessage() const;
    void setPort(std::unique_ptr<MidiInputPort>);  // closes the current device first
signals:
    void messageReceived(const mg::midi::live::ShortMessage&);
    void stateChanged();
};
}
```

Error codes: `midi.device_missing` (the name is not present), `midi.device_busy` (`MMSYSERR_ALLOCATED`), `midi.open_failed` (any other open error, with the code in the message), `midi.no_port`.

## Studio

- `MainWindow::midiInput()` returns the service.
- `MainWindow::midiDevicesDialog()` opens the dialog on demand.
- Transport > MIDI devices... has the object name `actionMidiDevices`, access key D and no default shortcut.
