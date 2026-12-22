// MG-675 (R6-018): planted-transform suite. See include/midigenesis/analysis/transform_suite.h and
// specs/675-mg-675-planted-transform-suite/contracts/planted-labels.md (label schema, frozen parameter grid).
// Integer arithmetic and the portable RandomStream only, so planted sets are byte-stable across builds. Nothing here
// calls a detector, metric or other analysis: labels come from construction.
#include "midigenesis/analysis/transform_suite.h"

#include <algorithm>
#include <array>
#include <cstdlib>
#include <iterator>
#include <map>
#include <tuple>

#include "midigenesis/core/project.h"
#include "midigenesis/core/random.h"

namespace mg::analysis {

// MG-3466: onset, pitch, then duration and velocity, so two equal note sets (a label and its occurrence) give one
// sequence whatever their input order; notes left tied are equal in every field.
std::vector<SuiteNote> suiteNotesInOrder(const Json& notes, Tick base, const char* role) {
    std::vector<SuiteNote> v;
    for (const auto& n : notes.asArray()) {
        if (role && n["role"].asString() != role) continue;
        v.push_back(SuiteNote{n["start"].asInt() - base, n["duration"].asInt(), static_cast<int>(n["pitch"].asInt()), static_cast<int>(n["velocity"].asInt())});
    }
    std::sort(v.begin(), v.end(), [](const SuiteNote& a, const SuiteNote& b) { return std::tie(a.off, a.pitch, a.dur, a.vel) < std::tie(b.off, b.pitch, b.dur, b.vel); });
    return v;
}

namespace {

// ---- frozen parameter grid (generator version 1; the E04 grid) ----
constexpr std::array<int, 4> kTransposeSemitones = {2, 4, 5, 7};
constexpr std::array<int, 4> kInnerVelocityOffset = {0, -10, -20, -30};
constexpr std::array<int, 4> kReharmRootShift = {9, 4, 5, 6};
constexpr std::array<const char*, 4> kReharmName = {"relative", "mediant", "subdominant", "tritone"};
constexpr std::array<std::pair<int, int>, 4> kFragmentKeep = {{{3, 4}, {2, 3}, {1, 2}, {1, 3}}};
constexpr std::array<std::pair<int, int>, 4> kAugmentFactor = {{{3, 2}, {2, 1}, {5, 2}, {3, 1}}};
constexpr int kNeighbourSemitones = 2;
constexpr int kMinSourceNotes = 3;
constexpr int kMaxSourceNotes = 16;

constexpr std::array<const char*, 7> kNames = {"transpose", "re_rhythm", "ornament", "inner_voice",
                                               "reharmonise", "fragment", "augment"};
constexpr std::array<const char*, 12> kPcNames = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};

std::string frac(int num, int den) { return std::to_string(num) + "/" + std::to_string(den); }
int pc(int p) { return ((p % 12) + 12) % 12; }

struct RelNote {
    Tick off = 0;  // from the window start (bar start)
    Tick dur = 0;
    int pitch = 0;
    int vel = 0;
    bool ornament = false;
};

bool pitchedRole(const Track& t) {
    return t.role != TrackRole::Drums && t.role != TrackRole::Percussion && t.channel != kPercussionChannel;
}
bool pitched(const Track& t) { return pitchedRole(t) && !t.notes.empty(); }

double meanPitch(const Track& t) {
    std::int64_t sum = 0;
    for (const auto& n : t.notes) sum += n.pitch;
    return t.notes.empty() ? 0.0 : static_cast<double>(sum) / static_cast<double>(t.notes.size());
}

int topVoice(const Composition& c) {
    for (std::size_t i = 0; i < c.tracks.size(); ++i)
        if (pitched(c.tracks[i]) && c.tracks[i].role == TrackRole::Lead) return static_cast<int>(i);
    int best = -1;
    for (std::size_t i = 0; i < c.tracks.size(); ++i)
        if (pitched(c.tracks[i]) && (best < 0 || meanPitch(c.tracks[i]) > meanPitch(c.tracks[best]))) best = static_cast<int>(i);
    return best;
}

// Inner voice: a pitched track that is neither the top voice nor the bass voice (lowest mean pitch, ties: lower index);
// several: the one whose mean pitch is nearest the middle of the lowest and highest track mean (ties: lower index).
int innerVoice(const Composition& c, int top) {
    std::vector<int> idx;
    for (std::size_t i = 0; i < c.tracks.size(); ++i)
        if (pitched(c.tracks[i])) idx.push_back(static_cast<int>(i));
    if (idx.size() < 3) return -1;
    int bass = idx[0];
    double lo = meanPitch(c.tracks[idx[0]]), hi = lo;
    for (int i : idx) {
        const double m = meanPitch(c.tracks[i]);
        if (m < meanPitch(c.tracks[bass])) bass = i;
        lo = std::min(lo, m);
        hi = std::max(hi, m);
    }
    const double mid = (lo + hi) / 2.0;
    int best = -1;
    for (int i : idx) {
        if (i == top || i == bass) continue;
        if (best < 0 || std::abs(meanPitch(c.tracks[i]) - mid) < std::abs(meanPitch(c.tracks[best]) - mid)) best = i;
    }
    return best;
}

// Highest note per onset of the track with onsets in [a, b).
std::vector<Note> skyline(const Track& t, Tick a, Tick b) {
    std::map<Tick, Note> top;
    for (const auto& n : t.notes) {
        if (n.start < a || n.start >= b || n.duration <= 0) continue;
        auto it = top.find(n.start);
        if (it == top.end() || n.pitch > it->second.pitch) top[n.start] = n;
    }
    std::vector<Note> out;
    for (auto& [s, n] : top) out.push_back(n);
    return out;
}

int medianVelocity(const Track& t) {
    std::vector<int> v;
    for (const auto& n : t.notes) v.push_back(n.velocity);
    if (v.empty()) return 90;
    std::sort(v.begin(), v.end());
    return v[(v.size() - 1) / 2];
}

std::string chordSuffix(const std::string& symbol) {
    std::size_t i = 0;
    if (i < symbol.size() && symbol[i] >= 'A' && symbol[i] <= 'G') ++i;
    while (i < symbol.size() && (symbol[i] == '#' || symbol[i] == 'b')) ++i;
    return symbol.substr(i);
}

ChordEvent shiftChord(const ChordEvent& c, int shift, Tick start, Tick duration) {
    ChordEvent n = c;
    n.start = start;
    n.duration = duration;
    n.root = pc(c.root + shift);
    for (auto& p : n.pitchClasses) p = pc(p + shift);
    if (c.bass >= 0) n.bass = pc(c.bass + shift);
    n.symbol = std::string(kPcNames[static_cast<std::size_t>(n.root)]) + chordSuffix(c.symbol);
    n.roman.clear();
    return n;
}

Json noteJson(Tick start, Tick dur, int pitch, int vel) {
    Json j = Json::object();
    j["start"] = static_cast<std::int64_t>(start);
    j["duration"] = static_cast<std::int64_t>(dur);
    j["pitch"] = pitch;
    j["velocity"] = vel;
    return j;
}

Json trackNoteJson(const Track& t, const Note& n) {
    Json j = noteJson(n.start, n.duration, n.pitch, n.velocity);
    j["track"] = t.name;
    j["track_id"] = static_cast<std::int64_t>(t.id);
    return j;
}

std::string sectionAt(const Composition& c, int bar0) {
    for (const auto& s : c.sections)
        if (bar0 >= s.startBar && bar0 < s.startBar + s.bars) return s.label;
    return {};
}

// Transforms the source motif (offsets from the source bar start). Returns false when the motif cannot carry the
// transform at this level (pitch range).
bool transformMotif(PlantTransform t, int level, int ppq, const std::vector<RelNote>& src, RandomStream& prm,
                    std::vector<RelNote>& out, Json& params) {
    const auto li = static_cast<std::size_t>(level - 1);
    const auto n = src.size();
    out = src;
    auto inRange = [&] { return std::all_of(out.begin(), out.end(), [](const RelNote& r) { return r.pitch >= 0 && r.pitch <= 127; }); };
    switch (t) {
    case PlantTransform::Transpose: {
        int s = kTransposeSemitones[li];
        if (prm.below(2) == 1) s = -s;
        for (auto& r : out) r.pitch = src[&r - out.data()].pitch + s;
        if (!inRange()) {
            s = -s;
            for (std::size_t i = 0; i < n; ++i) out[i].pitch = src[i].pitch + s;
            if (!inRange()) return false;
        }
        params["semitones"] = s;
        return true;
    }
    case PlantTransform::ReRhythm: {
        const std::vector<Tick> set = {ppq / 2, ppq, 3 * ppq / 2, 2 * ppq};
        std::vector<Tick> ioi(n);
        for (std::size_t i = 0; i < n; ++i) ioi[i] = i + 1 < n ? src[i + 1].off - src[i].off : src[i].dur;
        const auto k = std::max<std::size_t>(1, (static_cast<std::size_t>(level) * n + 3) / 4);
        std::vector<std::size_t> order(n);
        for (std::size_t i = 0; i < n; ++i) order[i] = i;
        prm.shuffle(order);
        for (std::size_t j = 0; j < k && j < n; ++j) {
            std::vector<Tick> options;
            for (Tick v : set)
                if (v != ioi[order[j]]) options.push_back(v);
            ioi[order[j]] = options[static_cast<std::size_t>(prm.below(options.size()))];
        }
        Tick at = src[0].off;
        for (std::size_t i = 0; i < n; ++i) {
            out[i].off = at;
            out[i].dur = ioi[i];
            at += ioi[i];
        }
        params["fraction"] = frac(level, 4);
        params["changed"] = static_cast<std::int64_t>(std::min(k, n));
        Json s = Json::array();
        for (Tick v : set) s.push(static_cast<std::int64_t>(v));
        params["ioi_set"] = s;
        return true;
    }
    case PlantTransform::Ornament: {
        const Tick g = ppq / 4;
        std::vector<std::size_t> eligible;
        for (std::size_t i = 0; i < n; ++i)
            if (src[i].dur >= ppq / 2) eligible.push_back(i);
        prm.shuffle(eligible);
        eligible.resize(std::min<std::size_t>(eligible.size(), static_cast<std::size_t>(level)));
        std::sort(eligible.begin(), eligible.end());
        out.clear();
        for (std::size_t i = 0; i < n; ++i) {
            RelNote m = src[i];
            if (std::binary_search(eligible.begin(), eligible.end(), i)) {
                out.push_back(RelNote{m.off, g, m.pitch + kNeighbourSemitones, m.vel, true});
                m.off += g;
                m.dur -= g;
            }
            out.push_back(m);
        }
        if (!inRange()) return false;
        params["ornaments"] = static_cast<std::int64_t>(eligible.size());
        params["neighbour_semitones"] = kNeighbourSemitones;
        params["grace_ticks"] = static_cast<std::int64_t>(g);
        return true;
    }
    case PlantTransform::InnerVoice:  // octave and velocity depend on the inner track: set by the caller
        params["velocity_offset"] = kInnerVelocityOffset[li];
        return true;
    case PlantTransform::Reharmonise:
        params["root_shift"] = kReharmRootShift[li];
        params["substitution"] = kReharmName[li];
        return true;
    case PlantTransform::Fragment: {
        const auto [num, den] = kFragmentKeep[li];
        auto m = static_cast<std::size_t>((2 * static_cast<int>(n) * num + den) / (2 * den));
        m = std::clamp<std::size_t>(m, 2, n);
        const auto o = static_cast<std::size_t>(prm.below(n - m + 1));
        out.assign(src.begin() + static_cast<std::ptrdiff_t>(o), src.begin() + static_cast<std::ptrdiff_t>(o + m));
        const Tick shift = src[o].off - src[0].off;
        for (auto& r : out) r.off -= shift;
        params["keep"] = frac(num, den);
        params["kept_notes"] = static_cast<std::int64_t>(m);
        params["offset"] = static_cast<std::int64_t>(o);
        return true;
    }
    case PlantTransform::Augment: {
        const auto [num, den] = kAugmentFactor[li];
        for (auto& r : out) {
            r.off = r.off * num / den;
            r.dur = std::max<Tick>(1, r.dur * num / den);
        }
        params["factor"] = frac(num, den);
        return true;
    }
    }
    return false;
}

}  // namespace

