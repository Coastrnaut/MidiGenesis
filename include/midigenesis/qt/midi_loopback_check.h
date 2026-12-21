#pragma once
// MG-2554 Check MIDI loopback (Qt driver). Pairs the chosen output (MG-523) and input (MG-521), sends test notes on a
// timer through MidiOutputService::sendNow, collects what the input delivers on one monotonic clock, waits a settle time,
// ends with the output's safe reset and reports through midi::loopback. It opens no device and touches no song.
#include <QElapsedTimer>
#include <QObject>
#include <QTimer>
#include <functional>
#include <vector>

#include "midigenesis/core/result.h"
#include "midigenesis/midi/live.h"
#include "midigenesis/midi/loopback_check.h"

namespace mg::qt {
class MidiInputService;
class MidiOutputService;

class MidiLoopbackCheck : public QObject {
    Q_OBJECT
public:
    MidiLoopbackCheck(MidiInputService* input, MidiOutputService* output, QObject* parent = nullptr);
    // True while a recording take is active: the check refuses then (the test notes would be recorded).
    void setRecordingActive(std::function<bool()> fn) { recording_ = std::move(fn); }
    // Errors (nothing sent): midi.no_output, midi.no_input, midi.output_busy, midi.recording, midi.check_running,
    // midi.bad_count.
    Status start(int count = midi::loopback::kDefaultNotes);
    bool running() const { return running_; }
    const midi::loopback::Report& lastReport() const { return report_; }
    // Test hooks: the clock (ms) and the spacing/settle times.
    void setClock(std::function<std::int64_t()> clock) { clock_ = std::move(clock); }
    void setTiming(int spacingMs, int settleMs) { spacingMs_ = spacingMs; settleMs_ = settleMs; }
signals:
    void finished(const mg::midi::loopback::Report& report);
private:
    std::int64_t now() const;
    void sendNext();
    void onMessage(const midi::live::ShortMessage& m);
    void onDeviceState();
    void finish(bool stopped, const QString& reason);
    MidiInputService* input_;
    MidiOutputService* output_;
    std::function<bool()> recording_;
    std::function<std::int64_t()> clock_;
    QElapsedTimer mono_;
    QTimer sendTimer_, settleTimer_;
    int spacingMs_ = midi::loopback::kSpacingMs, settleMs_ = midi::loopback::kSettleMs;
    int count_ = 0, next_ = 0;
    bool running_ = false;
    std::vector<midi::loopback::Probe> probes_;
    std::vector<midi::loopback::Arrival> arrivals_;
    midi::loopback::Report report_;
};
}  // namespace mg::qt
