// MG-2582 steering of a selective regeneration. See include/midigenesis/generators/steering.h.
#include "midigenesis/generators/steering.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <iterator>
#include <map>
#include <set>

#include "midigenesis/core/text.h"
#include "midigenesis/generators/generators.h"
#include "midigenesis/generators/pipeline.h"
#include "midigenesis/theory/theory.h"

namespace mg::edit {

namespace {

constexpr std::array<const char*, 4> kDensity{"free", "sparser", "same", "denser"};
constexpr std::array<const char*, 4> kRegister{"free", "lower", "same", "higher"};
constexpr std::array<const char*, 5> kContour{"free", "same", "rising", "falling", "arch"};

template <typename Names>
int indexOf(const Names& names, const std::string& name) {
    for (std::size_t i = 0; i < names.size(); ++i)
        if (name == names[i]) return static_cast<int>(i);
    return -1;
}

using Events = std::map<Tick, std::vector<Note>>;  // start -> its notes, highest first

void highestFirst(std::vector<Note>& v) {
    std::stable_sort(v.begin(), v.end(), [](const Note& a, const Note& b) { return a.pitch > b.pitch; });
}

Events eventsOf(const std::vector<Note>& notes) {
    Events e;
    for (const auto& n : notes) e[n.start].push_back(n);
    for (auto& [t, v] : e) highestFirst(v);
    return e;
}

std::vector<Note> notesOf(const Events& e) {
    std::vector<Note> out;
    for (const auto& [t, v] : e) out.insert(out.end(), v.begin(), v.end());
    return out;
}

double averagePitch(const std::vector<Note>& notes) {
    double sum = 0;
    for (const auto& n : notes) sum += n.pitch;
    return notes.empty() ? 0 : sum / static_cast<double>(notes.size());
}

double averageTop(const Events& e) {
    double sum = 0;
    for (const auto& [t, v] : e) sum += v.front().pitch;
    return e.empty() ? 0 : sum / static_cast<double>(e.size());
}

// The top line at `t`: straight between two onsets, flat before the first and after the last.
double lineAt(const Events& e, Tick t) {
    const auto next = e.lower_bound(t);
    if (next == e.end()) return e.rbegin()->second.front().pitch;
    if (next->first == t || next == e.begin()) return next->second.front().pitch;
    const auto prev = std::prev(next);
    const double a = prev->second.front().pitch, b = next->second.front().pitch;
    return a + (b - a) * static_cast<double>(t - prev->first) / static_cast<double>(next->first - prev->first);
}

void makeSparser(Events& e, std::size_t target, const TimeMap& tm) {
    std::vector<Tick> starts;
    for (const auto& [t, v] : e) starts.push_back(t);
    std::stable_sort(starts.begin(), starts.end(), [&](Tick a, Tick b) { return positionStrength(tm, a) > positionStrength(tm, b); });
    for (std::size_t i = target; i < starts.size(); ++i) e.erase(starts[i]);
}

// Repeats an onset in the middle of the longest gap until `target` onsets, or until no gap holds two sixteenths. A gap
// whose middle would sound the same pitch as a kept note (a locked one, for example) is passed over.
void makeDenser(Events& e, std::size_t target, const TimeMap& tm, Tick end, const std::vector<Note>& keptNotes) {
    const Tick six = std::max<Tick>(1, static_cast<Tick>(tm.ppq()) / 4);
    const auto taken = [&](const std::vector<Note>& at, Tick t) {
        return std::any_of(at.begin(), at.end(), [&](const Note& n) {
            return std::any_of(keptNotes.begin(), keptNotes.end(), [&](const Note& k) { return k.pitch == n.pitch && k.start < t + six && t < k.end(); });
        });
    };
    while (!e.empty() && e.size() < target) {
        auto longest = e.end();
        Tick gap = 0;
        for (auto it = e.begin(); it != e.end(); ++it) {
            const Tick until = std::next(it) == e.end() ? end : std::next(it)->first;
            const Tick length = until - it->first;
            if (length > gap && !taken(it->second, it->first + length / 2 / six * six)) {
                gap = length;
                longest = it;
            }
        }
        const Tick step = gap / 2 / six * six;
        if (step < six) return;
        const Tick middle = longest->first + step, until = longest->first + gap;
        std::vector<Note> copy = longest->second;
        for (std::size_t i = 0; i < copy.size(); ++i) {
            Note& first = longest->second[i];
            const Tick length = first.end() > middle ? first.end() - middle : first.duration;
            copy[i].start = middle;
            copy[i].duration = std::max<Tick>(1, std::min(length, until - middle));
            first.duration = std::min(first.duration, step);
        }
        e[middle] = std::move(copy);
    }
}

void moveOctaves(Events& e, SteerRegister want, double replaced, int low, int high) {
    const double now = averagePitch(notesOf(e));
    const double goal = want == SteerRegister::Lower ? replaced - 9 : want == SteerRegister::Higher ? replaced + 9 : replaced;
    int shift = 0;
    for (int s = -60; s <= 60; s += 12)
        if (std::abs(now + s - goal) < std::abs(now + shift - goal)) shift = s;
    for (auto& [t, v] : e) {
        std::set<int> used;
        std::vector<Note> kept;
        for (auto n : v) {
            n.pitch += shift;
            while (n.pitch > high) n.pitch -= 12;
            while (n.pitch < low) n.pitch += 12;
            if (n.pitch <= high && used.insert(n.pitch).second) kept.push_back(n);
        }
        highestFirst(kept);
        v = std::move(kept);
    }
    std::erase_if(e, [](const auto& x) { return x.second.empty(); });
}

struct Tones {
    std::vector<int> chord, scale;  // pitch classes at one tick
    static bool has(const std::vector<int>& set, int pitch) { return std::find(set.begin(), set.end(), pitch % 12) != set.end(); }
    // The tone nearest to `goal` within [low, high], the lower one on a tie; -1 when there is none.
    int nearest(bool fromChord, double goal, int low, int high) const {
        const auto& set = fromChord ? chord : scale;
        int best = -1;
        for (int p = std::max(0, low); p <= std::min(127, high); ++p)
            if (has(set, p) && (best < 0 || std::abs(p - goal) < std::abs(best - goal))) best = p;
        return best;
    }
};

Tones tonesAt(const Composition& song, Tick t) {
    const gen::Context ctx = gen::contextFromComposition(song, song.timeMap.tickToBar(t).bar);
    Tones out;
    out.scale = theory::scalePitchClasses(ctx.key.tonic, ctx.scale());
    if (const ChordEvent* c = ctx.chordAt(t)) out.chord = c->pitchClasses;
    return out;
}

void followContour(Events& e, const Events& replaced, const Steering& s, const SteeringPlace& place) {
    if (e.size() < 2 || (s.contour == SteerContour::Same && replaced.empty())) return;
    const double center = averageTop(e);
    double lowTop = 127, highTop = 0;
    for (const auto& [t, v] : e) {
        lowTop = std::min<double>(lowTop, v.front().pitch);
        highTop = std::max<double>(highTop, v.front().pitch);
    }
    const double span = std::min<double>(std::clamp(highTop - lowTop, 7.0, 16.0), place.high - place.low);
    const double bottom = std::clamp(center - span / 2, static_cast<double>(place.low), place.high - span);
    const double lineShift = s.reg == SteerRegister::Free || replaced.empty() ? 0 : center - averageTop(replaced);
    const double first = static_cast<double>(e.begin()->first), length = static_cast<double>(e.rbegin()->first) - first;
    const auto goalAt = [&](Tick t) {
        const double x = (static_cast<double>(t) - first) / length;
        switch (s.contour) {
            case SteerContour::Rising: return bottom + span * x;
            case SteerContour::Falling: return bottom + span * (1 - x);
            case SteerContour::Arch: return bottom + span * (x < 0.5 ? x * 2 : (1 - x) * 2);
            default: return lineAt(replaced, t) + lineShift;
        }
    };
    int previous = -1;
    double previousGoal = 0;
    for (auto& [t, v] : e) {
        const double goal = goalAt(t);
        const Tones tones = tonesAt(*place.song, t);
        const auto isChordTone = [&](int pitch) { return Tones::has(tones.chord, pitch); };
        const int oldTop = v.front().pitch;
        int low = place.low, high = place.high;  // the line never steps against its goal
        if (previous >= 0 && goal > previousGoal) low = std::max(low, previous);
        if (previous >= 0 && goal < previousGoal) high = std::min(high, previous);
        int top = tones.nearest(isChordTone(oldTop), goal, low, high);
        if (top < 0) top = tones.nearest(false, goal, place.low, place.high);
        previousGoal = goal;
        if (top < 0) continue;
        previous = top;
        std::vector<Note> moved;
        for (auto n : v) {  // the lower voices keep about their distance to the top
            const int pitch = moved.empty() ? top : tones.nearest(isChordTone(n.pitch), n.pitch + top - oldTop, place.low, moved.back().pitch - 1);
            if (pitch < 0) continue;
            n.pitch = pitch;
            moved.push_back(n);
        }
        v = std::move(moved);
    }
}

std::string densityWords(SteerDensity d) { return d == SteerDensity::Same ? "same density" : steerDensityName(d); }
std::string registerWords(SteerRegister r) { return std::string(steerRegisterName(r)) + " register"; }
std::string contourWords(SteerContour c) { return std::string(steerContourName(c)) + " contour"; }

}  // namespace

const char* steerDensityName(SteerDensity d) { return kDensity[static_cast<std::size_t>(d)]; }
const char* steerRegisterName(SteerRegister r) { return kRegister[static_cast<std::size_t>(r)]; }
const char* steerContourName(SteerContour c) { return kContour[static_cast<std::size_t>(c)]; }

std::string Steering::text() const {
    std::vector<std::string> parts;
    if (density != SteerDensity::Free) parts.push_back(densityWords(density));
    if (reg != SteerRegister::Free) parts.push_back(registerWords(reg));
    if (contour != SteerContour::Free) parts.push_back(contourWords(contour));
    if (hasRange()) parts.push_back(std::to_string(perBarLow) + "-" + std::to_string(perBarHigh) + " notes per bar");  // MG-3111
    return text::join(parts, ", ");
}

Json steeringToJson(const Steering& s) {
    Json j = Json::object();
    j["density"] = Json(steerDensityName(s.density));
    j["register"] = Json(steerRegisterName(s.reg));
    j["contour"] = Json(steerContourName(s.contour));
    if (s.hasRange()) {  // MG-3111: absent without a range, so a request without one keeps its bytes
        Json range = Json::object();
        range["low"] = Json(static_cast<std::int64_t>(s.perBarLow));
        range["high"] = Json(static_cast<std::int64_t>(s.perBarHigh));
        j["notes_per_bar"] = range;
    }
    return j;
}

Result<Steering> steeringFromJson(const Json& j) {
    const int d = indexOf(kDensity, j["density"].asString()), r = indexOf(kRegister, j["register"].asString()), c = indexOf(kContour, j["contour"].asString());
    if (d < 0 || r < 0 || c < 0) return Error{"steer.bad", "the steering needs a known density, register and contour"};
    Steering s{static_cast<SteerDensity>(d), static_cast<SteerRegister>(r), static_cast<SteerContour>(c)};
    if (j.contains("notes_per_bar")) {  // MG-3111
        const Json& range = j["notes_per_bar"];
        const auto whole = [](const Json& v) { return v.isNumber() && v.asDouble() == std::floor(v.asDouble()) && v.asDouble() >= 1 && v.asDouble() <= 32; };
        if (!whole(range["low"]) || !whole(range["high"]) || range["low"].asDouble() > range["high"].asDouble())
            return Error{"steer.bad", "the notes-per-bar range needs whole numbers 1 to 32, low not above high"};
        s.perBarLow = static_cast<int>(range["low"].asDouble());
        s.perBarHigh = static_cast<int>(range["high"].asDouble());
    }
    return s;
}

int regionBars(const TimeMap& tm, Tick begin, Tick end) {
    if (end <= begin) return 1;
    return std::max(1, tm.tickToBar(end - 1).bar - tm.tickToBar(begin).bar + 1);
}

int positionStrength(const TimeMap& tm, Tick t) {
    const BarPosition bp = tm.tickToBar(t);
    const Tick beat = tm.ticksPerBeat(bp.bar);
    if (beat > 0 && bp.tickInBar % beat == 0) return 2;
    if (beat > 1 && bp.tickInBar % (beat / 2) == 0) return 1;
    return 0;
}

void applySteering(std::vector<Note>& fresh, const std::vector<Note>& replaced, const Steering& s, const SteeringPlace& place) {
    if (!s.any() || fresh.empty() || !place.song) return;
    Events e = eventsOf(fresh);
    const Events old = eventsOf(replaced);
    const TimeMap& tm = place.song->timeMap;
    const std::size_t onsets = old.empty() ? e.size() : old.size();
    if (s.density == SteerDensity::Sparser) makeSparser(e, std::max<std::size_t>(1, onsets * 6 / 10), tm);
    if (s.density == SteerDensity::Same) {
        makeSparser(e, onsets, tm);
        makeDenser(e, onsets, tm, place.end, place.kept);
    }
    if (s.density == SteerDensity::Denser) makeDenser(e, (onsets * 3 + 1) / 2, tm, place.end, place.kept);
    if (s.hasRange()) {  // MG-3111: the fresh starts beside the kept ones fit the asked range, where room allows
        const std::size_t bars = static_cast<std::size_t>(regionBars(tm, place.begin, place.end));
        std::set<Tick> keptStarts;
        for (const auto& n : place.kept)
            if (n.start >= place.begin && n.start < place.end) keptStarts.insert(n.start);
        const auto room = [&](int perBar) {
            const std::size_t want = static_cast<std::size_t>(perBar) * bars;
            return want > keptStarts.size() ? want - keptStarts.size() : std::size_t{0};
        };
        const std::size_t hi = room(s.perBarHigh), lo = room(s.perBarLow);
        if (e.size() > hi) makeSparser(e, hi, tm);
        if (e.size() < lo) makeDenser(e, lo, tm, place.end, place.kept);
    }
    if (place.pitched) {
        if (s.reg != SteerRegister::Free && !(old.empty() && s.reg == SteerRegister::Same))
            moveOctaves(e, s.reg, averagePitch(replaced.empty() ? fresh : replaced), place.low, place.high);
        if (s.contour != SteerContour::Free) followContour(e, old, s, place);
    }
    fresh = notesOf(e);
}

SteeringResult measureSteering(const Composition& before, const Composition& after, StableId track, Tick begin, Tick end, const Steering& s) {
    SteeringResult r;
    const auto find = [&](const Composition& c) { return std::find_if(c.tracks.begin(), c.tracks.end(), [&](const Track& t) { return t.id == track; }); };
    const auto a = find(before), b = find(after);
    if (a == before.tracks.end() || b == after.tracks.end()) return r;
    const auto onlyIn = [&](const Track& t, const Track& other) {
        std::set<StableId> ids;
        for (const auto& n : other.notes) ids.insert(n.id);
        std::vector<Note> out;
        for (const auto& n : t.notes)
            if (n.start >= begin && n.start < end && !ids.count(n.id)) out.push_back(n);
        return out;
    };
    const std::vector<Note> replaced = onlyIn(*a, *b), fresh = onlyIn(*b, *a);
    const Events old = eventsOf(replaced), now = eventsOf(fresh);
    const bool pitched = a->role != TrackRole::Drums && a->role != TrackRole::Percussion;
    r.onsetsBefore = static_cast<int>(old.size());
    r.onsetsAfter = static_cast<int>(now.size());
    r.pitchBefore = averagePitch(replaced);
    r.pitchAfter = averagePitch(fresh);
    r.text = text::cutBetweenLetters(text::oneLine(a->name), 64) + ": " + std::to_string(r.onsetsBefore) + " onsets before, " + std::to_string(r.onsetsAfter) + " now";
    if (s.hasRange()) {  // MG-3111: what will play there, kept notes included
        std::set<Tick> starts;
        for (const auto& n : b->notes)
            if (n.start >= begin && n.start < end) starts.insert(n.start);
        r.rangeAsked = true;
        r.perBar = static_cast<double>(starts.size()) / regionBars(after.timeMap, begin, end);
        r.densityReached = r.perBar >= s.perBarLow && r.perBar <= s.perBarHigh;
        char value[32];
        std::snprintf(value, sizeof value, "%.2f", r.perBar);
        r.text += "; " + std::string(value) + " notes per bar (asked " + std::to_string(s.perBarLow) + "-" + std::to_string(s.perBarHigh) + "): " +
                  (r.densityReached ? "met" : "not met");
    }
    if (now.empty() || old.empty()) {
        r.text += now.empty() ? "; no new notes" : "; there were no notes to compare with";
        return r;
    }
    if (s.density == SteerDensity::Sparser) r.densityReached = r.onsetsAfter <= std::max(1, r.onsetsBefore * 7 / 10);
    if (s.density == SteerDensity::Same) r.densityReached = r.onsetsAfter == r.onsetsBefore;
    if (s.density == SteerDensity::Denser) r.densityReached = r.onsetsAfter * 10 >= r.onsetsBefore * 13;
    if (pitched) {
        const double change = r.pitchAfter - r.pitchBefore;
        if (s.reg == SteerRegister::Lower) r.registerReached = change < 0;
        if (s.reg == SteerRegister::Same) r.registerReached = std::abs(change) <= 6;
        if (s.reg == SteerRegister::Higher) r.registerReached = change > 0;
        // The line's direction: how many steps of the new top line go the way of the replaced one. Beside a level line a
        // step of up to 2 semitones counts as kept.
        int steps = 0, kept = 0;
        for (auto it = std::next(now.begin()); it != now.end(); ++it) {
            const auto prev = std::prev(it);
            const double was = lineAt(old, it->first) - lineAt(old, prev->first);
            const double is = it->second.front().pitch - prev->second.front().pitch;
            ++steps;
            if (std::abs(was) < 1 ? std::abs(is) <= 2 : was * is >= 0) ++kept;
        }
        r.shapeKept = steps == 0 ? 1 : static_cast<double>(kept) / steps;
        // Rise and fall: the average of the line's first, middle and last third.
        std::array<double, 3> sum{0, 0, 0}, count{0, 0, 0};
        const Tick from = now.begin()->first, length = now.rbegin()->first - from + 1;
        for (const auto& [t, v] : now) {
            const auto i = static_cast<std::size_t>((t - from) * 3 / length);
            sum[i] += v.front().pitch;
            count[i] += 1;
        }
        const auto third = [&](std::size_t i) { return count[i] > 0 ? sum[i] / count[i] : averageTop(now); };
        if (s.contour == SteerContour::Same) r.contourReached = r.shapeKept >= 0.75;
        if (s.contour == SteerContour::Rising) r.contourReached = third(2) >= third(0) + 2;
        if (s.contour == SteerContour::Falling) r.contourReached = third(0) >= third(2) + 2;
        if (s.contour == SteerContour::Arch) r.contourReached = third(1) > third(0) && third(1) > third(2);
        r.text += "; average pitch " + std::to_string(std::lround(r.pitchBefore)) + " before, " + std::to_string(std::lround(r.pitchAfter)) + " now; " +
                  std::to_string(std::lround(r.shapeKept * 100)) + "% of the line's direction kept";
    } else if (s.reg != SteerRegister::Free || s.contour != SteerContour::Free) {
        r.text += "; register and contour do not apply to drums";
    }
    std::vector<std::string> missed;
    if (!r.densityReached && !r.rangeAsked) missed.push_back(densityWords(s.density));  // MG-3111: a range says met or not met itself
    if (!r.registerReached) missed.push_back(registerWords(s.reg));
    if (!r.contourReached) missed.push_back(contourWords(s.contour));
    if (!missed.empty()) r.text += "; not reached: " + text::join(missed, ", ");
    return r;
}

}  // namespace mg::edit
