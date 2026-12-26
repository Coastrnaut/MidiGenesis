#pragma once
// MG-2582: steering of a selective regeneration by three named musical choices: density, register and contour. The engine
// writes the fresh notes as before; applySteering then reshapes them against the notes they replace. Deterministic, no
// randomness. Contract: specs/2582-mg-2582-extends-mg-594-contextual-ai-actions/contracts/steering-and-session.md.
// Part of mg_core: no Qt, no network.
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"

namespace mg::edit {

enum class SteerDensity { Free, Sparser, Same, Denser };
enum class SteerRegister { Free, Lower, Same, Higher };
enum class SteerContour { Free, Same, Rising, Falling, Arch };
const char* steerDensityName(SteerDensity d);    // free | sparser | same | denser
const char* steerRegisterName(SteerRegister r);  // free | lower | same | higher
const char* steerContourName(SteerContour c);    // free | same | rising | falling | arch

struct Steering {
    SteerDensity density = SteerDensity::Free;
    SteerRegister reg = SteerRegister::Free;
    SteerContour contour = SteerContour::Free;
    // MG-3111: an asked range of note starts per bar of the region; 0..0 = no range, otherwise 1 <= low <= high <= 32. It
    // replaces the density choice (density stays free).
    int perBarLow = 0, perBarHigh = 0;
    bool hasRange() const { return perBarHigh > 0; }
    bool any() const { return *this != Steering{}; }  // false: the engine's notes stay as they are
    std::string text() const;                         // "denser, same contour"; "" without a choice
    bool operator==(const Steering&) const = default;
};
Json steeringToJson(const Steering& s);            // {"density","register","contour"}, and "notes_per_bar" {low, high} only with a range
Result<Steering> steeringFromJson(const Json& j);  // steer.bad for an unknown name or a range outside 1 <= low <= high <= 32
// MG-3111: the bars of the region [begin, end), at least 1.
int regionBars(const TimeMap& tm, Tick begin, Tick end);

// 2 on a beat of the bar's meter, 1 on a half beat, 0 elsewhere.
int positionStrength(const TimeMap& tm, Tick t);

struct SteeringPlace {
    const Composition* song = nullptr;  // meter, key and chords
    bool pitched = true;                // drums and percussion: only density applies
    Tick begin = 0, end = 0;            // the region
    int low = 0, high = 127;            // the part's playable range
    std::vector<Note> kept;             // the track's notes that stay (locked, or outside the region)
};
// Reshapes `fresh` (one track) in the order density, register, contour. An onset is one start tick with all its notes.
// Density: sparser keeps 60 percent of the replaced onsets (at least one; strong positions first), same their number,
// denser fills the longest gaps on the sixteenth grid until 150 percent. Register: whole octaves toward one octave below,
// near or above the replaced notes. Contour: the top note of each onset follows the replaced line, or a rising, falling
// or arched one, on a chord tone (where it was one) or a scale tone. Without replaced notes "same" has nothing to follow.
void applySteering(std::vector<Note>& fresh, const std::vector<Note>& replaced, const Steering& steering, const SteeringPlace& place);

// What came out for one track: the notes of the region that are only in `before` (replaced) against those only in `after`
// (new). `text` names onsets, average pitch, the share of the line's direction kept, and each choice that was not reached
// or does not apply to drums.
struct SteeringResult {
    std::string text;
    int onsetsBefore = 0, onsetsAfter = 0;
    double pitchBefore = 0, pitchAfter = 0;                                     // average; 0 without notes
    double shapeKept = 0;                                                       // 0..1
    bool densityReached = true, registerReached = true, contourReached = true;  // true when not asked or not applicable
    // MG-3111: with a range, the distinct note starts of the track in the region after the change (kept notes included) per
    // bar of the region; densityReached then says whether it lies within the range.
    double perBar = 0;
    bool rangeAsked = false;
    bool reached() const { return densityReached && registerReached && contourReached; }
};
SteeringResult measureSteering(const Composition& before, const Composition& after, StableId track, Tick begin, Tick end, const Steering& steering);

}  // namespace mg::edit
