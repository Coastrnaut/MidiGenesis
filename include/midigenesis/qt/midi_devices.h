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
#include <optional>

#include "midigenesis/core/result.h"
#include "midigenesis/midi/live.h"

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

signals:
    void messageReceived(const mg::midi::live::ShortMessage& message);
    void stateChanged();

private:
    void closePort();
    void setState(State s, const QString& reason);
    void onPortMessage(quint64 generation, std::uint32_t packed, std::int64_t timeMs);
    void onPortClosed(quint64 generation, const QString& reason);
    std::unique_ptr<MidiInputPort> port_;
    State state_ = State::Off;
    QString name_, reason_;
    qint64 count_ = 0;
    std::optional<midi::live::ShortMessage> last_;
    quint64 generation_ = 0;
    QTimer presence_;
    QElapsedTimer opened_;
};

}  // namespace mg::qt

Q_DECLARE_METATYPE(mg::midi::live::ShortMessage)
