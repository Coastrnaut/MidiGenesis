// MG-2072 (AC-4) drum feel. See include/midigenesis/generators/drum_feel.h. Pure C++20, no Qt, no network.
#include "midigenesis/generators/drum_feel.h"

#include <algorithm>
#include <cmath>
#include <map>
#include <string>

#include "midigenesis/core/random.h"

namespace mg::gen {

namespace {

// Convention, not measured: set by hand from common teaching for a pop or rock kit. Percent of the largest shift.
struct VoiceFeel {
    double lean;            // later (+) or earlier (-) than the grid
    double spread;          // how far the seed may move it from there
    double velocitySpread;  // in MIDI velocity
};
VoiceFeel feelOf(DrumVoice v) {
    switch (v) {
        case DrumVoice::Kick: return {0, 30, 5};
        case DrumVoice::Snare: return {25, 25, 6};
        case DrumVoice::HiHat: return {-10, 40, 10};
        case DrumVoice::Cymbal: return {0, 35, 8};
        case DrumVoice::Tom: return {10, 35, 7};
        case DrumVoice::Other: break;
    }
    return {0, 40, 8};
}

struct PlaceFeel {
    double share;     // of the shift; the first beat of a bar is the steadiest
    double velocity;  // added
};
PlaceFeel feelOf(BarPlace p) {
    switch (p) {
        case BarPlace::FirstBeat: return {0.25, 4};
        case BarPlace::Beat: return {0.6, 1};
        case BarPlace::HalfBeat: return {1.0, -3};
        case BarPlace::Between: break;
    }
    return {1.0, -6};
}

}  // namespace

const char* drumVoiceName(DrumVoice v) {
    switch (v) {
        case DrumVoice::Kick: return "kick";
        case DrumVoice::Snare: return "snare";
        case DrumVoice::HiHat: return "hi-hat";
        case DrumVoice::Cymbal: return "cymbal";
        case DrumVoice::Tom: return "tom";
        case DrumVoice::Other: break;
    }
    return "other";
}

DrumVoice drumVoiceOf(int pitch, bool generalMidi) {
    if (!generalMidi) return DrumVoice::Other;
    switch (pitch) {
        case 35: case 36: return DrumVoice::Kick;
        case 37: case 38: case 39: case 40: return DrumVoice::Snare;
        case 42: case 44: case 46: return DrumVoice::HiHat;
        case 49: case 51: case 52: case 53: case 55: case 57: case 59: return DrumVoice::Cymbal;
        case 41: case 43: case 45: case 47: case 48: case 50: return DrumVoice::Tom;
        default: return DrumVoice::Other;
    }
}

BarPlace barPlaceOf(Tick start, const TimeMap& timeMap) {
    const BarPosition at = timeMap.tickToBar(start);
    const Tick beat = timeMap.ticksPerBeat(at.bar);
    if (at.tickInBar == 0) return BarPlace::FirstBeat;
    if (beat > 0 && at.tickInBar % beat == 0) return BarPlace::Beat;
    if (beat > 1 && at.tickInBar % (beat / 2) == 0) return BarPlace::HalfBeat;
    return BarPlace::Between;
}

Tick drumFeelMaxShift(const TimeMap& timeMap) { return timeMap.ppq() / 20; }

std::vector<Note> applyDrumFeel(std::vector<Note> notes, const TimeMap& timeMap, bool generalMidi, int percent, std::uint64_t seed) {
    percent = std::clamp(percent, 0, 100);
    if (percent == 0) return notes;
    const double amount = percent / 100.0;
    const double largest = static_cast<double>(drumFeelMaxShift(timeMap));
    const RandomStream root(seed);
    const std::vector<Note> before = notes;

    for (Note& n : notes) {
        if (n.locked) continue;
        const BarPosition at = timeMap.tickToBar(n.start);
        const DrumVoice voice = drumVoiceOf(n.pitch, generalMidi);
        const VoiceFeel drum = feelOf(voice);
        const PlaceFeel place = feelOf(barPlaceOf(n.start, timeMap));
        // Drawn by name, so one more drum or bar never changes the others; the same in every bar, so it is a feel and no jitter.
        RandomStream draw = root.substream(std::string("drum-feel/") + drumVoiceName(voice) + "/" + std::to_string(at.tickInBar));
        const double first = draw.uniform(-1.0, 1.0);
        const double second = draw.uniform(-1.0, 1.0);
        const Tick shift = std::llround((drum.lean + first * drum.spread) / 100.0 * place.share * largest * amount);
        const Tick barStart = n.start - at.tickInBar;
        const Tick barEnd = barStart + timeMap.ticksPerBar(at.bar);
        const Tick oldEnd = n.end();
        n.start = std::clamp<Tick>(n.start + shift, barStart, barEnd - 1);
        // A hit never rings beyond the end it had when that was later than its bar, or beyond its bar.
        n.duration = std::max<Tick>(1, std::min(n.end(), std::max(barEnd, oldEnd)) - n.start);
        n.velocity = std::clamp(n.velocity + static_cast<int>(std::lround((second * drum.velocitySpread + place.velocity) * amount)), 1, 127);
    }

    // Two hits of the same drum that did not touch before must not touch now. Only near neighbours can.
    const auto touch = [](const Note& a, const Note& b) { return a.start < b.end() && b.start < a.end(); };
    const auto putBack = [&](std::size_t i) {
        notes[i].start = before[i].start;
        notes[i].duration = before[i].duration;
    };
    std::map<int, std::vector<std::size_t>> byPitch;
    for (std::size_t i = 0; i < notes.size(); ++i) byPitch[notes[i].pitch].push_back(i);
    for (auto& [pitch, hits] : byPitch) {
        std::stable_sort(hits.begin(), hits.end(), [&](std::size_t a, std::size_t b) { return before[a].start < before[b].start; });
        // First the hits that must go back to their old place (next to a locked hit, or out of order). A hit that went back can be in
        // the way of another one that moved, so this is repeated until nothing goes back. Then the hits that are too long are shortened.
        bool shorten = false;
        while (true) {
            bool wentBack = false;
            for (std::size_t i = 0; i < hits.size(); ++i)
                for (std::size_t k = i + 1; k < hits.size(); ++k) {
                    const std::size_t a = hits[i], b = hits[k];
                    if (before[b].start >= before[a].end() + 2 * static_cast<Tick>(largest)) break;
                    if (touch(before[a], before[b]) || !touch(notes[a], notes[b])) continue;
                    const bool goBack = notes[a].locked || notes[b].locked || notes[a].start >= notes[b].start;
                    if (goBack && !shorten) {
                        putBack(a);
                        putBack(b);
                        wentBack = true;
                    } else if (!goBack && shorten) {
                        notes[a].duration = notes[b].start - notes[a].start;
                    }
                }
            if (shorten) break;
            shorten = !wentBack;
        }
    }
    return notes;
}

}  // namespace mg::gen
