# Contract: Playback accessibility (MG-525)

## TransportStatusLabel (`src/gui/transport_status.h`)

```cpp
class TransportStatusLabel : public QLabel {
    TransportStatusLabel(qt::TransportService*, StudioDocument*, std::function<StableId()> activeTrack, QWidget* parent);
    void refresh();                       // recompute; announce per the throttle rule
    void announceNow();                   // one announcement (Announce position)
    int announcements() const;
    void setClock(std::function<qint64()> ms);   // test hook (default: monotonic clock)
    static constexpr int kRefreshMs = 250, kMinAnnounceIntervalMs = 1000;
};
```

## MainWindow

- `transportStatus()` returns the status label.
- `returnToStart()` moves the song to bar 1.
- `stepBar(int delta)` returns a `Status`. It fails with `transport.empty` when there is nothing to play.
- `announcePosition()` makes the label announce its text once.

The Transport menu gets four new actions:

| Action | Menu entry | Key |
|---|---|---|
| `actionReturnToStart` | Return to s&tart | Ctrl+Home |
| `actionPreviousBar` | Pre&vious bar | `[` |
| `actionNextBar` | N&ext bar | `]` |
| `actionAnnouncePosition` | Announce p&osition | Ctrl+Shift+Space |
