// Layered piano roll keyboard (MG-416): labels, key layout aligned with the roll viewport, and the single-voice
// audition state machine with guaranteed note-off. Qt-free.
#include "midigenesis/pianoroll/keyboard.h"

#include <algorithm>

namespace mg::roll {

namespace {
constexpr const char* kNames[12] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
bool inRange(int pitch) { return pitch >= 0 && pitch <= kMaxPitch; }
}  // namespace

int middleCOctave(MiddleC mc) {
    switch (mc) {
        case MiddleC::C3: return 3;
        case MiddleC::C5: return 5;
        case MiddleC::C4: break;
    }
    return 4;
}

bool isBlackKey(int pitch) {
    if (!inRange(pitch)) return false;
    const int pc = pitch % 12;
    return pc == 1 || pc == 3 || pc == 6 || pc == 8 || pc == 10;
}

std::string keyLabel(int pitch, MiddleC mc) {
    if (!inRange(pitch)) return {};
    // MIDI 60 is in octave index 5 (60 / 12); its label octave is middleCOctave(mc).
    return std::string(kNames[pitch % 12]) + std::to_string(pitch / 12 + middleCOctave(mc) - 5);
}

std::string keyDescription(int pitch, MiddleC mc) {
    if (!inRange(pitch)) return {};
    return "Piano key " + keyLabel(pitch, mc) + " (" + std::to_string(pitch) + "), " +
           (isBlackKey(pitch) ? "black key" : "white key");
}

LabelPolicy labelPolicy(int rowHeight) {
    if (rowHeight < kKeyLabelMinRow) return LabelPolicy::None;
    if (rowHeight < kKeyLabelAllRow) return LabelPolicy::COnly;
    return LabelPolicy::All;
}

KeyboardLayout keyboardLayout(const Viewport& vp, MiddleC mc) {
    KeyboardLayout l;
    l.middleC = mc;
    l.policy = labelPolicy(vp.rowHeight);
    if (vp.rowHeight <= 0 || vp.height <= 0) return l;
    // Visible rows only: pitches whose row [y, y + rowHeight) intersects [0, height).
    const int top = std::min(kMaxPitch, vp.pitchAtY(0));
    const int bottom = std::max(0, vp.pitchAtY(std::int64_t(vp.height) - 1));
    for (int p = top; p >= bottom; --p) {
        KeyRow k;
        k.pitch = p;
        k.black = isBlackKey(p);
        k.octaveStart = p % 12 == 0;
        k.y = vp.yOfPitch(p);
        k.h = vp.rowHeight;
        if (k.y + k.h <= 0 || k.y >= vp.height) continue;
        k.labelled = l.policy == LabelPolicy::All || (l.policy == LabelPolicy::COnly && k.octaveStart);
        if (k.labelled) k.label = keyLabel(p, mc);
        l.keys.push_back(std::move(k));
    }
    return l;
}

int keyAtY(const Viewport& vp, std::int64_t y) {
    if (vp.rowHeight <= 0) return -1;
    const int p = vp.pitchAtY(y);
    return inRange(p) ? p : -1;
}

KeyAudition::~KeyAudition() { stop(); }

void KeyAudition::stop() {
    if (sounding_ >= 0 && out_) out_->noteOff(sounding_);
    sounding_ = -1;
}

void KeyAudition::setOutput(AuditionOutput* out) {
    stop();
    out_ = out;
}

Status KeyAudition::press(int pitch) {
    if (!out_) return Status::fail("pianoroll.audition_unavailable", "no audition output is connected");
    if (!inRange(pitch)) return Status::fail("pianoroll.pitch_out_of_range", "pitch " + std::to_string(pitch) + " is outside 0..127");
    stop();
    out_->noteOn(pitch, kVelocity);
    sounding_ = pitch;
    return okStatus();
}

void KeyAudition::moveTo(int pitch) {
    if (sounding_ < 0 || pitch == sounding_) return;
    stop();
    if (inRange(pitch) && out_) {
        out_->noteOn(pitch, kVelocity);
        sounding_ = pitch;
    }
}

void KeyAudition::release() { stop(); }
void KeyAudition::cancel() { stop(); }

}  // namespace mg::roll
