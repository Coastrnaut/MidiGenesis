// MG-521 MIDI input devices: WinMM port, mock port and the input service. See midigenesis/qt/midi_devices.h.
#include "midigenesis/qt/midi_devices.h"

#include <QHash>
#include <algorithm>
#include <cmath>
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
    if (name != name_) latency_.clear();  // MG-1434: the measurement belongs to one device name
    name_ = name;
    reconnects_ = 0;
    auto st = openChosen();
    if (!st) {
        setState(State::Failed, QString::fromStdString(st.error().code));
        return st;
    }
    setState(State::Connected, QString());
    return okStatus();
}

Status MidiInputService::openChosen() {
    if (!port_) return Status::fail("midi.no_port", "no MIDI input interface is available");
    const int index = devices().indexOf(name_);
    if (index < 0) return Status::fail("midi.device_missing", "the MIDI input device '" + name_.toStdString() + "' is not connected");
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
    if (!st) return st;
    opened_.start();  // midiInStart has just run: same zero as the driver timestamps
    presence_.start();
    return okStatus();
}

void MidiInputService::becomeLost(const QString& reason) {
    closePort();
    setState(State::Lost, reason);
    if (reconnect_) presence_.start();  // MG-1434: keep looking for the same name
}

void MidiInputService::setReconnectSameName(bool on) {
    reconnect_ = on;
    if (state_ != State::Lost) return;
    if (on) presence_.start();
    else presence_.stop();
}

void MidiInputService::turnOff() {
    closePort();
    name_.clear();
    latency_.clear();
    reconnects_ = 0;
    count_ = 0;
    last_.reset();
    setState(State::Off, QString());
}

void MidiInputService::checkPresence() {
    if (state_ == State::Lost && reconnect_ && !name_.isEmpty()) {
        // MG-1434: only the very name the musician chose ("Keys A (2)" is another device); a failure stays Lost and
        // the next check tries again.
        if (!devices().contains(name_)) return;
        auto st = openChosen();
        if (!st) {
            reason_ = QString::fromStdString(st.error().code);
            presence_.start();
            return;
        }
        ++reconnects_;
        setState(State::Connected, QStringLiteral("reconnected"));
        return;
    }
    if (state_ != State::Connected) return;
    if (devices().contains(name_)) return;
    becomeLost(QStringLiteral("disconnected"));
}

void MidiInputService::onPortMessage(quint64 generation, std::uint32_t packed, std::int64_t timeMs) {
    if (generation != generation_ || state_ != State::Connected) return;
    auto m = midi::live::decodeShort(packed, timeMs);
    if (!m) return;  // system or malformed messages are ignored
    ++count_;
    last_ = *m;
    // MG-1434: delay from the driver timestamp to handling here, in the driver's time base.
    const std::int64_t now = clock_ ? clock_() : (opened_.isValid() ? opened_.elapsed() : timeMs);
    latency_.push_back(static_cast<int>(std::clamp<std::int64_t>(now - timeMs, 0, 60000)));
    while (latency_.size() > static_cast<size_t>(kLatencySamples)) latency_.pop_front();
    emit messageReceived(*m);
}

void MidiInputService::onPortClosed(quint64 generation, const QString& reason) {
    if (generation != generation_ || state_ != State::Connected) return;
    becomeLost(reason.isEmpty() ? QStringLiteral("disconnected") : reason);
}

std::optional<int> MidiInputService::inputLatencyMs() const {
    if (latency_.empty()) return std::nullopt;
    std::vector<int> v(latency_.begin(), latency_.end());
    const size_t mid = (v.size() - 1) / 2;  // lower median
    std::nth_element(v.begin(), v.begin() + static_cast<std::ptrdiff_t>(mid), v.end());
    return v[mid];
}

