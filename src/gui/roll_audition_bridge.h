#pragma once
// Layered-roll key audition through the shared transport (MG-421 follow-up connecting MG-416 to MG-520).
// TransportAuditionOutput is the mg::roll::AuditionOutput the MG-416 layered-roll PianoKeyboardWidget plays through:
// noteOn forwards to the MG-520 KeyAuditioner (active track's instrument, shared TransportService as the
// instrument-preview owner, label "key audition", bounded note length); noteOff of the sounding pitch releases it.
// The keyboard's KeyAudition state machine keeps its guarantees (release, slide, Escape, focus loss, hide, leaving the
// strip and destruction all send noteOff); the KeyAuditioner keeps its own stop paths (another transport owner,
// application deactivation, destruction). Nothing here edits the song. Logical transport in tests: no device claims.
#include <QPointer>
#include <QString>
#include <functional>

#include "key_audition.h"
#include "midigenesis/pianoroll/keyboard.h"

namespace mg::gui {

class TransportAuditionOutput : public mg::roll::AuditionOutput {
public:
    // MG-4489: `track`, when given, names the track each note sounds with (the layered roll's active track); without it
    // the auditioner's own question answers, as before.
    explicit TransportAuditionOutput(KeyAuditioner* auditioner, std::function<StableId()> track = {})
        : auditioner_(auditioner), track_(std::move(track)) {}
    void noteOn(int pitch, int velocity) override;
    void noteOff(int pitch) override;
    KeyAuditioner* auditioner() const { return auditioner_; }
    QString lastError() const { return lastError_; }  // why the last noteOn could not start (empty when it did)

private:
    QPointer<KeyAuditioner> auditioner_;  // a destroyed auditioner turns the output into a silent no-op
    QString lastError_;
    std::function<StableId()> track_;
};

}  // namespace mg::gui
