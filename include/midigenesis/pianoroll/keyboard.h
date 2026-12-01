#pragma once
// Layered piano roll: piano keyboard (MG-416). Qt-free, part of mg_core.
// One key per MIDI pitch 0..127, aligned with the roll's pitch rows (Viewport::yOfPitch and rowHeight; the keyboard
// owns no scroll state), white/black by pitch class, labels with a selectable middle-C convention, and the audition
// seam: KeyAudition is a single-voice state machine that guarantees a matching note-off on release, slide, cancel
// (Escape, focus loss, hide), leaving the key range, output change and destruction. The real instrument path is
// MG-520 (Piano key audition); until then the GUI connects any AuditionOutput (tests use RecordingAudition).
#include <cstdint>
#include <string>
#include <vector>

#include "midigenesis/core/result.h"
#include "midigenesis/pianoroll/viewport.h"

namespace mg::roll {

// Octave label of MIDI 60 (middle C). C4 = scientific pitch notation (default); C3 and C5 are used by other products.
enum class MiddleC : std::uint8_t { C3, C4, C5 };
int middleCOctave(MiddleC mc);                                 // 3, 4, 5
bool isBlackKey(int pitch);                                    // pitch class 1, 3, 6, 8, 10
std::string keyLabel(int pitch, MiddleC mc = MiddleC::C4);     // sharps: "C4", "C#4"; "" outside 0..127
std::string keyDescription(int pitch, MiddleC mc = MiddleC::C4);  // "Piano key C4 (60), white key"; "" outside

// Row-height label thresholds (pixels).
inline constexpr int kKeyLabelMinRow = 7;    // below: no labels
inline constexpr int kKeyLabelAllRow = 12;   // from here: every key labelled; between: C keys only
enum class LabelPolicy : std::uint8_t { None, COnly, All };
LabelPolicy labelPolicy(int rowHeight);

struct KeyRow {
    int pitch = 0;
    bool black = false;
    bool octaveStart = false;   // pitch class 0 (boundary drawn below the C, between B and C)
    std::int64_t y = 0;         // viewport-relative top = Viewport::yOfPitch(pitch)
    std::int64_t h = 0;         // = rowHeight
    bool labelled = false;
    std::string label;          // empty when not labelled
    bool operator==(const KeyRow&) const = default;
};

struct KeyboardLayout {
    std::vector<KeyRow> keys;   // visible keys only (rows intersecting 0..height), top to bottom (pitch descending)
    LabelPolicy policy = LabelPolicy::None;
    MiddleC middleC = MiddleC::C4;
};

KeyboardLayout keyboardLayout(const Viewport& vp, MiddleC mc = MiddleC::C4);
int keyAtY(const Viewport& vp, std::int64_t y);  // pitch of the row at viewport y, -1 outside 0..127

// Audition seam.
class AuditionOutput {
public:
    virtual ~AuditionOutput() = default;
    virtual void noteOn(int pitch, int velocity) = 0;
    virtual void noteOff(int pitch) = 0;
};

struct AuditionEvent {
    enum class Kind : std::uint8_t { On, Off };
    Kind kind = Kind::On;
    int pitch = 0;
    int velocity = 0;  // On only
    bool operator==(const AuditionEvent&) const = default;
};

// Records every call (tests and diagnostics); produces no sound.
class RecordingAudition : public AuditionOutput {
public:
    void noteOn(int pitch, int velocity) override { events_.push_back({AuditionEvent::Kind::On, pitch, velocity}); }
    void noteOff(int pitch) override { events_.push_back({AuditionEvent::Kind::Off, pitch, 0}); }
    const std::vector<AuditionEvent>& events() const { return events_; }
    void clear() { events_.clear(); }

private:
    std::vector<AuditionEvent> events_;
};

class KeyAudition {
public:
    static constexpr int kVelocity = 100;
    KeyAudition() = default;
    KeyAudition(const KeyAudition&) = delete;
    KeyAudition& operator=(const KeyAudition&) = delete;
    ~KeyAudition();  // stops a sounding note

    void setOutput(AuditionOutput* out);  // stops a sounding note on the old output first
    AuditionOutput* output() const { return out_; }
    bool available() const { return out_ != nullptr; }
    // Starts audition of `pitch`; a sounding note is stopped first (never two notes). Errors (nothing sent):
    // pianoroll.audition_unavailable (no output), pianoroll.pitch_out_of_range.
    Status press(int pitch);
    // While sounding: another valid pitch -> off(old) then on(new); out of range (-1 etc.) -> off; same pitch -> nothing.
    void moveTo(int pitch);
    void release();  // off when sounding
    void cancel();   // off when sounding (Escape, focus loss, hide, leaving the strip)
    int sounding() const { return sounding_; }  // -1 when silent

private:
    AuditionOutput* out_ = nullptr;
    int sounding_ = -1;
    void stop();
};

}  // namespace mg::roll