const std::vector<PlantTransform>& plantTransforms() {
    static const std::vector<PlantTransform> all = {PlantTransform::Transpose, PlantTransform::ReRhythm,
                                                    PlantTransform::Ornament,  PlantTransform::InnerVoice,
                                                    PlantTransform::Reharmonise, PlantTransform::Fragment,
                                                    PlantTransform::Augment};
    return all;
}

std::string plantTransformName(PlantTransform t) { return kNames[static_cast<std::size_t>(t)]; }

std::optional<PlantTransform> plantTransformFromName(std::string_view name) {
    for (auto t : plantTransforms())
        if (name == kNames[static_cast<std::size_t>(t)]) return t;
    return std::nullopt;
}

std::string compositionSha256(const Composition& c) { return sha256Hex(toJson(c).dump()); }

Result<PlantResult> plantTransform(const Composition& input, const PlantRequest& request) {
    const auto t = plantTransformFromName(request.transform);
    if (!t) return Result<PlantResult>::fail("transform.unknown", "unknown transform '" + request.transform + "'");
    if (request.level < 1 || request.level > kPlantLevels)
        return Result<PlantResult>::fail("transform.bad_level", "level must be 1.." + std::to_string(kPlantLevels));
    const auto li = static_cast<std::size_t>(request.level - 1);
    const TimeMap& tm = input.timeMap;
    const int ppq = tm.ppq();
    const RandomStream root(request.seed);
    RandomStream srcRng = root.substream("source");
    RandomStream tgtRng = root.substream("target");
    RandomStream prmRng = root.substream("params");

    const int top = topVoice(input);
    if (top < 0) return Result<PlantResult>::fail("transform.no_source", "no pitched track");
    int targetTrack = top;
    if (*t == PlantTransform::InnerVoice) {
        targetTrack = innerVoice(input, top);
        if (targetTrack < 0) return Result<PlantResult>::fail("transform.no_inner_voice", "fewer than three pitched voices");
    }
    const int bars = input.totalBars();
    const Tick songEnd = tm.barToTick(bars);

    // Source passage: the top voice's skyline over a window of 1 bar (else 2, else 4 bars: the first width at which any
    // window qualifies) starting on a bar line, with 3..16 notes (ornament: at least `level` notes >= ppq/2).
    struct Cand { int bar; int width; std::vector<Note> notes; Tick end; };
    std::vector<Cand> sources;
    for (int width : {1, 2, 4}) {
        for (int b = 0; b + width <= bars; ++b) {
            auto sky = skyline(input.tracks[static_cast<std::size_t>(top)], tm.barToTick(b), tm.barToTick(b + width));
            if (sky.size() < static_cast<std::size_t>(kMinSourceNotes) || sky.size() > static_cast<std::size_t>(kMaxSourceNotes)) continue;
            if (*t == PlantTransform::Ornament &&
                std::count_if(sky.begin(), sky.end(), [&](const Note& n) { return n.duration >= ppq / 2; }) < request.level)
                continue;
            Tick end = tm.barToTick(b + width);
            for (const auto& n : sky) end = std::max(end, n.end());
            sources.push_back(Cand{b, width, std::move(sky), end});
        }
        if (!sources.empty()) break;
    }
    if (sources.empty()) return Result<PlantResult>::fail("transform.no_source", "no top-voice window of 1, 2 or 4 bars with 3..16 notes");
    const Cand& source = sources[static_cast<std::size_t>(srcRng.below(sources.size()))];
    const Tick srcStart = tm.barToTick(source.bar);

    std::vector<RelNote> motif;
    for (const auto& n : source.notes) motif.push_back(RelNote{n.start - srcStart, n.duration, n.pitch, n.velocity, false});
    std::vector<RelNote> plant;
    Json params = Json::object();
    if (!transformMotif(*t, request.level, ppq, motif, prmRng, plant, params))
        return Result<PlantResult>::fail("transform.no_target", "planted pitches leave 0..127");
    if (*t == PlantTransform::InnerVoice) {
        const Track& inner = input.tracks[static_cast<std::size_t>(targetTrack)];
        std::int64_t sum = 0;
        for (const auto& r : motif) sum += r.pitch;
        const double m = static_cast<double>(sum) / static_cast<double>(motif.size());
        const double im = meanPitch(inner);
        int bestK = 0;
        for (int k = -10; k <= 10; ++k)
            if (std::abs(m + 12.0 * k - im) < std::abs(m + 12.0 * bestK - im)) bestK = k;
        const int vel = std::clamp(medianVelocity(inner) + kInnerVelocityOffset[li], 1, 127);
        for (auto& r : plant) {
            r.pitch += 12 * bestK;
            r.vel = vel;
            if (r.pitch < 0 || r.pitch > 127) return Result<PlantResult>::fail("transform.no_target", "planted pitches leave 0..127");
        }
        params["octave_shift"] = 12 * bestK;
    }
    Tick span = 0;
    for (const auto& r : plant) span = std::max(span, r.off + r.dur);

    // Target window: bar-aligned, inside the song, not overlapping the source, no locks in the way.
    const Track& tgt = input.tracks[static_cast<std::size_t>(targetTrack)];
    std::vector<int> targets;
    if (!tgt.locked) {
        for (int b = 0; b < bars; ++b) {
            const Tick a = tm.barToTick(b), e = a + span;
            if (e > songEnd) continue;
            if (!(e <= srcStart || a >= source.end)) continue;
            if (std::any_of(tgt.notes.begin(), tgt.notes.end(), [&](const Note& n) { return n.locked && n.start < e && n.end() > a; })) continue;
            if (*t == PlantTransform::Reharmonise) {
                bool any = false, locked = false;
                for (const auto& ch : input.chords)
                    if (ch.start < e && ch.start + ch.duration > a) { any = true; locked = locked || ch.locked; }
                if (!any || locked) continue;
            }
            targets.push_back(b);
        }
    }
    if (targets.empty()) return Result<PlantResult>::fail("transform.no_target", "no free bar-aligned place for the occurrence");
    const int tBar = targets[static_cast<std::size_t>(tgtRng.below(targets.size()))];
    const Tick T = tm.barToTick(tBar), E = T + span;

    // Apply.
    PlantResult res;
    res.output = input;
    Composition& out = res.output;
    Json removed = Json::array(), chordsReplaced = Json::array(), moved = Json::array();
    Track& tr = out.tracks[static_cast<std::size_t>(targetTrack)];
    std::vector<Note> kept;
    for (const auto& n : tr.notes) {
        if (n.start < E && n.end() > T) removed.push(trackNoteJson(tr, n));
        else kept.push_back(n);
    }
    tr.notes = std::move(kept);
    Json occNotes = Json::array();
    for (const auto& r : plant) {
        Note n;
        n.id = out.allocateId();
        n.start = T + r.off;
        n.duration = r.dur;
        n.pitch = r.pitch;
        n.velocity = r.vel;
        tr.notes.push_back(n);
        Json j = noteJson(n.start, n.duration, n.pitch, n.velocity);
        j["role"] = r.ornament ? "ornament" : "motif";
        occNotes.push(j);
    }
    tr.sortEvents();

    if (*t == PlantTransform::Reharmonise) {
        const int shift = kReharmRootShift[li];
        std::vector<ChordEvent> chords, replaced;
        for (const auto& ch : out.chords) {
            const Tick s = ch.start, e = ch.start + ch.duration;
            if (!(s < E && e > T)) { chords.push_back(ch); continue; }
            if (s < T) { ChordEvent p = ch; p.duration = T - s; chords.push_back(p); }
            const Tick ms = std::max(s, T), me = std::min(e, E);
            ChordEvent nc = shiftChord(ch, shift, ms, me - ms);
            chords.push_back(nc);
            replaced.push_back(nc);
            Json j = Json::object();
            j["start"] = static_cast<std::int64_t>(ms);
            j["duration"] = static_cast<std::int64_t>(me - ms);
            j["from"] = ch.symbol;
            j["to"] = nc.symbol;
            j["root_from"] = ch.root;
            j["root_to"] = nc.root;
            chordsReplaced.push(j);
            if (e > E) { ChordEvent p = ch; p.start = E; p.duration = e - E; chords.push_back(p); }
        }
        out.chords = std::move(chords);
        for (std::size_t k = 0; k < out.tracks.size(); ++k) {
            Track& acc = out.tracks[k];
            if (static_cast<int>(k) == targetTrack || !pitchedRole(acc) || acc.locked) continue;
            for (auto& n : acc.notes) {
                if (n.locked || n.start < T || n.start >= E) continue;
                const auto it = std::find_if(replaced.begin(), replaced.end(), [&](const ChordEvent& c) {
                    return c.start <= n.start && n.start < c.start + c.duration; });
                if (it == replaced.end() || it->pitchClasses.empty()) continue;
                int best = n.pitch;
                for (int d = 0; d <= 6; ++d) {
                    auto fits = [&](int p) { return p >= 0 && p <= 127 &&
                        std::find(it->pitchClasses.begin(), it->pitchClasses.end(), pc(p)) != it->pitchClasses.end(); };
                    if (fits(n.pitch - d)) { best = n.pitch - d; break; }
                    if (fits(n.pitch + d)) { best = n.pitch + d; break; }
                }
                if (best == n.pitch) continue;
                Json j = trackNoteJson(acc, n);
                j.mutObject().erase("pitch");
                j["pitch_from"] = n.pitch;
                j["pitch_to"] = best;
                moved.push(j);
                n.pitch = best;
            }
            acc.sortEvents();
        }
    }

    // Label.
    Json& L = res.label;
    L = Json::object();
    L["schema"] = kPlantedLabelsSchema;
    Json gen = Json::object();
    gen["name"] = "transform_suite";
    gen["version"] = kTransformSuiteVersion;
    L["generator"] = gen;
    L["song"] = request.songId;
    L["transform"] = plantTransformName(*t);
    L["level"] = request.level;
    L["seed"] = static_cast<std::int64_t>(request.seed);
    L["params"] = params;
    L["ppq"] = ppq;
    const Track& srcTrack = input.tracks[static_cast<std::size_t>(top)];
    Json src = Json::object();
    src["track"] = srcTrack.name;
    src["track_id"] = static_cast<std::int64_t>(srcTrack.id);
    src["bar"] = source.bar + 1;
    src["beat"] = 1;
    src["bars"] = source.width;
    src["start_tick"] = static_cast<std::int64_t>(srcStart);
    src["end_tick"] = static_cast<std::int64_t>(source.end);
    Json srcNotes = Json::array();
    for (const auto& n : source.notes) srcNotes.push(noteJson(n.start, n.duration, n.pitch, n.velocity));
    src["notes"] = srcNotes;
    L["source"] = src;
    Json occ = Json::object();
    occ["type"] = plantTransformName(*t);
    occ["track"] = tr.name;
    occ["track_id"] = static_cast<std::int64_t>(tr.id);
    const auto pos = tm.positionAt(T);
    occ["bar"] = pos.bar + 1;
    occ["beat"] = pos.beat + 1;
    occ["bar_last"] = tm.positionAt(E - 1).bar + 1;
    occ["start_tick"] = static_cast<std::int64_t>(T);
    occ["end_tick"] = static_cast<std::int64_t>(E);
    occ["section"] = sectionAt(input, tBar);
    occ["notes"] = occNotes;
    Json occs = Json::array();
    occs.push(occ);
    L["occurrences"] = occs;
    Json changes = Json::object();
    changes["removed_notes"] = removed;
    changes["chords_replaced"] = chordsReplaced;
    changes["moved_notes"] = moved;
    L["changes"] = changes;
    L["input_sha256"] = compositionSha256(input);
    L["output_sha256"] = compositionSha256(out);
    return res;
}

