// MG-2554 Check MIDI loopback (Qt driver).
#include "midigenesis/qt/midi_loopback_check.h"

#include "midigenesis/qt/midi_devices.h"

namespace mg::qt {

namespace lb = midi::loopback;

MidiLoopbackCheck::MidiLoopbackCheck(MidiInputService* input, MidiOutputService* output, QObject* parent)
    : QObject(parent), input_(input), output_(output) {
    mono_.start();
    sendTimer_.setTimerType(Qt::PreciseTimer);
    connect(&sendTimer_, &QTimer::timeout, this, &MidiLoopbackCheck::sendNext);
    settleTimer_.setSingleShot(true);
    connect(&settleTimer_, &QTimer::timeout, this, [this] { finish(false, {}); });
    if (input_) {
        connect(input_, &MidiInputService::messageReceived, this, &MidiLoopbackCheck::onMessage);
        connect(input_, &MidiInputService::stateChanged, this, &MidiLoopbackCheck::onDeviceState);
    }
    if (output_) connect(output_, &MidiOutputService::stateChanged, this, &MidiLoopbackCheck::onDeviceState);
}

std::int64_t MidiLoopbackCheck::now() const { return clock_ ? clock_() : mono_.elapsed(); }

Status MidiLoopbackCheck::start(int count) {
    if (running_) return Status::fail("midi.check_running", "a loopback check is already running");
    if (count < 1 || count > lb::kMaxNotes) return Status::fail("midi.bad_count", "1..256 test notes");
    if (!output_ || output_->state() != MidiOutputService::State::Connected) return Status::fail("midi.no_output", "no MIDI output is connected");
    if (!input_ || input_->state() != MidiInputService::State::Connected) return Status::fail("midi.no_input", "no MIDI input is connected");
    if (output_->playing()) return Status::fail("midi.output_busy", "the output is playing; stop it first");
    if (recording_ && recording_()) return Status::fail("midi.recording", "a recording is running; stop it first");
    count_ = count;
    next_ = 0;
    probes_.clear();
    arrivals_.clear();
    running_ = true;
    sendNext();  // the first note goes at once, the rest every spacingMs_
    if (running_ && next_ < count_) sendTimer_.start(spacingMs_);
    return okStatus();
}

void MidiLoopbackCheck::sendNext() {
    if (!running_) return;
    if (next_ > 0) (void)output_->sendNow(lb::probeNoteOff(next_ - 1));  // end the previous test note
    if (!running_) return;
    if (next_ >= count_) {
        sendTimer_.stop();
        settleTimer_.start(settleMs_);
        return;
    }
    const std::int64_t at = now();
    auto st = output_->sendNow(lb::probeNoteOn(next_));
    if (!running_) return;  // a loss finished the check
    if (!st) { finish(true, QString::fromStdString(st.error().message)); return; }
    probes_.push_back({next_, lb::probeNoteOn(next_), at});
    ++next_;
}

void MidiLoopbackCheck::onMessage(const midi::live::ShortMessage& m) {
    if (!running_) return;
    const std::uint32_t status = (0x80u + 0x10u * static_cast<std::uint32_t>(m.kind)) | static_cast<std::uint32_t>(m.channel & 0x0F);
    arrivals_.push_back({status | (static_cast<std::uint32_t>(m.data1) << 8) | (static_cast<std::uint32_t>(m.data2) << 16), now()});
}

void MidiLoopbackCheck::onDeviceState() {
    if (!running_) return;
    if (output_->state() != MidiOutputService::State::Connected) finish(true, QStringLiteral("the output was lost"));
    else if (input_->state() != MidiInputService::State::Connected) finish(true, QStringLiteral("the input was lost"));
}

void MidiLoopbackCheck::finish(bool stopped, const QString& reason) {
    if (!running_) return;
    running_ = false;
    sendTimer_.stop();
    settleTimer_.stop();
    if (output_ && output_->state() == MidiOutputService::State::Connected) output_->stop();  // safe reset
    report_ = lb::matchLoopback(probes_, arrivals_, output_ ? output_->deviceName().toStdString() : std::string(),
                                input_ ? input_->deviceName().toStdString() : std::string(), stopped, reason.toStdString());
    report_.sent = count_;  // notes never sent after a loss count as lost
    report_.lost = report_.sent - report_.received;
    emit finished(report_);
}

}  // namespace mg::qt