QString MidiInputService::latencyText() const {
    const auto ms = inputLatencyMs();
    return ms ? tr("input latency %1 ms, measured").arg(*ms) : tr("input latency not measured yet");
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

// ------------------------------------------------------------------------------------------------ MG-523 output

#ifdef _WIN32
namespace {
class WinMmOutputPort final : public MidiOutputPort {
public:
    ~WinMmOutputPort() override { close(); }
    QString apiName() const override { return QStringLiteral("WinMM"); }
    QStringList deviceNames() override {
        QStringList names;
        const UINT n = midiOutGetNumDevs();
        for (UINT i = 0; i < n; ++i) {
            MIDIOUTCAPSW caps{};
            if (midiOutGetDevCapsW(i, &caps, sizeof(caps)) == MMSYSERR_NOERROR)
                names << QString::fromWCharArray(caps.szPname);
            else
                names << QStringLiteral("MIDI output %1").arg(i + 1);
        }
        return names;
    }
    Status open(int index) override {
        close();
        HMIDIOUT h = nullptr;
        const MMRESULT r = midiOutOpen(&h, static_cast<UINT>(index), 0, 0, CALLBACK_NULL);
        if (r == MMSYSERR_ALLOCATED) return Status::fail("midi.device_busy", "the MIDI output device is in use by another program");
        if (r == MMSYSERR_BADDEVICEID || r == MMSYSERR_NODRIVER) return Status::fail("midi.device_missing", "the MIDI output device is not connected");
        if (r != MMSYSERR_NOERROR) return Status::fail("midi.open_failed", "the MIDI output device could not be opened (WinMM error " + std::to_string(r) + ")");
        h_ = h;
        return okStatus();
    }
    Status send(std::uint32_t packed) override {
        if (!h_) return Status::fail("midi.device_lost", "the MIDI output device is not open");
        const MMRESULT r = midiOutShortMsg(h_, packed);  // S603: may return only after the message was sent
        if (r == MMSYSERR_NOERROR) return okStatus();
        if (r == MMSYSERR_INVALHANDLE || r == MMSYSERR_NODRIVER) return Status::fail("midi.device_lost", "the MIDI output device was disconnected");
        return Status::fail("midi.send_failed", "the MIDI output device did not accept a message (WinMM error " + std::to_string(r) + ")");
    }
    void reset() override {
        if (h_) midiOutReset(h_);  // S604: note-off for every note on every channel, sustain off
    }
    void close() override {
        if (!h_) return;
        midiOutReset(h_);
        midiOutClose(h_);
        h_ = nullptr;
    }
    bool isOpen() const override { return h_ != nullptr; }

private:
    HMIDIOUT h_ = nullptr;
};
}  // namespace
std::unique_ptr<MidiOutputPort> makeWinMmOutputPort() { return std::make_unique<WinMmOutputPort>(); }
#else
namespace {
class NoOutputPort final : public MidiOutputPort {
public:
    QString apiName() const override { return QStringLiteral("none"); }
    QStringList deviceNames() override { return {}; }
    Status open(int) override { return Status::fail("midi.device_missing", "no native MIDI output on this platform"); }
    Status send(std::uint32_t) override { return Status::fail("midi.device_lost", "no native MIDI output"); }
    void reset() override {}
    void close() override {}
    bool isOpen() const override { return false; }
};
}  // namespace
std::unique_ptr<MidiOutputPort> makeWinMmOutputPort() { return std::make_unique<NoOutputPort>(); }
#endif

Status MockMidiOutputPort::open(int index) {
    if (index < 0 || index >= devices_.size()) return Status::fail("midi.device_missing", "the MIDI output device is not connected");
    open_ = true;
    lost_ = false;
    ++log_->opens;
    return okStatus();
}

Status MockMidiOutputPort::send(std::uint32_t packed) {
    ++log_->attempts;
    if (!open_ || lost_) return Status::fail("midi.device_lost", "the MIDI output device was disconnected");
    log_->sent.push_back({packed, clock_ ? clock_() : 0});
    if (onSend_) onSend_(packed);  // MG-2554
    return okStatus();
}

MidiOutputService::MidiOutputService(std::unique_ptr<MidiOutputPort> port, QObject* parent) : QObject(parent), port_(std::move(port)) {
    mono_.start();
    timer_.setTimerType(Qt::PreciseTimer);
    timer_.setInterval(kTimerIntervalMs);
    connect(&timer_, &QTimer::timeout, this, &MidiOutputService::pump);
}

MidiOutputService::~MidiOutputService() {
    if (state_ == State::Connected) stop();
    if (port_) port_->close();
}

std::int64_t MidiOutputService::now() const { return clock_ ? clock_() : mono_.elapsed(); }

QStringList MidiOutputService::devices() { return port_ ? disambiguateDeviceNames(port_->deviceNames()) : QStringList{}; }

void MidiOutputService::setState(State s, const QString& reason) {
    state_ = s;
    reason_ = reason;
    emit stateChanged();
}

Status MidiOutputService::choose(const QString& name) {
    if (name.isEmpty()) {
        turnOff();
        return okStatus();
    }
    if (state_ == State::Connected) stop();
    if (port_) port_->close();
    name_ = name;
    if (!port_) {
        setState(State::Failed, QStringLiteral("midi.no_port"));
        return Status::fail("midi.no_port", "no MIDI output interface is available");
    }
    const int index = devices().indexOf(name);
    if (index < 0) {
        setState(State::Failed, QStringLiteral("midi.device_missing"));
        return Status::fail("midi.device_missing", "the MIDI output device '" + name.toStdString() + "' is not connected");
    }
    auto st = port_->open(index);
    if (!st) {
        setState(State::Failed, QString::fromStdString(st.error().code));
        return st;
    }
    setState(State::Connected, QString());
    return okStatus();
}

void MidiOutputService::turnOff() {
    if (state_ == State::Connected) stop();
    if (port_) port_->close();
    name_.clear();
    setState(State::Off, QString());
}

Status MidiOutputService::play(const Composition& c, double fromSeconds) {
    if (state_ != State::Connected) return Status::fail("midi.no_output", "choose a MIDI output device first (Transport > MIDI devices)");
    if (playing_) stop();
    auto schedule = midi::output::scheduleComposition(c, fromSeconds);
    const bool hasNote = std::any_of(schedule.begin(), schedule.end(), [](const midi::output::TimedMessage& m) { return (m.packed & 0xF0u) == 0x90u; });
    if (!hasNote) return Status::fail("midi.empty", "nothing to play: no unmuted track has notes");
    schedule_ = std::move(schedule);
    next_ = 0;
    sounding_.clear();
    looping_ = false;
    startMs_ = now();
    playing_ = true;
    emit playingChanged(true);
    pump();  // time-zero messages (program changes, first notes) go out immediately
    if (playing_) timer_.start();
    return okStatus();
}

Status MidiOutputService::sendNow(std::uint32_t packed) {  // MG-2554
    if (state_ != State::Connected || !port_) return Status::fail("midi.no_output", "no MIDI output is connected");
    if (playing_) return Status::fail("midi.output_busy", "the output is playing; stop it first");
    if (!sendOrLose(packed)) return Status::fail("midi.device_lost", "the MIDI output device was disconnected");
    track(packed);
    return okStatus();
}

bool MidiOutputService::sendOrLose(std::uint32_t packed) {
    auto st = port_->send(packed);
    if (st) return true;
    lose(QString::fromStdString(st.error().code) == "midi.device_lost" ? QStringLiteral("disconnected") : QString::fromStdString(st.error().code));
    return false;
}

void MidiOutputService::lose(const QString& reason) {
    timer_.stop();
    const bool was = playing_;
    playing_ = false;
    looping_ = false;
    queuedPass_.reset();
    schedule_.clear();
    next_ = 0;
    sounding_.clear();  // the device is gone: nothing can be sent to it any more
    if (port_) port_->close();
    setState(State::Lost, reason);
    if (was) emit playingChanged(false);
}

void MidiOutputService::track(std::uint32_t m) {
    const int status = static_cast<int>(m & 0xF0u), ch = static_cast<int>(m & 0x0Fu), pitch = static_cast<int>((m >> 8) & 0x7Fu);
    const int vel = static_cast<int>((m >> 16) & 0x7Fu);
    if (status == 0x90 && vel > 0) {
        sounding_.emplace_back(ch, pitch);
    } else if (status == 0x80 || (status == 0x90 && vel == 0)) {
        auto it = std::find(sounding_.begin(), sounding_.end(), std::make_pair(ch, pitch));
        if (it != sounding_.end()) sounding_.erase(it);
    }
}

namespace {
bool passHasNote(const std::vector<midi::output::TimedMessage>& pass) {
    return std::any_of(pass.begin(), pass.end(), [](const midi::output::TimedMessage& m) { return (m.packed & 0xF0u) == 0x90u; });
}
}  // namespace

Status MidiOutputService::playLoop(const Composition& c, double loopStart, double loopEnd) {
    if (state_ != State::Connected) return Status::fail("midi.no_output", "choose a MIDI output device first (Transport > MIDI devices)");
    if (!(loopEnd - loopStart >= 0.001)) return Status::fail("midi.bad_loop", "the loop must end at least 1 ms after it starts");
    auto pass = midi::output::scheduleLoopPass(c, loopStart, loopEnd);
    if (!passHasNote(pass)) return Status::fail("midi.empty", "nothing to play: no note of an unmuted track starts in the loop");
    if (playing_) stop();
    schedule_ = std::move(pass);
    next_ = 0;
    sounding_.clear();
    queuedPass_.reset();
    looping_ = true;
    loopStart_ = loopStart;
    loopEnd_ = loopEnd;
    passes_ = 1;
    startMs_ = passStartMs_ = now();
    playing_ = true;
    emit playingChanged(true);
    pump();
    if (playing_) timer_.start();
    return okStatus();
}

Status MidiOutputService::queueLoopChange(const Composition& c) {
    if (!looping()) return Status::fail("midi.not_looping", "a change can be queued only while a loop plays");
    auto pass = midi::output::scheduleLoopPass(c, loopStart_, loopEnd_);
    if (!passHasNote(pass)) return Status::fail("midi.empty", "the changed version has no note in the loop");
    queuedPass_ = std::move(pass);
    return okStatus();
}

void MidiOutputService::pump() {
    if (!playing_) return;
    const auto lengthMs = [this] { return (loopEnd_ - loopStart_) * 1000.0; };
    for (;;) {
        const std::int64_t elapsed = now() - startMs_;
        while (next_ < schedule_.size() && schedule_[next_].seconds * 1000.0 <= static_cast<double>(elapsed)) {
            const std::uint32_t m = schedule_[next_++].packed;
            if (!sendOrLose(m)) return;
            track(m);
        }
        if (next_ < schedule_.size()) return;
        if (!looping_) { stop(); return; }  // end of song: the safe reset as on every other stop path
        // MG-1425 wrap: pass k+1 starts exactly one loop length after pass k (no drift); release anything still sounding.
        const double nextStart = static_cast<double>(passStartMs_) + lengthMs() * passes_;
        if (static_cast<double>(now()) < nextStart) return;
        const auto held = sounding_;
        for (const auto& [ch, pitch] : held) {
            const std::uint32_t off = midi::live::packShort(0x80 | (ch & 0x0F), pitch & 0x7F, 0);
            if (!sendOrLose(off)) return;
            track(off);
        }
        if (queuedPass_) {
            schedule_ = std::move(*queuedPass_);
            queuedPass_.reset();
        }
        next_ = 0;
        startMs_ = static_cast<std::int64_t>(std::llround(nextStart));
        ++passes_;
    }
}

void MidiOutputService::stop() {
    timer_.stop();
    const bool was = playing_;
    playing_ = false;
    looping_ = false;
    queuedPass_.reset();
    schedule_.clear();
    next_ = 0;
    if (state_ == State::Connected) {
        // Safe reset (S151, S604): struck notes first, then every channel's controllers, then the native reset.
        for (std::uint32_t m : midi::output::safeResetMessages(sounding_))
            if (!sendOrLose(m)) break;
        if (state_ == State::Connected) port_->reset();
    }
    sounding_.clear();
    if (was) emit playingChanged(false);
}

QString MidiOutputService::statusText() const {
    switch (state_) {
        case State::Off: return tr("MIDI output: off");
        case State::Connected: return playing_ ? tr("MIDI output: %1 (playing)").arg(name_) : tr("MIDI output: %1 (connected)").arg(name_);
        case State::Lost: return tr("MIDI output: %1 disconnected").arg(name_);
        case State::Failed:
            if (reason_ == "midi.device_busy") return tr("MIDI output: %1 is in use by another program").arg(name_);
            if (reason_ == "midi.device_missing") return tr("MIDI output: %1 is not connected").arg(name_);
            return tr("MIDI output: %1 could not be opened (%2)").arg(name_, reason_);
    }
    return {};
}

}  // namespace mg::qt
