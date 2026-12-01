# Contract: key audition (MG-520)

```cpp
namespace mg::gui {
class KeyAuditioner : public QObject {
    static constexpr double kMaxHoldSeconds = 4.0;
    static constexpr const char* kLabel = "key audition";
    KeyAuditioner(StudioDocument*, qt::TransportService*, std::function<const exporter::SynthBackend*()>, std::function<StableId()>, QObject* parent = nullptr);
    static Composition noteComposition(const Composition& song, StableId track, int pitch);
    bool press(int pitch, QString* error = nullptr);
    void release();
    void cancel(const QString& reason);
    bool active() const; int pitch() const; QString lastStopReason() const; QString statusText() const;
signals: void started(int pitch); void stopped(const QString& reason);
};
class PianoKeyboardWidget : public QWidget {   // objectName "pianoKeyboard"
    void setRowMapping(int topPitch, int rowHeight);
    void followViewport(const roll::Viewport& vp);
    int pitchAtY(int y) const; int yOfPitch(int pitch) const;
    int focusedPitch() const; void setFocusedPitch(int pitch);
    static QString keyName(int pitch);           // "C4 (60)"
};
}
```

MainWindow: `KeyAuditioner* keyAuditioner()`, `PianoKeyboardWidget* pianoKeyboard()`.
Core: `edit::setTrackProgram` returns the error `edit.locked` for a locked track.
