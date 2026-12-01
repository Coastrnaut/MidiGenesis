// Layered-roll key audition through the shared transport (MG-421 follow-up connecting MG-416 to MG-520).
#include "roll_audition_bridge.h"

namespace mg::gui {

void TransportAuditionOutput::noteOn(int pitch, int velocity) {
    lastError_.clear();
    if (!auditioner_) {
        lastError_ = QStringLiteral("No key auditioner is connected.");
        return;
    }
    QString error;
    if (!auditioner_->press(pitch, &error, velocity)) lastError_ = error.isEmpty() ? QStringLiteral("Audition did not start.") : error;
}

void TransportAuditionOutput::noteOff(int pitch) {
    // Only the note this output started: a note-off for another pitch (already replaced) changes nothing.
    if (auditioner_ && auditioner_->active() && auditioner_->pitch() == pitch) auditioner_->release();
}

}  // namespace mg::gui