// ---- verifier (independent of the planting code above: it reads the label only) ----

namespace {

using Key = std::tuple<Tick, Tick, int, int>;
Key keyOf(const Json& n, const char* pitchField = "pitch") {
    return {n["start"].asInt(), n["duration"].asInt(), static_cast<int>(n[pitchField].asInt()), static_cast<int>(n["velocity"].asInt())};
}
std::string keyText(const Key& k) {
    return "start " + std::to_string(std::get<0>(k)) + " dur " + std::to_string(std::get<1>(k)) + " pitch " +
           std::to_string(std::get<2>(k)) + " vel " + std::to_string(std::get<3>(k));
}
Track* trackById(Composition& c, std::int64_t id) {
    for (auto& t : c.tracks)
        if (static_cast<std::int64_t>(t.id) == id) return &t;
    return nullptr;
}
bool parseFrac(const std::string& s, int& num, int& den) {
    const auto slash = s.find('/');
    if (slash == std::string::npos) return false;
    num = std::atoi(s.substr(0, slash).c_str());
    den = std::atoi(s.substr(slash + 1).c_str());
    return den > 0 && num > 0;
}

using Rel = SuiteNote;
std::vector<Rel> rel(const Json& notes, Tick base, const char* role = nullptr) { return suiteNotesInOrder(notes, base, role); }

void checkRelation(const Composition& input, const Json& label, const Json& occ, std::vector<std::string>& problems) {
    const std::string t = label["transform"].asString();
    const Json& P = label["params"];
    const auto src = rel(label["source"]["notes"], label["source"]["start_tick"].asInt());
    const Tick base = occ["start_tick"].asInt();
    const auto all = rel(occ["notes"], base);
    const auto mot = rel(occ["notes"], base, "motif");
    const auto orn = rel(occ["notes"], base, "ornament");
    auto fail = [&](const std::string& why) { problems.push_back("relation (" + t + "): " + why); };
    auto sameRhythm = [&](const std::vector<Rel>& a, const std::vector<Rel>& b) {
        if (a.size() != b.size()) return false;
        for (std::size_t i = 0; i < a.size(); ++i)
            if (a[i].off != b[i].off || a[i].dur != b[i].dur) return false;
        return true;
    };
    if (src.empty()) { fail("no source notes"); return; }
    if (t != "ornament" && !orn.empty()) fail("ornament notes in a " + t + " occurrence");
    if (t == "transpose") {
        const auto s = P["semitones"].asInt();
        if (!sameRhythm(src, mot)) { fail("rhythm differs from the source"); return; }
        for (std::size_t i = 0; i < src.size(); ++i)
            if (mot[i].pitch - src[i].pitch != s) { fail("pitch shift is not " + std::to_string(s)); return; }
    } else if (t == "re_rhythm") {
        if (mot.size() != src.size()) { fail("note count differs"); return; }
        std::int64_t changed = 0;
        for (std::size_t i = 0; i < src.size(); ++i) {
            if (mot[i].pitch != src[i].pitch) { fail("pitch sequence differs"); return; }
            const Tick si = i + 1 < src.size() ? src[i + 1].off - src[i].off : src[i].dur;
            const Tick mi = i + 1 < mot.size() ? mot[i + 1].off - mot[i].off : mot[i].dur;
            if (mot[i].dur != mi) { fail("duration is not the inter-onset interval"); return; }
            if (si != mi) ++changed;
        }
        if (mot[0].off != src[0].off) fail("first onset moved");
        if (changed != P["changed"].asInt()) fail("changed intervals " + std::to_string(changed) + " != " + std::to_string(P["changed"].asInt()));
    } else if (t == "ornament") {
        const Tick g = P["grace_ticks"].asInt();
        const auto nb = P["neighbour_semitones"].asInt();
        if (mot.size() != src.size()) { fail("motif note count differs"); return; }
        std::int64_t graced = 0;
        for (std::size_t i = 0; i < src.size(); ++i) {
            if (mot[i].pitch != src[i].pitch) { fail("pitch sequence differs"); return; }
            if (mot[i].off == src[i].off && mot[i].dur == src[i].dur) continue;
            if (mot[i].off != src[i].off + g || mot[i].dur != src[i].dur - g) { fail("motif note moved"); return; }
            const bool hasGrace = std::any_of(orn.begin(), orn.end(), [&](const Rel& o) {
                return o.off == src[i].off && o.dur == g && o.pitch == src[i].pitch + nb; });
            if (!hasGrace) { fail("grace note missing before motif note " + std::to_string(i)); return; }
            ++graced;
        }
        if (graced != static_cast<std::int64_t>(orn.size()) || graced != P["ornaments"].asInt()) fail("ornament count differs");
    } else if (t == "inner_voice") {
        const auto k = P["octave_shift"].asInt();
        if (k % 12 != 0) fail("octave shift is not a multiple of 12");
        if (!sameRhythm(src, mot)) { fail("rhythm differs from the source"); return; }
        for (std::size_t i = 0; i < src.size(); ++i)
            if (mot[i].pitch - src[i].pitch != k) { fail("pitch shift is not " + std::to_string(k)); return; }
        if (occ["track_id"].asInt() == label["source"]["track_id"].asInt()) fail("placed in the source voice");
        Composition copy = input;
        const Track* inner = trackById(copy, occ["track_id"].asInt());
        if (inner) {
            std::vector<int> v;
            for (const auto& n : inner->notes) v.push_back(n.velocity);
            std::sort(v.begin(), v.end());
            const int expect = v.empty() ? 90 : std::clamp(v[(v.size() - 1) / 2] + static_cast<int>(P["velocity_offset"].asInt()), 1, 127);
            for (const auto& m : mot)
                if (m.vel != expect) { fail("velocity is not the inner median plus the offset"); break; }
        }
    } else if (t == "reharmonise") {
        if (!sameRhythm(src, mot)) { fail("rhythm differs from the source"); return; }
        for (std::size_t i = 0; i < src.size(); ++i)
            if (mot[i].pitch != src[i].pitch || mot[i].vel != src[i].vel) { fail("melody differs from the source"); return; }
        const auto& ch = label["changes"]["chords_replaced"].asArray();
        if (ch.empty()) fail("no chord replaced");
        for (const auto& c : ch)
            if (pc(static_cast<int>(c["root_from"].asInt() + P["root_shift"].asInt())) != c["root_to"].asInt()) { fail("chord root not shifted by root_shift"); break; }
    } else if (t == "fragment") {
        const auto m = static_cast<std::size_t>(P["kept_notes"].asInt());
        const auto o = static_cast<std::size_t>(P["offset"].asInt());
        if (mot.size() != m || o + m > src.size()) { fail("kept notes differ"); return; }
        const Tick d = mot[0].off - src[o].off;
        for (std::size_t i = 0; i < m; ++i)
            if (mot[i].pitch != src[o + i].pitch || mot[i].dur != src[o + i].dur || mot[i].off - src[o + i].off != d) { fail("not a contiguous run of the source"); return; }
    } else if (t == "augment") {
        int num = 0, den = 0;
        if (!parseFrac(P["factor"].asString(), num, den)) { fail("bad factor"); return; }
        if (mot.size() != src.size()) { fail("note count differs"); return; }
        for (std::size_t i = 0; i < src.size(); ++i)
            if (mot[i].pitch != src[i].pitch || mot[i].off != src[i].off * num / den || mot[i].dur != std::max<Tick>(1, src[i].dur * num / den)) {
                fail("offsets or durations not scaled by " + P["factor"].asString());
                return;
            }
    } else {
        fail("unknown transform");
    }
}

}  // namespace

