#pragma once
// MG-500 A/B playback through the studio's single transport (MG-512). Both sides are candidate auditions of the one
// TransportService (owner candidate_audition, labels "A" and "B"), prepared by exporter::prepareAbPair so instrument,
// volume, pan, mute/solo and the preview mix are identical and only the notes differ. A switch is made at a transport
// boundary: the playing side is stopped (the player holds no audio of it any more), the other side is loaded (from the
// render cache when exactly that material was rendered before), sought to the same musical position (same tick) and
// started only if it was playing. With an external MIDI output chosen, the same switch stops the device with the safe
// reset (note-offs and all-notes-off) before the other side starts, and the in-app transport is stopped first (one sound
// source). When the song or the candidate changes, invalidate() marks both sides stale: play is refused until the pair
// is loaded again, so stale audio is never heard. Nothing here writes the song or the candidate.
// MG-1073 (R8F20-AC03, UI part): a start bar for the pair (MG-1072 aligned plan: both sides start at that bar's first
// beat through their own tempo maps); a switch releases the sounding notes of the outgoing side (the transport stop or
// the external safe reset) and never lands before the target's origin; stop() releases every note, sends the external
// safe reset (note-offs, then all-notes-off on all 16 channels, so on every channel of the pair) even when idle, and
// returns to the start bar; cancel() also unloads the pair and releases the transport (play/switch then refused with
// ab.not_loaded, "nothing loaded").
#include <QObject>
#include <QString>
#include <cstdint>
#include <functional>
#include <optional>
#include <vector>

#include "midigenesis/core/loop_region.h"
#include "midigenesis/export/ab_audition.h"
#include "midigenesis/export/audio.h"

namespace mg::exporter {
class SynthBackend;
}

namespace mg::qt {
class MidiOutputService;
class TransportService;
}  // namespace mg::qt

namespace mg::gui {

class AbAuditionController : public QObject {
    Q_OBJECT
public:
    enum class Output { InApp, ExternalMidi };
    explicit AbAuditionController(qt::TransportService* transport, qt::MidiOutputService* midi = nullptr, QObject* parent = nullptr);

    // Prepares both sides and loads A (paused at 0). Errors: transport.* / render errors of the load.
    Status load(const Composition& original, const Composition& candidate, const exporter::PreviewMix& mix, const QString& idA,
                const QString& idB, const exporter::SynthBackend* backend = nullptr);
    // MG-3794: run at the start of every load. Two controllers on the one transport use the same owner and side names, so
    // the host cancels the other one here: only one of them ever holds a pair.
    void setBeforeLoad(std::function<void()> run) { beforeLoad_ = std::move(run); }
    bool loaded() const { return pair_.has_value(); }
    Status setOutput(Output o);  // ExternalMidi requires a connected device (midi.no_output)
    Output output() const { return output_; }
    Status play();
    void pause();
    // MG-1073: releases every sounding note (planAlignedStop), external safe reset, position = the start bar's origin.
    void stop();
    // MG-1073: stop(), then unload the pair and release the transport; play()/switchTo() -> ab.not_loaded until load().
    void cancel();
    // MG-1073: errors ab.not_loaded, ab.stale, ab.align.bar (the previous start bar is kept). Stops playback and puts
    // the active side at the bar's first beat.
    Status setStartBar(int bar);
    int startBar() const { return startBar_; }
    int lastReleaseCount() const { return lastReleaseCount_; }  // releases of the last switch or stop
    const std::vector<int>& lastAllNotesOff() const { return lastAllNotesOff_; }  // channels of the last stop
    QString lastOutputError() const { return outputError_; }  // external output error of the last stop ("" = none)
    // "playing" | "paused" | "stopped" | "cleared" (after cancel) | "not loaded" (before any load).
    QString stateWord() const;
    // Words for the two sides in describe() (defaults "original" and "candidate"); kept across loads.
    void setSideLabels(const QString& a, const QString& b);
    QString sideLabel(exporter::AbSide side) const { return side == exporter::AbSide::A ? labelA_ : labelB_; }
    // MG-1381: what a switch keeps (the same bar and beat, or the same elapsed time). Only this call changes it: load,
    // stop, cancel, the start bar and switches leave it as set. It touches no playback and applies from the next switch.
    void setAlignment(exporter::AbAlignment alignment);
    exporter::AbAlignment alignment() const { return alignment_; }
    // Switch at the transport boundary; keeps the musical position and the play state. Errors: ab.not_loaded,
    // ab.stale, transport/render errors.
    Status switchTo(exporter::AbSide side);
    Status toggle() { return switchTo(active_ == exporter::AbSide::A ? exporter::AbSide::B : exporter::AbSide::A); }
    exporter::AbSide active() const { return active_; }
    void invalidate();  // the source changed: stop, mark stale; play/switch refused until load()
    bool stale() const { return stale_; }
    const exporter::AbPair* pair() const { return pair_ ? &*pair_ : nullptr; }
    const Composition& activeSong() const;
    double position() const;  // seconds of the active side
    bool playing() const;
    QString describe() const;    // e.g. "A/B: B playing at bar 5 beat 1; A = original, B = candidate"
    QString lastSwitch() const { return lastSwitch_; }
    int switches() const { return switches_; }
    // MG-501: loop the selected bars with lead-in/out on the active side (transport loop on the window, play position
    // at its start). The loop stays on the same ticks across A/B switches; the material is not reloaded or re-rendered
    // and nothing else changes. Errors: ab.not_loaded, ab.stale, ab.loop_external (the external MIDI path has no loop),
    // transport.loop_bars, transport.loop_context (the previous loop is kept on any error).
    Status setLoopRegion(int fromBar, int toBar, int leadInBars = 1, int leadOutBars = 1);
    void clearLoop();
    const std::optional<transport::LoopRegion>& loopRegion() const { return loop_; }
    // External output position clock in milliseconds (tests share the mock MIDI port's clock); default monotonic.
    void setClock(std::function<std::int64_t()> clock) { clock_ = std::move(clock); }

signals:
    void stateChanged();

private:
    Status loadSide(exporter::AbSide side);
    void halt();  // stops both outputs without the MG-1073 release bookkeeping (load, setOutput, invalidate)
    double origin() const;
    std::vector<const Composition*> sides() const;
    static int indexOf(exporter::AbSide s) { return s == exporter::AbSide::A ? 0 : 1; }
    qt::TransportService* transport_;
    qt::MidiOutputService* midi_;
    const exporter::SynthBackend* backend_ = nullptr;
    std::optional<exporter::AbPair> pair_;
    exporter::AbSide active_ = exporter::AbSide::A;
    exporter::AbAlignment alignment_ = exporter::AbAlignment::BarBeat;
    Output output_ = Output::InApp;
    bool stale_ = false;
    double externalFrom_ = 0.0;      // seconds where external playback started
    std::int64_t externalStartMs_ = 0;
    bool externalPlaying_ = false;
    std::function<std::int64_t()> clock_;
    std::function<void()> beforeLoad_;  // MG-3794
    std::int64_t now() const;
    std::optional<transport::LoopRegion> loop_;
    QString lastSwitch_;
    int switches_ = 0;
    // MG-1073 aligned state.
    int startBar_ = 1;
    std::optional<exporter::AlignedAudition> plan_;
    bool stopped_ = true;   // at the origin, not paused mid-way
    bool cleared_ = false;  // cancel() unloaded the pair
    int lastReleaseCount_ = 0;
    std::vector<int> lastAllNotesOff_;
    QString outputError_;
    QString labelA_ = QStringLiteral("original"), labelB_ = QStringLiteral("candidate");
};

}  // namespace mg::gui
