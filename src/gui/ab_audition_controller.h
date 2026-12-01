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
#include <QObject>
#include <QString>
#include <cstdint>
#include <functional>
#include <optional>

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
    bool loaded() const { return pair_.has_value(); }
    Status setOutput(Output o);  // ExternalMidi requires a connected device (midi.no_output)
    Output output() const { return output_; }
    Status play();
    void pause();
    void stop();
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
    qt::TransportService* transport_;
    qt::MidiOutputService* midi_;
    const exporter::SynthBackend* backend_ = nullptr;
    std::optional<exporter::AbPair> pair_;
    exporter::AbSide active_ = exporter::AbSide::A;
    Output output_ = Output::InApp;
    bool stale_ = false;
    double externalFrom_ = 0.0;      // seconds where external playback started
    std::int64_t externalStartMs_ = 0;
    bool externalPlaying_ = false;
    std::function<std::int64_t()> clock_;
    std::int64_t now() const;
    std::optional<transport::LoopRegion> loop_;
    QString lastSwitch_;
    int switches_ = 0;
};

}  // namespace mg::gui
