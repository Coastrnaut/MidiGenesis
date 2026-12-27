// MG-1066 song from an 8-bar source (see song_from_source.h). Original implementation.
#include "midigenesis/core/private_marks.h"
#include "midigenesis/arrange/song_from_source.h"

#include <algorithm>
#include <chrono>
#include <limits>
#include <map>
#include <set>
#include <tuple>

#include "midigenesis/core/preview_sound.h"
#include "midigenesis/core/project.h"
#include "midigenesis/core/provenance_rights.h"
#include "midigenesis/core/validate.h"
#include "midigenesis/generators/generators.h"
#include "midigenesis/generators/pipeline.h"
#include "midigenesis/generators/rhythm_guide.h"
#include "midigenesis/generators/song.h"
#include "midigenesis/midi/smf.h"
#include "midigenesis/theory/low_tuning.h"

namespace mg::arrange {

namespace {
constexpr Tick kNoEnd = std::numeric_limits<Tick>::max();
using R = Result<Composition>;

bool lists(const SourceSection& s, TrackRole r) { return std::find(s.roles.begin(), s.roles.end(), r) != s.roles.end(); }

struct Window {
    Tick start = 0, end = 0;
    std::string kind;
};

// Transition windows: the last 4 beats before each section that asks for one (index = section index).
std::map<std::size_t, Window> transitionWindows(const TimeMap& tm, const std::vector<SourceSection>& sections) {
    std::map<std::size_t, Window> out;
    int bar = 0;
    for (std::size_t i = 0; i < sections.size(); ++i) {
        if (i > 0 && sections[i].transitionIn != "none") {
            const Tick w1 = tm.barToTick(bar);
            out[i] = Window{w1 - 4 * tm.ticksPerBeat(std::max(0, bar - 1)), w1, sections[i].transitionIn};
        }
        bar += sections[i].bars;
    }
    return out;
}

// The source's 8-bar cycle laid into [startBar, startBar + bars): notes (or chords) shifted by whole cycles, dropped
// at or after the section end and cut there.
template <class T, class Start, class Dur>
std::vector<T> tile(const std::vector<T>& items, const TimeMap& tm, int startBar, int bars, Start start, Dur dur) {
    std::vector<T> out;
    const Tick end = tm.barToTick(startBar + bars);
    for (int k = 0; k * kSourceBars < bars; ++k) {
        const Tick shift = tm.barToTick(startBar + k * kSourceBars);
        for (T x : items) {
            Tick& s = start(x);
            Tick& d = dur(x);
            s += shift;
            if (s >= end) continue;
            d = std::max<Tick>(1, std::min(d, end - s));
            out.push_back(x);
        }
    }
    return out;
}

std::vector<Note> tileNotes(const std::vector<Note>& notes, const TimeMap& tm, int startBar, int bars) {
    return tile(notes, tm, startBar, bars, [](Note& n) -> Tick& { return n.start; }, [](Note& n) -> Tick& { return n.duration; });
}

bool intoNext(const SongFromSourceRequest& req) { return req.pickupPolicy == "into_next" && req.pickupTicks > 0; }

// Start bars (> 0) of every carried source cycle whose section lists `role`.
std::vector<int> carriedCycleStarts(const SongFromSourceRequest& req, TrackRole role) {
    std::vector<int> out;
    int bar = 0;
    for (const auto& s : req.sections) {
        if (s.carriesSource && lists(s, role))
            for (int k = 0; k * kSourceBars < s.bars; ++k)
                if (bar + k * kSourceBars > 0) out.push_back(bar + k * kSourceBars);
        bar += s.bars;
    }
    return out;
}

// The whole-song copy of one source track: the MG-1066 tiling in every carrying section that lists its role; with the
// MG-1067 into_next policy the tiled copies drop the pickup notes, which are then placed before every carried cycle.
std::vector<Note> sourceCopy(const Track& t, const SongFromSourceRequest& req, const TimeMap& tm) {
    const Tick srcEnd = req.source.timeMap.barToTick(kSourceBars);
    const bool into = intoNext(req);
    std::vector<Note> body;
    for (const auto& n : t.notes)
        if (!into || n.start < srcEnd - req.pickupTicks) body.push_back(n);
    std::vector<Note> out;
    int bar = 0;
    for (const auto& s : req.sections) {
        if (s.carriesSource && lists(s, t.role)) {
            auto v = tileNotes(body, tm, bar, s.bars);
            out.insert(out.end(), v.begin(), v.end());
        }
        bar += s.bars;
    }
    if (into)
        for (int cb : carriedCycleStarts(req, t.role)) {
            const Tick shift = tm.barToTick(cb) - srcEnd;
            for (auto n : t.notes)
                if (n.start >= srcEnd - req.pickupTicks) {
                    n.start += shift;
                    out.push_back(n);
                }
        }
    return out;
}

// Pickup windows [cycle start - pickupTicks, cycle start) of the into_next policy (empty otherwise).
bool inPickupWindow(const SongFromSourceRequest& req, const TimeMap& tm, TrackRole role, Tick t) {
    if (!intoNext(req)) return false;
    for (int cb : carriedCycleStarts(req, role)) {
        const Tick e = tm.barToTick(cb);
        if (t >= e - req.pickupTicks && t < e) return true;
    }
    return false;
}

std::vector<int> defaultGroups(int numerator) {
    if (numerator == 5) return {2, 3};
    if (numerator == 7) return {2, 2, 3};
    if (numerator == 9) return {2, 2, 2, 3};
    return {};
}

std::vector<Section> toSections(const std::vector<SourceSection>& in) {
    std::vector<Section> out;
    int bar = 0;
    for (const auto& s : in) {
        Section x;
        x.label = s.label;
        x.type = s.type;
        x.startBar = bar;
        x.bars = s.bars;
        x.energy = s.energy;
        out.push_back(x);
        bar += s.bars;
    }
    return out;
}

// Song skeleton shared by the composer and the repeat-only arm: time map, key, sections, tiled chords.
Composition skeleton(const Composition& source, const std::vector<SourceSection>& sections) {
    Composition c;
    c.title = source.title;
    c.timeMap = source.timeMap;
    c.key = source.key;
    c.keyDeclared = source.keyDeclared;
    c.tempoDeclared = source.tempoDeclared;
    if (const auto beats = source.metadata.find(gen::kBeatsMetadata); beats != source.metadata.end()) c.metadata.insert(*beats);  // MG-1645
    keepImportOrigin(c, source);  // MG-4036
    c.sections = toSections(sections);
    if (const auto* tuning = theory::tuningOfSong(source)) c.metadata[theory::kLowTunedMetadata] = tuning->id;  // MG-3549
    for (const auto& s : c.sections) {
        auto ch = tile(source.chords, c.timeMap, s.startBar, s.bars, [](ChordEvent& e) -> Tick& { return e.start; },
                       [](ChordEvent& e) -> Tick& { return e.duration; });
        c.chords.insert(c.chords.end(), ch.begin(), ch.end());
    }
    return c;
}

Track emptyLike(const Track& t) {
    Track o = t;
    o.notes.clear();
    o.controls.clear();
    return o;
}

// The first tracks are those of the source, in its order.
std::optional<Error> finish(Composition& c, const Composition& source, const std::vector<int>& fixedChannels, bool repeatChannels = false) {
    // Source tracks keep their channels; new tracks take free melodic channels (drums on the percussion channel).
    std::set<int> used(fixedChannels.begin(), fixedChannels.end());
    int repeated = 0;
    for (std::size_t i = 0; i < c.tracks.size(); ++i) {
        auto& t = c.tracks[i];
        if (i < fixedChannels.size()) continue;
        if (t.role == TrackRole::Drums || t.role == TrackRole::Percussion) {
            t.channel = kPercussionChannel;
            continue;
        }
        int ch = 0;
        while (ch < 16 && (ch == kPercussionChannel || used.count(ch))) ++ch;
        if (ch >= 16 && repeatChannels) {  // MG-3546: the same rule as CHANNELS REPEAT of a song plan
            ch = repeated % 15;                    // 0 to 14 in turn ...
            if (ch >= kPercussionChannel) ++ch;    // ... without the drum channel
            ++repeated;
        }
        if (ch >= 16)
            return Error{"score.channels_exhausted", "more than 15 melodic tracks: MIDI channels exhausted; merge tracks or export per-track files"};
        t.channel = ch;
        used.insert(t.channel);
    }
    for (auto& t : c.tracks) {
        t.id = c.allocateId();
        for (auto& n : t.notes) n.id = c.allocateId();
        t.sortEvents();
    }
    for (std::size_t i = 0; i < source.tracks.size() && i < c.tracks.size(); ++i)
        if (hasOnlyPreviewSound(source, source.tracks[i])) markPreviewSound(c, c.tracks[i]);  // MG-3552
    return std::nullopt;
}

using Key = std::tuple<Tick, Tick, int, int>;
std::multiset<Key> keysOf(const std::vector<Note>& v, Tick a, Tick b) {
    std::multiset<Key> out;
    for (const auto& n : v)
        if (n.start >= a && n.start < b) out.insert({n.start, n.duration, n.pitch, n.velocity});
    return out;
}

analysis::Finding finding(const std::string& code, const std::string& requested, const std::string& actual, const std::string& message,
                          analysis::FindingLocation loc) {
    analysis::Finding f;
    f.code = code;
    f.severity = analysis::FindingSeverity::Hard;
    f.status = analysis::FindingStatus::Violated;
    f.requested = requested;
    f.actual = actual;
    f.evidence = "notes";
    f.location = std::move(loc);
    f.message = message;
    return f;
}

std::string smfSha(const Composition& c) { return sha256Hex(midi::writeSmf(midi::compositionToSmf(c))); }
}  // namespace

Composition repeatOnly(const Composition& source, const std::vector<SourceSection>& sections) {
    Composition c = skeleton(source, sections);
    std::vector<int> channels;
    for (const auto& t : source.tracks) {
        Track o = emptyLike(t);
        for (const auto& s : c.sections) {
            auto v = tileNotes(t.notes, c.timeMap, s.startBar, s.bars);
            o.notes.insert(o.notes.end(), v.begin(), v.end());
        }
        channels.push_back(t.channel);
        c.tracks.push_back(std::move(o));
    }
    c.metadata["arrangement"] = std::string("repeat_only");
    (void)finish(c, source, channels);  // every track keeps its source channel: nothing to exhaust
    return c;
}

Result<Composition> songFromSource(const SongFromSourceRequest& req, SongFromSourceReport* report) {
    SongFromSourceReport rep;
    const Composition& src = req.source;
    if (src.totalBars() != kSourceBars) return R::fail("song_from_source.bad_source", "the source must be exactly 8 bars (it is " + std::to_string(src.totalBars()) + ")");
    const Tick srcEnd = src.timeMap.barToTick(kSourceBars);
    for (const auto& t : src.tracks)
        for (const auto& n : t.notes)
            if (n.start < 0 || n.end() > srcEnd) return R::fail("song_from_source.bad_source", "source track '" + t.name + "' has a note outside the 8 bars");
    if (src.chords.empty()) return R::fail("song_from_source.no_harmony", "the source has no chord; the song takes its harmony from the source");
    if (req.sections.empty() || req.sections.size() > 32) return R::fail("song_from_source.bad_sections", "give 1..32 sections");
    int total = 0;
    for (std::size_t i = 0; i < req.sections.size(); ++i) {
        const auto& s = req.sections[i];
        if (s.bars < 1 || s.bars > 512) return R::fail("song_from_source.bad_sections", "section '" + s.label + "' must be 1..512 bars");
        if (!(s.energy >= 0.0 && s.energy <= 1.0)) return R::fail("song_from_source.bad_sections", "section '" + s.label + "' energy must be 0..1");
        if (s.transitionIn != "none" && s.transitionIn != "fill" && s.transitionIn != "pickup")
            return R::fail("song_from_source.bad_sections", "unknown transition '" + s.transitionIn + "'");
        if (i == 0 && s.transitionIn != "none") return R::fail("song_from_source.bad_sections", "the first section cannot have a transition into it");
        total += s.bars;
    }
    if (total > 512) return R::fail("song_from_source.bad_sections", "the sections exceed 512 bars");
    if (total != req.requestedBars)
        return R::fail("song_from_source.bar_mismatch", "the sections add up to " + std::to_string(total) + " bars, not the requested " + std::to_string(req.requestedBars));
    auto preset = gen::findPreset(req.preset);
    if (!preset) return preset.error();
    // MG-1067: one meter for the whole source; no implicit meter conversion.
    const MeterChange meter = src.timeMap.meterAtBar(0);
    for (const auto& m : src.timeMap.meters())
        if (m.numerator != meter.numerator || m.denominator != meter.denominator)
            return R::fail("song_from_source.bad_source", "the source changes meter at bar " + std::to_string(m.bar + 1) + "; give a source in one meter");
    if (req.targetMeter && (req.targetMeter->first != meter.numerator || req.targetMeter->second != meter.denominator))
        return R::fail("song_from_source.meter_conversion_unsupported",
                       "the source is in " + std::to_string(meter.numerator) + "/" + std::to_string(meter.denominator) + "; converting it to " +
                           std::to_string(req.targetMeter->first) + "/" + std::to_string(req.targetMeter->second) + " is not supported");
    std::vector<int> groups;
    if (!req.additiveGroups.empty()) {
        int sum = 0;
        for (int g : req.additiveGroups) {
            if (g <= 0) return R::fail("song_from_source.bad_groups", "additive groups must be positive");
            sum += g;
        }
        if (meter.denominator != 8 || sum != meter.numerator)
            return R::fail("song_from_source.bad_groups", "additive groups must sum to the numerator of an x/8 source meter");
        groups = req.additiveGroups;
    } else if (meter.denominator == 8) {
        groups = defaultGroups(meter.numerator);
    }
    if (req.additiveHatsPerUnit != 1 && groups.empty())  // MG-3497: never silently ignored
        return R::fail("song_from_source.bad_groups", "hats_per_unit applies to the additive drums of an x/8 source only");
    if (req.pickupTicks < 0 || req.pickupTicks > src.timeMap.ticksPerBar(kSourceBars - 1))
        return R::fail("song_from_source.bad_pickup", "the pickup must be 0..one bar of ticks");
    if (req.pickupPolicy != "repeat" && req.pickupPolicy != "into_next")
        return R::fail("song_from_source.bad_pickup", "unknown pickup policy '" + req.pickupPolicy + "'");
    // MG-1067 run limits: checked between steps only, so the output never depends on time.
    auto clock = req.clockMs ? req.clockMs : [] {
        return static_cast<std::int64_t>(
            std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count());
    };
    const std::int64_t t0 = req.deadlineMs > 0 ? clock() : 0;
    int step = 0;
    auto stop = [&]() -> std::optional<Error> {
        if (req.onStep) req.onStep(step);
        ++step;
        if (req.cancel && req.cancel->cancelled()) return Error{"song_from_source.cancelled", "cancelled; no partial song is returned"};
        if (req.deadlineMs > 0 && clock() - t0 > req.deadlineMs)
            return Error{"song_from_source.timeout", "the deadline of " + std::to_string(req.deadlineMs) + " ms passed; no partial song is returned"};
        return std::nullopt;
    };

    Composition c = skeleton(src, req.sections);
    std::vector<int> channels;
    std::set<TrackRole> sourceRoles;
    // Source tracks: copied where the section carries the source and lists the role; locked ones stay locked.
    for (const auto& t : src.tracks) {
        for (const auto& sec : req.sections)  // MG-1067 check points: one per carried section of this track
            if (sec.carriesSource && lists(sec, t.role))
                if (auto e = stop()) return *e;
        Track o = emptyLike(t);
        o.notes = sourceCopy(t, req, c.timeMap);
        sourceRoles.insert(t.role);
        channels.push_back(t.channel);
        c.tracks.push_back(std::move(o));
    }
    // Generated roles: the preset roles the source lacks, per listed section, with the song engine's runner steps.
    const gen::Context ctx = gen::contextFromComposition(c);
    const auto& reg = gen::GeneratorRegistry::builtin();
    RandomStream root(req.seed);
    const gen::PadBassGuard guard{req.guardPadBass, req.oneNoteRiff};  // MG-1544
    for (const auto& rs : preset.value().roles) {
        if (sourceRoles.count(rs.role)) continue;
        if (!reg.contains(rs.strategy)) return R::fail("song.unknown_strategy", "unknown strategy '" + rs.strategy + "'");
        const auto lane = gen::roleLane(rs);
        const auto info = reg.info(rs.strategy).value();
        Track t;
        t.role = rs.role;
        t.name = rs.name.empty() ? roleName(rs.role) : rs.name;
        t.program = lane.program;
        t.engine = rs.strategy;
        std::vector<gen::PadBassSpan> spans;  // MG-1544: the engine that wrote each section
        for (std::size_t si = 0; si < c.sections.size(); ++si) {
            const auto& s = c.sections[si];
            if (!lists(req.sections[si], rs.role)) continue;
            if (auto e = stop()) return *e;
            if (rs.role == TrackRole::Drums && !groups.empty()) {
                // MG-1067: x/8 drums on the MG-1065 additive unit (eighth = unit), scaled like every generated part.
                gen::AdditiveDrumSpec spec{groups, c.timeMap.ppq() / 2, s.startBar, s.bars, req.additiveHatsPerUnit};
                auto pat = gen::additiveDrumPattern(spec, c.timeMap);
                if (!pat) return pat.error();
                for (const auto& n : gen::scaleSectionVelocity(pat.value(), s.energy)) t.notes.push_back(n);
                continue;
            }
            if (rs.role == TrackRole::Drums && meter.denominator == 8)
                rep.notes.push_back("section " + s.label + ": no additive grouping for " + std::to_string(meter.numerator) +
                                    "/8; drums use the role engine");
            auto in = gen::roleSectionInput(rs, info, ctx, s, lane, {});
            auto run = gen::runWithFallback(reg, rs.strategy, in, root.substream(t.name + "#" + std::to_string(si)));
            if (run.fallback) rep.notes.push_back(gen::describeFallback(*run.fallback, t.name, s.label));
            spans.push_back({s.label, run.fallback ? run.fallback->used : rs.strategy, s.startBar, s.bars});
            const Tick a = c.timeMap.barToTick(s.startBar), b = c.timeMap.barToTick(s.startBar + s.bars);
            for (auto n : gen::scaleSectionVelocity(run.notes, s.energy)) {
                if (n.start < a || n.start >= b) continue;
                n.duration = std::max<Tick>(1, std::min(n.duration, b - n.start));
                t.notes.push_back(n);
            }
        }
        if (guard.covers(rs.role))
            t.notes = gen::guardPadBassTrack(std::move(t.notes), {}, ctx, {t.name, t.role, lane.low, lane.high, spans}, reg, rep.padBassRepairs);
        c.tracks.push_back(std::move(t));
    }
    // Transitions: a fill replaces the unlocked Drums notes of its window; a pickup goes to the Transitions track.
    Track pickups;
    pickups.name = kTransitionsTrack;
    pickups.role = TrackRole::Other;
    pickups.program = 0;
    for (const auto& [si, w] : transitionWindows(c.timeMap, req.sections)) {
        if (!req.transitions) {  // MG-1418: transitions off, nothing generated or replaced
            rep.notes.push_back("section " + req.sections[si].label + ": " + w.kind + " left out (transitions off)");
            continue;
        }
        const auto& prev = req.sections[si - 1];
        if (auto e = stop()) return *e;
        gen::TransitionSpec ts{w.kind, c.sections[si].startBar, 4};
        auto tr = root.substream("transition#" + std::to_string(si));
        auto notes = gen::generateTransition(ts, ctx, c.key, tr);
        if (!notes) return notes.error();
        if (w.kind == "fill") {
            auto drums = std::find_if(c.tracks.begin(), c.tracks.end(), [](const Track& t) { return t.role == TrackRole::Drums; });
            if (!lists(prev, TrackRole::Drums) || drums == c.tracks.end() || drums->locked) {
                rep.notes.push_back("section " + req.sections[si].label + ": fill skipped (the previous section has no unlocked Drums)");
                continue;
            }
            drums->notes.erase(std::remove_if(drums->notes.begin(), drums->notes.end(),
                                              [&](const Note& n) { return !n.locked && n.start >= w.start && n.start < w.end; }),
                               drums->notes.end());
            for (const auto& n : notes.value()) drums->notes.push_back(n);
            rep.notes.push_back("section " + req.sections[si].label + ": fill in the last 4 beats before it");
        } else {
            for (const auto& n : notes.value()) pickups.notes.push_back(n);
            rep.notes.push_back("section " + req.sections[si].label + ": pickup in the last 4 beats before it");
        }
    }
    if (!pickups.notes.empty()) c.tracks.push_back(std::move(pickups));
    std::size_t noteCount = 0;
    for (const auto& t : c.tracks) noteCount += t.notes.size();
    if (noteCount > req.maxNotes)
        return R::fail("song_from_source.too_large", "the song needs " + std::to_string(noteCount) + " notes, above the limit of " + std::to_string(req.maxNotes));
    c.metadata["arrangement"] = std::string("song_from_source");
    c.metadata["preset"] = req.preset;
    if (guard.on) gen::storePadBassGuard(c, guard);
    if (auto e = finish(c, src, channels, req.repeatChannels)) return *e;
    const auto melodic = std::count_if(c.tracks.begin(), c.tracks.end(), [](const Track& t) { return t.channel != kPercussionChannel; });
    if (req.repeatChannels && melodic > 15)
        rep.notes.push_back(std::to_string(melodic) + " melodic tracks share 15 MIDI channels: the file is for a DAW, where each track has its own instrument");
    auto diags = validateComposition(c);
    if (hasErrors(diags)) return R::fail("song_from_source.invalid", "the song failed validation:\n" + formatDiagnostics(diags));
    const auto roles = sectionRoles(c);
    for (std::size_t i = 0; i < c.sections.size(); ++i) {
        rep.rolesPerSection.push_back({c.sections[i].label, roles[i]});
        // MG-4264: a part that the plan lists here and nobody plays
        const SourceSection& planned = req.sections[i];
        std::set<TrackRole> told;
        for (const TrackRole role : planned.roles) {
            if (!told.insert(role).second || std::find(roles[i].begin(), roles[i].end(), roleName(role)) != roles[i].end()) continue;
            const auto& generated = preset.value().roles;
            std::string why;
            if (sourceRoles.count(role) && planned.carriesSource) why = "the source has no note of it there";
            else if (sourceRoles.count(role)) why = "the part comes from the source, and the section does not carry the source";
            else if (std::any_of(generated.begin(), generated.end(), [role](const auto& r) { return r.role == role; })) why = "its engine wrote no note";
            else why = "neither the source nor the preset " + req.preset + " has this part";
            rep.notes.push_back("arrangement.role_missing: section \"" + planned.label + "\" lists " + roleName(role) + ", but no note of it sounds there: " + why);
        }
    }
    if (report) *report = rep;
    if (hasPrivateMarks(src)) markWholeSongPrivate(c);  // MG-4340
    return c;
}

std::vector<std::vector<std::string>> sectionRoles(const Composition& song) {
    std::vector<std::vector<std::string>> out;
    for (const auto& s : song.sections) {
        const Tick a = song.timeMap.barToTick(s.startBar), b = song.timeMap.barToTick(s.startBar + s.bars);
        std::set<std::string> names;
        for (const auto& t : song.tracks)
            for (const auto& n : t.notes)
                if (n.start >= a && n.start < b) {
                    names.insert(t.name == kTransitionsTrack ? std::string(kTransitionsTrack) : roleName(t.role));
                    break;
                }
        out.emplace_back(names.begin(), names.end());
    }
    return out;
}

std::vector<analysis::Finding> diagnoseArrangement(const Composition& song, const SongFromSourceRequest& req) {
    std::vector<analysis::Finding> out;
    const TimeMap& tm = song.timeMap;
    const int bars = song.totalBars();
    if (bars < req.requestedBars)
        out.push_back(finding("arrangement.truncated", std::to_string(req.requestedBars) + " bars", std::to_string(bars) + " bars",
                              "the song is shorter than requested", analysis::songLocation(song)));
    // Repeat-only: note-for-note the plain repetition of the source, with no other sounding track.
    {
        const Composition rep = repeatOnly(req.source, req.sections);
        bool same = true;
        for (const auto& t : song.tracks) {
            auto it = std::find_if(rep.tracks.begin(), rep.tracks.end(), [&](const Track& r) { return r.name == t.name; });
            if (it == rep.tracks.end()) {
                if (!t.notes.empty()) same = false;
                continue;
            }
            if (keysOf(t.notes, 0, kNoEnd) != keysOf(it->notes, 0, kNoEnd)) same = false;
        }
        if (same) out.push_back(finding("arrangement.repeat_only", "an arrangement", "the source repeated", "every track equals the plain repetition of the source",
                                        analysis::songLocation(song)));
    }
    // MG-1418: with transitions off no join is a transition window.
    const auto windows = req.transitions ? transitionWindows(tm, req.sections) : decltype(transitionWindows(tm, req.sections)){};
    auto inWindow = [&](Tick t) {
        for (const auto& [i, w] : windows)
            if (t >= w.start && t < w.end) return true;
        return false;
    };
    std::set<std::string> sourceNames;
    for (const auto& t : req.source.tracks) sourceNames.insert(t.name);
    int bar = 0;
    for (std::size_t si = 0; si < req.sections.size(); ++si) {
        const auto& rs = req.sections[si];
        const Tick a = tm.barToTick(bar), b = tm.barToTick(bar + rs.bars);
        for (std::size_t ti = 0; ti < song.tracks.size(); ++ti) {
            const auto& t = song.tracks[ti];
            if (t.name == kTransitionsTrack) continue;
            const bool fromSource = sourceNames.count(t.name) > 0;
            const bool listed = lists(rs, t.role) && (!fromSource || rs.carriesSource);
            std::vector<StableId> ids;
            bool any = false;
            for (const auto& n : t.notes)
                if (n.start >= a && n.start < b) {
                    any = true;
                    if (!inWindow(n.start) && !(fromSource && inPickupWindow(req, tm, t.role, n.start))) ids.push_back(n.id);
                }
            if (listed && !any)
                out.push_back(finding("arrangement.role_missing", roleName(t.role) + " in " + rs.label, "no note", "a listed role is silent in the section",
                                      analysis::locateNotes(song, static_cast<int>(ti), {}, a, b)));
            if (!listed && !ids.empty())
                out.push_back(finding("arrangement.role_unexpected", "no " + roleName(t.role) + " in " + rs.label, std::to_string(ids.size()) + " notes",
                                      "a role sounds in a section that does not list it", analysis::locateNotes(song, static_cast<int>(ti), ids, a, b)));
        }
        // Protected material: exact copies in every carrying section that lists the track's role.
        if (rs.carriesSource)
            for (const auto& st : req.source.tracks) {
                if (!st.locked || !lists(rs, st.role)) continue;
                const auto expected = keysOf(sourceCopy(st, req, tm), a, b);
                auto it = std::find_if(song.tracks.begin(), song.tracks.end(), [&](const Track& t) { return t.name == st.name; });
                const int ti = it == song.tracks.end() ? -1 : static_cast<int>(it - song.tracks.begin());
                bool lockedAll = true;
                if (it != song.tracks.end())
                    for (const auto& n : it->notes)
                        if (n.start >= a && n.start < b && !n.locked && !it->locked) lockedAll = false;
                if (it == song.tracks.end() || keysOf(it->notes, a, b) != expected || !lockedAll)
                    out.push_back(finding("arrangement.protected_changed", "the source copy of '" + st.name + "'", "different notes",
                                          "protected material differs from the source in " + rs.label,
                                          ti < 0 ? analysis::songLocation(song) : analysis::locateNotes(song, ti, {}, a, b)));
            }
        bar += rs.bars;
    }
    // Transition scope: every Transitions note inside a pickup window.
    for (std::size_t ti = 0; ti < song.tracks.size(); ++ti) {
        const auto& t = song.tracks[ti];
        if (t.name != kTransitionsTrack) continue;
        std::vector<StableId> ids;
        Tick lo = kNoEnd, hi = 0;
        for (const auto& n : t.notes) {
            bool ok = false;
            for (const auto& [i, w] : windows)
                if (w.kind == "pickup" && n.start >= w.start && n.end() <= w.end) ok = true;
            if (!ok) {
                ids.push_back(n.id);
                lo = std::min(lo, n.start);
                hi = std::max(hi, n.end());
            }
        }
        if (!ids.empty())
            out.push_back(finding("arrangement.transition_scope", "transition notes inside their window", std::to_string(ids.size()) + " outside",
                                  "a transition note lies outside every requested window", analysis::locateNotes(song, static_cast<int>(ti), ids, lo, hi)));
    }
    return out;
}

Result<ArmComparison> compareArms(const SongFromSourceRequest& req) {
    ArmComparison cmp;
    auto summarize = [&](const std::string& arm, const Composition& c) {
        ArmSummary s;
        s.arm = arm;
        s.sha = smfSha(c);
        s.bars = c.totalBars();
        s.rolesPerSection = sectionRoles(c);
        s.findings = static_cast<int>(diagnoseArrangement(c, req).size());
        cmp.arms.push_back(std::move(s));
    };
    auto proposed = songFromSource(req);  // validates the brief first
    if (!proposed) return proposed.error();
    summarize("repeat_only", repeatOnly(req.source, req.sections));
    gen::ComposeRequest er;
    er.preset = req.preset;
    er.seed = req.seed;
    for (const auto& s : req.sections) er.sections.push_back(gen::FormSection{s.label, s.type, s.bars, s.energy});
    auto existing = gen::composeSong(er);
    if (!existing) return existing.error();
    summarize("existing", existing.value());
    summarize("proposed", proposed.value());
    cmp.uncertainty = "structure only: no listening was done and no arm is preferred; one seed per arm, no seed search";
    return cmp;
}

}  // namespace mg::arrange
