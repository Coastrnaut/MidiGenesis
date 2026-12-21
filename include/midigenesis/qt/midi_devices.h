#pragma once
// MG-521 MIDI input devices (Qt service layer; the composition core never sees the platform API).
// MidiInputPort abstracts one native input API: the WinMM port (midiIn*, S600/S601; the Windows MIDI Services SDK is
// not installed, S602) or MockMidiInputPort in tests. MidiInputService (GUI thread) opens a device only on an explicit
// choice, hops every driver callback onto its own thread, drops stale messages after close/loss by generation, detects
// loss (driver close notice or a 2 s presence poll by name) and never opens another device on its own. Received
// messages are counted and published; nothing here touches a song.
#include <QElapsedTimer>
#include <QObject>
#include <QString>
#include <QStringList>
#include <QTimer>
#include <atomic>
#include <cstdint>
#include <functional>
#include <memory>
#include <mutex>
#include <deque>
#include <optional>

#include "midigenesis/core/result.h"
#include "midigenesis/midi/live.h"
#include "midigenesis/midi/output_schedule.h"

namespace mg::qt {

// Duplicate names get " (2)", " (3)", ... in the order the API reports them.
QStringList disambiguateDeviceNames(const QStringList& raw);

class MidiInputPort {
public:
    using MessageFn = std::function<void(std::uint32_t packed, std::int64_t timeMs)>;  // may run on any thread
    using ClosedFn = std::function<void(const QString& reason)>;                         // may run on any thread
    virtual ~MidiInputPort() = default;
    virtual QString apiName() const = 0;
    virtual QStringList deviceNames() = 0;  // raw names, index order
    // Errors: midi.device_busy, midi.device_missing (index out of range), midi.open_failed.
    virtual Status open(int index, MessageFn onMessage, ClosedFn onClosed) = 0;
    virtual void close() = 0;  // idempotent; no callback runs after it returns
    virtual bool isOpen() const = 0;
};

// Native WinMM input port. Enumerates nothing until deviceNames() is called.
std::unique_ptr<MidiInputPort> makeWinMmInputPort();

// Test double (MOCK evidence only): a settable device list, a busy device, injected messages and a simulated unplug.
class MockMidiInputPort : public MidiInputPort {
public:
    QString apiName() const override { return QStringLiteral("mock"); }
    QStringList deviceNames() override;
    Status open(int index, MessageFn onMessage, ClosedFn onClosed) override;
    void close() override;
    bool isOpen() const override;
    void setDevices(const QStringList& names);
    void setBusy(const QString& name) { busy_ = name; }
    // Delivers a packed message as the driver would (any thread); ignored when closed.
    void inject(std::uint32_t packed, std::int64_t timeMs);
    // The open device disappears: it leaves the list and the driver reports an unrequested close.
    void unplug();
    int openCount() const { return opens_; }
    int enumerations() const { return enumerations_; }
    int openedIndex() const { return openedIndex_; }

private:
    mutable std::mutex mu_;
    QStringList devices_;
    QString busy_;
    MessageFn onMessage_;
    ClosedFn onClosed_;
    bool open_ = false;
    int opens_ = 0, enumerations_ = 0, openedIndex_ = -1;
};

class MidiInputService : public QObject {
    Q_OBJECT
public:
    enum class State { Off, Connected, Lost, Failed };
    explicit MidiInputService(std::unique_ptr<MidiInputPort> port, QObject* parent = nullptr);
    ~MidiInputService() override;
    void setPort(std::unique_ptr<MidiInputPort> port);  // closes the current device first
    MidiInputPort* port() { return port_.get(); }
    QStringList devices();  // disambiguated names; enumerates on demand
    // Opens the named device ("" = None, closes). Errors: midi.no_port, midi.device_missing, midi.device_busy,
    // midi.open_failed; the state becomes Failed (Off for None).
    Status choose(const QString& name);
    void turnOff();
    // Closes and reports Lost when the chosen device is no longer listed (the 2 s timer calls this while connected).
    void checkPresence();
    State state() const { return state_; }
    QString deviceName() const { return name_; }
    QString reason() const { return reason_; }
    QString statusText() const;
    qint64 messageCount() const { return count_; }
    std::optional<midi::live::ShortMessage> lastMessage() const { return last_; }
    // MG-522: the input clock, ms since the current device was opened (the zero of the driver timestamps, S601);
    // 0 when no device is open.
    std::int64_t clockMs() const { return state_ == State::Connected && opened_.isValid() ? opened_.elapsed() : 0; }
    int presenceIntervalMs() const { return presence_.interval(); }
    bool presenceCheckActive() const { return presence_.isActive(); }
    static constexpr int kPresenceIntervalMs = 2000;
    // MG-1434: same-name reconnect (off by default, so MG-521's explicit-choice rule holds). While on and the chosen
    // device is Lost, the presence check keeps running and reopens exactly the chosen (disambiguated) name when it is
    // listed again, never another device; reason() is then "reconnected". MidiRecorder turns it on while a track is armed.
    void setReconnectSameName(bool on);
    bool reconnectSameName() const { return reconnect_; }
    int reconnects() const { return reconnects_; }
    // MG-1434: measured input latency, the median (whole ms, lower median) of the last kLatencySamples delays between a
    // message's driver timestamp and the moment the service handles it (negative delays count as 0). Kept across
    // reconnects of the same name; cleared when another device or none is chosen.
    std::optional<int> inputLatencyMs() const;
    int latencySamples() const { return static_cast<int>(latency_.size()); }
    QString latencyText() const;
    // Test hook: the handling clock in the driver's time base (default: ms since the device was opened).
    void setClock(std::function<std::int64_t()> clock) { clock_ = std::move(clock); }
    static constexpr int kLatencySamples = 32;

signals:
    void messageReceived(const mg::midi::live::ShortMessage& message);
    void stateChanged();

private:
    void closePort();
    void setState(State s, const QString& reason);
    void onPortMessage(quint64 generation, std::uint32_t packed, std::int64_t timeMs);
    void onPortClosed(quint64 generation, const QString& reason);
    Status openChosen();  // opens name_ (no state change on failure)
    void becomeLost(const QString& reason);
    std::unique_ptr<MidiInputPort> port_;
    State state_ = State::Off;
    bool reconnect_ = false;
    int reconnects_ = 0;
    std::deque<int> latency_;
    std::function<std::int64_t()> clock_;
    QString name_, reason_;
    qint64 count_ = 0;
    std::optional<midi::live::ShortMessage> last_;
    quint64 generation_ = 0;
    QTimer presence_;
    QElapsedTimer opened_;
};


// ------------------------------------------------------------------------------------------------ MG-523 output
// MidiOutputPort abstracts one native output API: WinMM midiOut* (S603, S604) or MockMidiOutputPort (MOCK timing
// evidence). MidiOutputService opens a device only on an explicit choice, plays a composition by sending its
// scheduled short messages at their due time from a monotonic clock (a 2 ms timer on the GUI thread), tracks the notes
// it has struck, and always ends with the safe reset (explicit note-offs for sounding notes, then sustain off, All
// Sound Off, Reset All Controllers and All Notes Off on all 16 channels, then the native reset). A failed send is a
// device loss: playback stops and nothing else is opened.
class MidiOutputPort {
public:
    virtual ~MidiOutputPort() = default;
    virtual QString apiName() const = 0;
    virtual QStringList deviceNames() = 0;
    // Errors: midi.device_busy, midi.device_missing, midi.open_failed.
    virtual Status open(int index) = 0;
    // Errors: midi.device_lost (the device disappeared), midi.send_failed.
    virtual Status send(std::uint32_t packed) = 0;
    virtual void reset() = 0;  // native all-notes-off (midiOutReset); no-op for the mock
    virtual void close() = 0;
    virtual bool isOpen() const = 0;
};

std::unique_ptr<MidiOutputPort> makeWinMmOutputPort();

// Test double (MOCK evidence only): records every sent message with the time of the service clock.
class MockMidiOutputPort : public MidiOutputPort {
public:
    struct Sent {
        std::uint32_t packed = 0;
        std::int64_t atMs = 0;
    };
    // What the mock observed; shared so a test can read it after the studio (and this port) are destroyed.
    struct Log {
        std::vector<Sent> sent;
        int resets = 0, opens = 0, closes = 0, attempts = 0;
    };
    QString apiName() const override { return QStringLiteral("mock"); }
    QStringList deviceNames() override { return devices_; }
    Status open(int index) override;
    Status send(std::uint32_t packed) override;
    void reset() override { ++log_->resets; }
    void close() override {
        if (open_) ++log_->closes;
        open_ = false;
    }
    bool isOpen() const override { return open_; }
    void setDevices(const QStringList& names) { devices_ = names; }
    void setClock(std::function<std::int64_t()> clock) { clock_ = std::move(clock); }
    void unplug() { lost_ = true; }  // the next send fails as a lost device
    std::shared_ptr<Log> log() const { return log_; }
    // MG-2554: called after every successful send (tests wire it to a mock input to build a loopback).
    void setOnSend(std::function<void(std::uint32_t)> fn) { onSend_ = std::move(fn); }

private:
    std::function<void(std::uint32_t)> onSend_;
    QStringList devices_;
    std::function<std::int64_t()> clock_;
    std::shared_ptr<Log> log_ = std::make_shared<Log>();
    bool open_ = false, lost_ = false;
};

class MidiOutputService : public QObject {
    Q_OBJECT
public:
    enum class State { Off, Connected, Lost, Failed };
    explicit MidiOutputService(std::unique_ptr<MidiOutputPort> port, QObject* parent = nullptr);
    ~MidiOutputService() override;  // safe reset, then close
    MidiOutputPort* port() { return port_.get(); }
    QStringList devices();
    Status choose(const QString& name);  // "" = None
    void turnOff();
    State state() const { return state_; }
    QString deviceName() const { return name_; }
    QString reason() const { return reason_; }
    QString statusText() const;
    // Plays `c` from `fromSeconds` (mute/solo respected). Errors: midi.no_output (not connected), midi.empty.
    Status play(const Composition& c, double fromSeconds = 0.0);
    // MG-1425: plays the region [loopStart, loopEnd) of `c` (seconds) as passes back to back (midi::output::scheduleLoopPass):
    // pass k starts k loop lengths after the first on the service clock; nothing at or after the loop end is struck; at
    // each wrap every still-sounding note gets a note-off before the next pass, and a change queued by queueLoopChange is
    // used from that pass on. Errors: midi.no_output, midi.bad_loop (shorter than 1 ms), midi.empty (no note starts in it).
    Status playLoop(const Composition& c, double loopStart, double loopEnd);
    // Errors: midi.not_looping, midi.empty (the changed version has no note in the region). A newer queue replaces an older one.
    Status queueLoopChange(const Composition& c);
    bool looping() const { return playing_ && looping_; }
    int loopPasses() const { return passes_; }
    // MG-2554: sends one message now, outside any playback (the loopback check). Struck notes are tracked, so stop()'s
    // safe reset ends them. Errors: midi.no_output (not connected), midi.output_busy (playing), midi.device_lost.
    Status sendNow(std::uint32_t packed);
    // Stops playback and sends the safe reset (also when idle: the panic command).
    void stop();
    void panic() { stop(); }
    bool playing() const { return playing_; }
    std::size_t soundingNotes() const { return sounding_.size(); }
    // Test hooks (MOCK timing): replace the monotonic clock and send everything due now.
    void setClock(std::function<std::int64_t()> clock) { clock_ = std::move(clock); }
    void pump();
    std::size_t pendingMessages() const { return schedule_.size() - next_; }
    static constexpr int kTimerIntervalMs = 2;

signals:
    void stateChanged();
    void playingChanged(bool playing);

private:
    bool sendOrLose(std::uint32_t packed);
    void setState(State s, const QString& reason);
    void lose(const QString& reason);
    std::int64_t now() const;
    std::unique_ptr<MidiOutputPort> port_;
    State state_ = State::Off;
    QString name_, reason_;
    std::vector<midi::output::TimedMessage> schedule_;
    std::size_t next_ = 0;
    std::int64_t startMs_ = 0;
    bool playing_ = false;
    std::vector<std::pair<int, int>> sounding_;
    bool looping_ = false;  // MG-1425
    double loopStart_ = 0.0, loopEnd_ = 0.0;
    std::int64_t passStartMs_ = 0;
    int passes_ = 0;
    std::optional<std::vector<midi::output::TimedMessage>> queuedPass_;
    void track(std::uint32_t m);
    std::function<std::int64_t()> clock_;
    QElapsedTimer mono_;
    QTimer timer_;
};

}  // namespace mg::qt

Q_DECLARE_METATYPE(mg::midi::live::ShortMessage)