std::vector<std::string> verifyPlanting(const Composition& input, const Composition& output, const Json& label) {
    std::vector<std::string> problems;
    if (label["schema"].asString() != kPlantedLabelsSchema) problems.push_back("label schema is not " + std::string(kPlantedLabelsSchema));
    if (!plantTransformFromName(label["transform"].asString())) problems.push_back("unknown transform in label");
    if (compositionSha256(input) != label["input_sha256"].asString()) problems.push_back("input hash differs from the label");
    if (compositionSha256(output) != label["output_sha256"].asString()) problems.push_back("output hash differs from the label");

    // Source notes exist in the input.
    {
        Composition in = input;
        const Track* st = trackById(in, label["source"]["track_id"].asInt());
        if (!st) problems.push_back("source track not in input");
        else
            for (const auto& n : label["source"]["notes"].asArray()) {
                const Key k = keyOf(n);
                if (std::none_of(st->notes.begin(), st->notes.end(), [&](const Note& x) { return Key{x.start, x.duration, x.pitch, x.velocity} == k; }))
                    problems.push_back("source note not in input: " + keyText(k));
            }
    }

    // Reconstruct the output from the input and the label.
    Composition rec = input;
    const Json& ch = label["changes"];
    for (const auto& r : ch["removed_notes"].asArray()) {
        Track* t = trackById(rec, r["track_id"].asInt());
        const Key k = keyOf(r);
        auto it = t ? std::find_if(t->notes.begin(), t->notes.end(), [&](const Note& x) { return Key{x.start, x.duration, x.pitch, x.velocity} == k; })
                    : std::vector<Note>::iterator{};
        if (!t || it == t->notes.end()) { problems.push_back("removed note not in input: " + keyText(k)); continue; }
        t->notes.erase(it);
    }
    for (const auto& m : ch["moved_notes"].asArray()) {
        Track* t = trackById(rec, m["track_id"].asInt());
        const Key k = keyOf(m, "pitch_from");
        auto it = t ? std::find_if(t->notes.begin(), t->notes.end(), [&](const Note& x) { return Key{x.start, x.duration, x.pitch, x.velocity} == k; })
                    : std::vector<Note>::iterator{};
        if (!t || it == t->notes.end()) { problems.push_back("moved note not in input: " + keyText(k)); continue; }
        it->pitch = static_cast<int>(m["pitch_to"].asInt());
    }
    for (const auto& c : ch["chords_replaced"].asArray()) {
        const Tick s = c["start"].asInt(), e = s + c["duration"].asInt();
        auto it = std::find_if(rec.chords.begin(), rec.chords.end(), [&](const ChordEvent& x) {
            return x.start <= s && x.start + x.duration >= e && x.symbol == c["from"].asString(); });
        if (it == rec.chords.end()) { problems.push_back("replaced chord not in input at tick " + std::to_string(s)); continue; }
        const ChordEvent old = *it;
        const int shift = pc(static_cast<int>(c["root_to"].asInt() - c["root_from"].asInt()));
        std::vector<ChordEvent> parts;
        if (old.start < s) { ChordEvent p = old; p.duration = s - old.start; parts.push_back(p); }
        ChordEvent nc = old;
        nc.start = s;
        nc.duration = e - s;
        nc.root = pc(old.root + shift);
        for (auto& p : nc.pitchClasses) p = pc(p + shift);
        if (old.bass >= 0) nc.bass = pc(old.bass + shift);
        nc.symbol = c["to"].asString();
        nc.roman.clear();
        parts.push_back(nc);
        if (old.start + old.duration > e) { ChordEvent p = old; p.start = e; p.duration = old.start + old.duration - e; parts.push_back(p); }
        const auto pos = it - rec.chords.begin();
        rec.chords.erase(it);
        rec.chords.insert(rec.chords.begin() + pos, parts.begin(), parts.end());
    }
    std::map<std::pair<std::int64_t, Key>, int> occOf;
    const auto& occs = label["occurrences"].asArray();
    if (occs.empty()) problems.push_back("label lists no occurrence");
    for (std::size_t i = 0; i < occs.size(); ++i) {
        const auto& o = occs[i];
        Track* t = trackById(rec, o["track_id"].asInt());
        if (!t) { problems.push_back("occurrence " + std::to_string(i) + ": track not in song"); continue; }
        for (const auto& n : o["notes"].asArray()) {
            Note x;
            x.start = n["start"].asInt();
            x.duration = n["duration"].asInt();
            x.pitch = static_cast<int>(n["pitch"].asInt());
            x.velocity = static_cast<int>(n["velocity"].asInt());
            if (x.start < o["start_tick"].asInt() || x.end() > o["end_tick"].asInt())
                problems.push_back("occurrence " + std::to_string(i) + ": note outside its window: " + keyText(keyOf(n)));
            t->notes.push_back(x);
            occOf[{o["track_id"].asInt(), keyOf(n)}] = static_cast<int>(i);
        }
    }

    // Compare reconstruction and output, track by track (notes as multisets) and the chord map.
    if (rec.tracks.size() != output.tracks.size()) problems.push_back("unlabelled change: track count differs");
    for (std::size_t k = 0; k < std::min(rec.tracks.size(), output.tracks.size()); ++k) {
        const auto id = static_cast<std::int64_t>(rec.tracks[k].id);
        std::vector<Key> a, b;
        for (const auto& n : rec.tracks[k].notes) a.emplace_back(n.start, n.duration, n.pitch, n.velocity);
        for (const auto& n : output.tracks[k].notes) b.emplace_back(n.start, n.duration, n.pitch, n.velocity);
        std::sort(a.begin(), a.end());
        std::sort(b.begin(), b.end());
        std::vector<Key> missing, extra;
        std::set_difference(a.begin(), a.end(), b.begin(), b.end(), std::back_inserter(missing));
        std::set_difference(b.begin(), b.end(), a.begin(), a.end(), std::back_inserter(extra));
        for (const auto& m : missing) {
            const auto it = occOf.find({id, m});
            problems.push_back(it != occOf.end() ? "occurrence " + std::to_string(it->second) + ": labelled note missing from output (track " + rec.tracks[k].name + "): " + keyText(m)
                                                 : "labelled change missing from output (track " + rec.tracks[k].name + "): " + keyText(m));
        }
        for (const auto& x : extra) problems.push_back("unlabelled change in output (track " + output.tracks[k].name + "): " + keyText(x));
    }
    if (rec.chords != output.chords) problems.push_back("unlabelled change: chord map differs from the label");

    for (const auto& o : occs) checkRelation(input, label, o, problems);
    return problems;
}

}  // namespace mg::analysis
