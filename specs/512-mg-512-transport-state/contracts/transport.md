# Contract: transport (MG-512)

## Core (`midigenesis/core/transport.h`, namespace `mg::transport`)

```cpp
enum class TransportOwner { None, Song, InstrumentPreview, CandidateAudition };
enum class PlayState { Stopped, Playing, Paused };
const char* ownerName(TransportOwner); const char* playStateName(PlayState);
struct TransportSnapshot { TransportOwner owner; std::string label, contentKey; double duration, position; PlayState state;
                           double loopStart, loopEnd; bool stale; };
struct TransportEvent { enum class Kind { Claimed, Preempted, Played, Paused, Stopped, Sought, Invalidated, Released, Ended };
                        Kind kind; TransportOwner owner; double position; };
class TransportState {
public:
  Status claim(TransportOwner, std::string label, std::string contentKey, double durationSeconds); // transport.bad_owner, transport.empty
  bool isCurrent(TransportOwner, std::string_view contentKey) const;
  Status play();                 // transport.nothing_loaded, transport.stale
  void pause(); void stop(); void seek(double seconds); void setLoop(double a, double b);
  void sync(double playerPosition, bool playerPlaying);
  void invalidate(TransportOwner); void invalidateAll(); void release(TransportOwner);
  const TransportSnapshot& snapshot() const; const std::vector<TransportEvent>& events() const;
};
```

## Qt service (`midigenesis/qt/transport.h`, namespace `mg::qt`)

```cpp
class TransportService : public QObject {
  explicit TransportService(bool useDevice = false, QObject* parent = nullptr);
  PreviewPlayer* player();
  Status claimAndLoad(transport::TransportOwner, const QString& label, const QString& key, const Composition&,
                      const audio::RenderOptions& = {}, const exporter::SynthBackend* = nullptr);
  Status play(); void pause(); void stop(); void seek(double); void setLoop(double, double);
  void invalidate(transport::TransportOwner); void invalidateAll(); void release(transport::TransportOwner);
  transport::TransportSnapshot snapshot();   // synced with the player first
  bool isOwner(transport::TransportOwner) const;
signals:
  void preempted(int previousOwner); void ownerChanged(int owner); void stateChanged();
};
```

Error codes are stable strings and are shown in the status bar. Nothing here touches the document.
