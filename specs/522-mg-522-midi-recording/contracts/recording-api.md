# Contract: MIDI recording API (MG-522)

## Core (`include/midigenesis/midi/recording.h`)

```cpp
namespace mg::midi::recording {
struct CapturedNote { int pitch, velocity, channel; std::int64_t onMs, offMs; };
class TakeCapture { void start(int64 originMs); bool active() const; void feed(const live::ShortMessage&);
                    std::vector<CapturedNote> finish(int64 stopMs); void cancel(); size_t openNotes() const; };
std::vector<Note> takeToNotes(const std::vector<CapturedNote>&, const TimeMap&, Tick startTick);
std::vector<Note> quantizePreview(const std::vector<Note>&, Tick grid, int strengthPercent);
Status applyTake(Composition&, StableId track, const std::vector<Note>&);
// refusals: record.no_track, edit.locked, record.empty, record.range (composition unchanged)
}
```

## Service layer

`qt::MidiInputService::clockMs()` returns the milliseconds since the current device was opened, or 0 when no device is open.

## GUI (`src/gui/midi_recorder.h`)

```cpp
class MidiRecorder : public QObject {
    bool arm(StableId, QString* err);   void disarm();   StableId armedTrack() const;
    void setStartTickProvider(std::function<Tick()>);
    bool start(QString* err);           // record.not_armed, record.no_input, record.busy, edit.locked, record.no_track
    bool stop(QString* err);            // record.empty when no note was captured
    bool recording() const; bool hasPendingTake() const; const std::vector<Note>& pendingTake() const;
    std::int64_t originMs() const; bool inputLost() const;
    std::vector<Note> quantizedPreview(Tick grid, int strength) const;
    bool keep(bool quantized, Tick grid, int strength, QString* err);  // one StudioDocument::apply
    void discard();
signals: void stateChanged();
};
```

## Studio

- `MainWindow::midiRecorder()` and `MainWindow::takeReviewDialog()`.
- Transport menu entries:
  - "Record &arm active track" (`actionRecordArm`, checkable);
  - "&Record" (`actionRecord`, Ctrl+Shift+R).
