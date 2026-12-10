// MG-1066 song from an 8-bar source (see song_from_source.h). Original implementation.
#include "midigenesis/arrange/song_from_source.h"

#include <algorithm>
#include <limits>
#include <map>
#include <set>
#include <tuple>

#include "midigenesis/core/project.h"
#include "midigenesis/core/validate.h"
#include "midigenesis/generators/generators.h"
#include "midigenesis/generators/song.h"
#include "midigenesis/midi/smf.h"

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
    c.sections = toSections(sections);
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

void finish(Composition& c, const std::vector<int>& fixedChannels) {
    // Source tracks keep their channels; new tracks take free melodic channels (drums on the percussion channel).
    std::set<int> used(fixedChannels.begin(), fixedChannels.end());
    for (std::size_t i = 0; i < c.tracks.size(); ++i) {
        auto& t = c.tracks[i];
        if (i < fixedChannels.size()) continue;
        if (t.role == TrackRole::Drums || t.role == TrackRole::Percussion) {
            t.channel = kPercussionChannel;
            continue;
        }
        int ch = 0;
        while (ch < 16 && (ch == kPercussionChannel || used.count(ch))) ++ch;
        t.channel = ch < 16 ? ch : 15;
        used.insert(t.channel);
    }
    for (auto& t : c.tracks) {
        t.id = c.allocateId();
        for (auto& n : t.notes) n.id = c.allocateId();
        t.sortEvents();
    }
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
    finish(c, channels);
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

    Composition c = skeleton(src, req.sections);
    std::vector<int> channels;
    std::set<TrackRole> sourceRoles;
    // Source tracks: copied where the section carries the source and lists the role; locked ones stay locked.
    for (const auto& t : src.tracks) {
        Track o = emptyLike(t);
        for (std::size_t si = 0; si < c.sections.size(); ++si) {
            const auto& s = c.sections[si];
            if (!req.sections[si].carriesSource || !lists(req.sections[si], t.role)) continue;
            auto v = tileNotes(t.notes, c.timeMap, s.startBar, s.bars);
            o.notes.insert(o.notes.end(), v.begin(), v.end());
        }
        sourceRoles.insert(t.role);
        channels.push_back(t.channel);
        c.tracks.push_back(std::move(o));
    }
    // Generated roles: the preset roles the source lacks, per listed section, with the song engine's runner steps.
    gen::Context ctx;
    ctx.timeMap = c.timeMap;
    ctx.key = c.key;
    ctx.chords = c.chords;
    const auto& reg = gen::GeneratorRegistry::builtin();
    RandomStream root(req.seed);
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
        for (std::size_t si = 0; si < c.sections.size(); ++si) {
            const auto& s = c.sections[si];
            if (!lists(req.sections[si], rs.role)) continue;
            auto in = gen::roleSectionInput(rs, info, ctx, s, lane, {});
            auto run = gen::runWithFallback(reg, rs.strategy, in, root.substream(t.name + "#" + std::to_string(si)));
            if (run.fallback) rep.notes.push_back(gen::describeFallback(*run.fallback, t.name, s.label));
            const Tick a = c.timeMap.barToTick(s.startBar), b = c.timeMap.barToTick(s.startBar + s.bars);
            for (auto n : gen::scaleSectionVelocity(run.notes, s.energy)) {
                if (n.start < a || n.start >= b) continue;
                n.duration = std::max<Tick>(1, std::min(n.duration, b - n.start));
                t.notes.push_back(n);
            }
        }
        c.tracks.push_back(std::move(t));
    }
    // Transitions: a fill replaces the unlocked Drums notes of its window; a pickup goes to the Transitions track.
    Track pickups;
    pickups.name = kTransitionsTrack;
    pickups.role = TrackRole::Other;
    pickups.program = 0;
    for (const auto& [si, w] : transitionWindows(c.timeMap, req.sections)) {
        const auto& prev = req.sections[si - 1];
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
    c.metadata["arrangement"] = std::string("song_from_source");
    c.metadata["preset"] = req.preset;
    finish(c, channels);
    auto diags = validateComposition(c);
    if (hasErrors(diags)) return R::fail("song_from_source.invalid", "the song failed validation:\n" + formatDiagnostics(diags));
    const auto roles = sectionRoles(c);
    for (std::size_t i = 0; i < c.sections.size(); ++i) rep.rolesPerSection.push_back({c.sections[i].label, roles[i]});
    if (report) *report = rep;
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
    const auto windows = transitionWindows(tm, req.sections);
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
                    if (!inWindow(n.start)) ids.push_back(n.id);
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
                const auto expected = keysOf(tileNotes(st.notes, tm, bar, rs.bars), a, b);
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
