// MG-521 MIDI input devices: WinMM port, mock port and the input service. See midigenesis/qt/midi_devices.h.
#include "midigenesis/qt/midi_devices.h"

#include <QHash>
#include <QMetaObject>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <mmeapi.h>
#endif

namespace mg::qt {

QStringList disambiguateDeviceNames(const QStringList& raw) {
    QHash<QString, int> seen;
    QStringList out;
    out.reserve(raw.size());
    for (const QString& n : raw) {
        const int k = ++seen[n];
        out << (k == 1 ? n : QStringLiteral("%1 (%2)").arg(n).arg(k));
    }
    return out;
}

// ---------------------------------------------------------------------------------------------------------- WinMM

#ifdef _WIN32
namespace {
class WinMmInputPort final : public MidiInputPort {
public:
    ~WinMmInputPort() override { close(); }
    QString apiName() const override { return QStringLiteral("WinMM"); }
    QStringList deviceNames() override {
        QStringList names;
        const UINT n = midiInGetNumDevs();
        for (UINT i = 0; i < n; ++i) {
            MIDIINCAPSW caps{};
            if (midiInGetDevCapsW(i, &caps, sizeof(caps)) == MMSYSERR_NOERROR)
                names << QString::fromWCharArray(caps.szPname);
            else
                names << QStringLiteral("MIDI input %1").arg(i + 1);
        }
        return names;
    }
    Status open(int index, MessageFn onMessage, ClosedFn onClosed) override {
        close();
        onMessage_ = std::move(onMessage);
        onClosed_ = std::move(onClosed);
        closing_ = false;
        HMIDIIN h = nullptr;
        // S600: CALLBACK_FUNCTION; the callback only copies the message and calls the posting functors.
        const MMRESULT r = midiInOpen(&h, static_cast<UINT>(index), reinterpret_cast<DWORD_PTR>(&WinMmInputPort::proc),
                                      reinterpret_cast<DWORD_PTR>(this), CALLBACK_FUNCTION);
        if (r != MMSYSERR_NOERROR) {
            onMessage_ = nullptr;
            onClosed_ = nullptr;
            if (r == MMSYSERR_ALLOCATED) return Status::fail("midi.device_busy", "the MIDI input device is in use by another program");
            if (r == MMSYSERR_BADDEVICEID || r == MMSYSERR_NODRIVER)
                return Status::fail("midi.device_missing", "the MIDI input device is not connected");
            return Status::fail("midi.open_failed", "the MIDI input device could not be opened (WinMM error " + std::to_string(r) + ")");
        }
        if (midiInStart(h) != MMSYSERR_NOERROR) {
            closing_ = true;
            midiInClose(h);
            onMessage_ = nullptr;
            onClosed_ = nullptr;
            return Status::fail("midi.open_failed", "the MIDI input device could not be started");
        }
        h_ = h;
        return okStatus();
    }
    void close() override {
        if (!h_) return;
        closing_ = true;  // MIM_CLOSE caused by this call is not a loss
        midiInStop(h_);
        midiInReset(h_);
        midiInClose(h_);  // returns after the driver's last callback
        h_ = nullptr;
        onMessage_ = nullptr;
        onClosed_ = nullptr;
    }
    bool isOpen() const override { return h_ != nullptr; }

private:
    static void CALLBACK proc(HMIDIIN, UINT msg, DWORD_PTR instance, DWORD_PTR p1, DWORD_PTR p2) {
        auto* self = reinterpret_cast<WinMmInputPort*>(instance);
        if (!self) return;
        if (msg == MIM_DATA) {
            // S601: p1 = packed message (status in the low byte), p2 = ms since midiInStart.
            if (self->onMessage_) self->onMessage_(static_cast<std::uint32_t>(p1), static_cast<std::int64_t>(p2));
        } else if (msg == MIM_CLOSE) {
            if (!self->closing_ && self->onClosed_) self->onClosed_(QStringLiteral("disconnected"));
        }
        // MIM_ERROR / MIM_LONGDATA / MIM_LONGERROR: invalid or system-exclusive input is ignored (FR-005).
    }
    HMIDIIN h_ = nullptr;
    std::atomic<bool> closing_{false};
    MessageFn onMessage_;
    ClosedFn onClosed_;
};
}  // namespace

std::unique_ptr<MidiInputPort> makeWinMmInputPort() { return std::make_unique<WinMmInputPort>(); }
#else
namespace {
class NoInputPort final : public MidiInputPort {
public:
    QString apiName() const override { return QStringLiteral("none"); }
    QStringList deviceNames() override { return {}; }
    Status open(int, MessageFn, ClosedFn) override { return Status::fail("midi.device_missing", "no native MIDI input on this platform"); }
    void close() override {}
    bool isOpen() const override { return false; }
};
}  // namespace
std::unique_ptr<MidiInputPort> makeWinMmInputPort() { return std::make_unique<NoInputPort>(); }
#endif

// ----------------------------------------------------------------------------------------------------------- mock

QStringList MockMidiInputPort::deviceNames() {
    std::lock_guard<std::mutex> lock(mu_);
    ++enumerations_;
    return devices_;
}

Status MockMidiInputPort::open(int index, MessageFn onMessage, ClosedFn onClosed) {
    std::lock_guard<std::mutex> lock(mu_);
    if (index < 0 || index >= devices_.size()) return Status::fail("midi.device_missing", "the MIDI input device is not connected");
    if (!busy_.isEmpty() && devices_[index] == busy_) return Status::fail("midi.device_busy", "the MIDI input device is in use by another program");
    onMessage_ = std::move(onMessage);
    onClosed_ = std::move(onClosed);
    open_ = true;
    openedIndex_ = index;
    ++opens_;
    return okStatus();
}

void MockMidiInputPort::close() {
    std::lock_guard<std::mutex> lock(mu_);
    open_ = false;
    onMessage_ = nullptr;
    onClosed_ = nullptr;
}

bool MockMidiInputPort::isOpen() const {
    std::lock_guard<std::mutex> lock(mu_);
    return open_;
}

void MockMidiInputPort::setDevices(const QStringList& names) {
    std::lock_guard<std::mutex> lock(mu_);
    devices_ = names;
}

void MockMidiInputPort::inject(std::uint32_t packed, std::int64_t timeMs) {
    MessageFn fn;
    {
        std::lock_guard<std::mutex> lock(mu_);
        if (!open_) return;
        fn = onMessage_;
    }
    if (fn) fn(packed, timeMs);
}

void MockMidiInputPort::unplug() {
    ClosedFn fn;
    {
        std::lock_guard<std::mutex> lock(mu_);
        if (!open_) return;
        if (openedIndex_ >= 0 && openedIndex_ < devices_.size()) devices_.removeAt(openedIndex_);
        open_ = false;
        fn = onClosed_;
        onMessage_ = nullptr;
        onClosed_ = nullptr;
    }
    if (fn) fn(QStringLiteral("disconnected"));
}

// -------------------------------------------------------------------------------------------------------- service

MidiInputService::MidiInputService(std::unique_ptr<MidiInputPort> port, QObject* parent) : QObject(parent), port_(std::move(port)) {
    qRegisterMetaType<mg::midi::live::ShortMessage>();
    presence_.setInterval(kPresenceIntervalMs);
    connect(&presence_, &QTimer::timeout, this, &MidiInputService::checkPresence);
}

MidiInputService::~MidiInputService() { closePort(); }

void MidiInputService::setPort(std::unique_ptr<MidiInputPort> port) {
    turnOff();
    port_ = std::move(port);
}

QStringList MidiInputService::devices() { return port_ ? disambiguateDeviceNames(port_->deviceNames()) : QStringList{}; }

void MidiInputService::closePort() {
    ++generation_;  // anything still queued from the old device is dropped
    presence_.stop();
    if (port_) port_->close();
}

void MidiInputService::setState(State s, const QString& reason) {
    state_ = s;
    reason_ = reason;
    emit stateChanged();
}

Status MidiInputService::choose(const QString& name) {
    if (name.isEmpty()) {
        turnOff();
        return okStatus();
    }
    closePort();
    count_ = 0;
    last_.reset();
    name_ = name;
    if (!port_) {
        setState(State::Failed, QStringLiteral("midi.no_port"));
        return Status::fail("midi.no_port", "no MIDI input interface is available");
    }
    const int index = devices().indexOf(name);
    if (index < 0) {
        setState(State::Failed, QStringLiteral("midi.device_missing"));
        return Status::fail("midi.device_missing", "the MIDI input device '" + name.toStdString() + "' is not connected");
    }
    const quint64 gen = generation_;
    // Driver threads only post; the service handles everything on its own thread (generation-checked).
    auto st = port_->open(
        index,
        [this, gen](std::uint32_t packed, std::int64_t timeMs) {
            QMetaObject::invokeMethod(this, [this, gen, packed, timeMs] { onPortMessage(gen, packed, timeMs); }, Qt::QueuedConnection);
        },
        [this, gen](const QString& reason) {
            QMetaObject::invokeMethod(this, [this, gen, reason] { onPortClosed(gen, reason); }, Qt::QueuedConnection);
        });
    if (!st) {
        setState(State::Failed, QString::fromStdString(st.error().code));
        return st;
    }
    opened_.start();  // midiInStart has just run: same zero as the driver timestamps
    presence_.start();
    setState(State::Connected, QString());
    return okStatus();
}

void MidiInputService::turnOff() {
    closePort();
    name_.clear();
    count_ = 0;
    last_.reset();
    setState(State::Off, QString());
}

void MidiInputService::checkPresence() {
    if (state_ != State::Connected) return;
    if (devices().contains(name_)) return;
    closePort();
    setState(State::Lost, QStringLiteral("disconnected"));
}

void MidiInputService::onPortMessage(quint64 generation, std::uint32_t packed, std::int64_t timeMs) {
    if (generation != generation_ || state_ != State::Connected) return;
    auto m = midi::live::decodeShort(packed, timeMs);
    if (!m) return;  // system or malformed messages are ignored
    ++count_;
    last_ = *m;
    emit messageReceived(*m);
}

void MidiInputService::onPortClosed(quint64 generation, const QString& reason) {
    if (generation != generation_ || state_ != State::Connected) return;
    closePort();
    setState(State::Lost, reason.isEmpty() ? QStringLiteral("disconnected") : reason);
}

QString MidiInputService::statusText() const {
    switch (state_) {
        case State::Off: return tr("MIDI input: off");
        case State::Connected: return tr("MIDI input: %1 (connected)").arg(name_);
        case State::Lost: return tr("MIDI input: %1 disconnected").arg(name_);
        case State::Failed:
            if (reason_ == "midi.device_busy") return tr("MIDI input: %1 is in use by another program").arg(name_);
            if (reason_ == "midi.device_missing") return tr("MIDI input: %1 is not connected").arg(name_);
            if (reason_ == "midi.no_port") return tr("MIDI input: no MIDI interface is available");
            return tr("MIDI input: %1 could not be opened (%2)").arg(name_, reason_);
    }
    return {};
}

}  // namespace mg::qt
