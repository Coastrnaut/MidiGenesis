// MGL decompiler (MG-158). Contract: specs/158-mg-158-mgl-decompiler/contracts/decompiler.md and mgl-ast-v1.md §9.7.
// Composition -> plan: time map, key, tiled sections (fillers for gaps and tail), per-section harmony, engine-less tracks and
// one exact-note PATCH per track. Every item MGL v1 cannot carry is counted and reported once per kind.
#include "midigenesis/core/private_marks.h"
#include "midigenesis/mgl/decompiler.h"

#include <algorithm>
#include <cctype>
#include <charconv>
#include <cmath>
#include <map>
#include <numeric>
#include <set>
#include <sstream>

#include "midigenesis/generators/song.h"
#include "midigenesis/midi/smf.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/editor.h"
#include "midigenesis/mgl/lexer.h"
#include "midigenesis/mgl/patch.h"
#include "midigenesis/mgl/semantic.h"
#include "midigenesis/mgl/timeline.h"
#include "midigenesis/theory/theory.h"
#include "plan_values.h"

namespace mg::mgl {
namespace {

struct Counter {
    std::size_t count = 0;
    std::string firstPath;
    void add(const std::string& path) {
        if (count++ == 0) firstPath = path;
    }
};

struct Kind {
    const char* code;
    Severity severity;
    const char* what;
    const char* hint;
};
// Report order (one diagnostic per kind).
const Kind kKinds[] = {
    {"mgl.decompile.unrepresentable", Severity::Warning, "value(s) MGL cannot represent exactly were dropped", "see the MGL limits (tempo, duration terms, names)"},
    {"mgl.decompile.sections", Severity::Warning, "overlapping or empty section(s); the plan uses one section ALL", "make sections contiguous to keep them"},
    {"mgl.decompile.chord", Severity::Warning, "chord(s) could not be placed as per-bar harmony; the harmony was dropped", "chords must split bars equally, use MGL chord symbols and cover every bar of a section"},
    {"mgl.decompile.pressure", Severity::Warning, "channel or polyphonic pressure event(s) are not carried by the plan and were dropped", "convert pressure to a CC if it matters"},
    {"mgl.decompile.program_change", Severity::Warning, "program change(s) other than the track program at tick 0 were dropped", "split the track per program"},
    // MG-665: overlapping notes are kept in overflow lane tracks; the message lists the lanes (built in the report loop).
    {"mgl.decompile.overlap", Severity::Note, "same-pitch overlapping note(s) were moved to overflow lane track(s)",
     "each lane keeps the instrument and role of its track; shorten the earlier note to merge them"},
    // MG-3764: without overflow lanes (`mgl decompile` default) same-pitch overlaps stay on their track.
    {"mgl.decompile.overlap_trimmed", Severity::Warning,
     "same-pitch overlapping note(s) were shortened to end where the next note of that pitch starts",
     "use --overlap-lanes to keep them on separate <track>_overlap tracks"},
    {"mgl.decompile.overlap_merged", Severity::Warning, "note(s) starting with another note of the same pitch were left out",
     "use --overlap-lanes to keep them on separate <track>_overlap tracks"},
    {"mgl.decompile.duplicate_control", Severity::Warning, "duplicate controller or pitch-bend event(s) at the same tick were dropped (the last one is kept)", ""},
    {"mgl.decompile.lock", Severity::Note, "lock(s) are not carried by the plan (MGL v1 plans have no track, section or note locks)", "re-lock after compiling"},
    {"mgl.decompile.motif", Severity::Note, "motif definition(s) or motif tag(s) are not carried by the plan", ""},
    {"mgl.decompile.key_change", Severity::Note, "key change(s) are not carried by the plan", "use harmony MODULATE for chord spelling"},
    {"mgl.decompile.mute_solo", Severity::Note, "mute/solo flag(s) are not carried by the plan", ""},
    {"mgl.decompile.engine", Severity::Note, "recorded engine(s) are not re-run; their notes are kept exactly", "add ENGINE to regenerate a track"},
    {"mgl.decompile.metadata", Severity::Note, "metadata entr(ies) are not carried by the plan", ""},
    {"mgl.decompile.chord_split", Severity::Note, "chord(s) spanning bar lines were split per bar", ""},
    {"mgl.decompile.rename", Severity::Note, "name(s) were changed into valid, unique MGL identifiers", ""},
    {"mgl.decompile.section_fill", Severity::Note, "filler section(s) were added for gaps, the tail or the whole piece", ""},
};

std::string idx(const char* kind, std::size_t i) { return std::string("/") + kind + "/" + std::to_string(i); }

std::string articulationName(Articulation a) {
    static const char* names[] = {"normal", "staccato", "legato", "accent", "tenuto", "marcato"};
    return names[static_cast<int>(a)];
}

int barsToCover(const TimeMap& tm, Tick end) {
    if (end <= 0) return 0;
    const auto pos = tm.tickToBar(end);
    return pos.bar + (pos.tickInBar > 0 ? 1 : 0);
}

struct PlanSection {
    std::string name;
    int start = 0;  // score bar
    int bars = 0;
    long original = -1;
};

}  // namespace

static DecompileResult decompileImpl(const Composition& c, const DecompileOptions& options) {
    DecompileResult out;
    std::map<std::string, Counter> counters;
    auto count = [&](const char* code, const std::string& path) { counters[code].add(path); };
    const TimeMap& tm = c.timeMap;
    const int ppq = tm.ppq();
    Document d;
    if (!c.title.empty()) {
        if (c.title.size() <= kMaxTitleBytes && isValidUtf8(c.title)) d.title = c.title;
        else count("mgl.decompile.unrepresentable", "/title");
    }
    if (ppq != kDefaultPpq) d.ppq = ppq;

    // key
    {
        const std::string tonic = theory::spellPitchClass(c.key.tonic, theory::keyPrefersFlats(c.key.tonic, c.key.scale));
        if (isEnumWord(c.key.scale) && theory::findScale(c.key.scale) && isPitchClassName(tonic)) d.key = KeySpec{tonic, c.key.scale, {}};
        else count("mgl.decompile.unrepresentable", "/key");
    }
    for (std::size_t i = 0; i < c.keyChanges.size(); ++i) count("mgl.decompile.key_change", idx("keyChanges", i));
    for (std::size_t i = 0; i < c.motifs.size(); ++i) count("mgl.decompile.motif", idx("motifs", i));
    if (!c.metadata.empty())
        for (std::size_t i = 0; i < c.metadata.size(); ++i) count("mgl.decompile.metadata", "/metadata");

    // extent of the piece in score bars
    Tick lastTick = 0;
    for (const auto& t : c.tracks) {
        for (const auto& n : t.notes) lastTick = std::max(lastTick, n.end());
        for (const auto& e : t.controls) lastTick = std::max(lastTick, e.tick + 1);
    }
    for (const auto& ch : c.chords) lastTick = std::max(lastTick, ch.start + ch.duration);
    int totalBars = std::max(1, barsToCover(tm, lastTick));
    for (const auto& s : c.sections) totalBars = std::max(totalBars, s.startBar + s.bars);

    // MG-2628: a pickup bar 0 is read back as PICKUP (plan bar = score bar) when a PICKUP rebuilds exactly the same
    // meter map and nothing in bar 0 needs a section; any other score keeps the old mapping (plan bar = score bar + 1).
    const bool pickup = [&] {
        const auto& ms = tm.meters();
        if (!options.readPickup || ms.size() < 2 || ms[0].bar != 0 || ms[1].bar != 1 || totalBars < 2) return false;
        const Tick bar0 = tm.barToTick(1);
        if (bar0 <= 0 || bar0 >= tm.barToTick(2) - bar0) return false;
        for (const auto& s : c.sections)
            if (s.startBar <= 0) return false;
        for (const auto& ch : c.chords)
            if (ch.start < bar0) return false;
        auto len = encodeDuration(bar0, ppq);
        if (!len) return false;
        Document probe;
        if (ppq != kDefaultPpq) probe.ppq = ppq;
        probe.pickup = *len;
        for (std::size_t i = 1; i < ms.size(); ++i) {
            MeterStmt m;
            m.numerator = ms[i].numerator;
            m.denominator = ms[i].denominator;
            if (i > 1) m.bar = ms[i].bar;
            probe.meters.push_back(m);
        }
        SectionStmt one;
        one.name = "P";
        one.bars = totalBars - 1;
        probe.sections.push_back(one);
        auto built = buildTimeline(probe);
        if (!built.ok()) return false;
        const TimeMap rebuiltMap = built.timeline->timeMap();  // keep the map alive: meters() is a reference into it
        const auto& rebuilt = rebuiltMap.meters();
        if (rebuilt.size() != ms.size()) return false;
        for (std::size_t i = 0; i < ms.size(); ++i)
            if (rebuilt[i].bar != ms[i].bar || rebuilt[i].numerator != ms[i].numerator || rebuilt[i].denominator != ms[i].denominator) return false;
        return true;
    }();
    const int firstBar = pickup ? 1 : 0;  // first score bar that a plan section covers

    // meters
    if (pickup) d.pickup = encodeDuration(tm.barToTick(1), ppq);
    for (std::size_t i = pickup ? 1 : 0; i < tm.meters().size(); ++i) {
        const auto& m = tm.meters()[i];
        MeterStmt ms;
        ms.numerator = m.numerator;
        ms.denominator = m.denominator;
        if (pickup) {
            if (i > 1) ms.bar = m.bar;
        } else if (m.bar > 0) {
            ms.bar = m.bar + 1;
        }
        d.meters.push_back(ms);
    }

    // names
    Names sectionNames, trackNames;
    auto noteRename = [&](bool renamed, const std::string& path) {
        if (renamed) count("mgl.decompile.rename", path);
    };
    out.sectionNames.resize(c.sections.size());
    for (std::size_t i = 0; i < c.sections.size(); ++i) {
        bool renamed = false;
        out.sectionNames[i] = sectionNames.make(c.sections[i].label, "S_", i, renamed);
        noteRename(renamed, idx("sections", i) + "/label");
    }
    out.trackNames.resize(c.tracks.size());
    for (std::size_t i = 0; i < c.tracks.size(); ++i) {
        bool renamed = false;
        out.trackNames[i] = trackNames.make(c.tracks[i].name, "T_", i, renamed);
        noteRename(renamed, idx("tracks", i) + "/name");
    }

    // sections: tile from score bar 0
    std::vector<PlanSection> plan;
    {
        std::vector<std::size_t> order(c.sections.size());
        std::iota(order.begin(), order.end(), 0);
        std::stable_sort(order.begin(), order.end(), [&](std::size_t a, std::size_t b) { return c.sections[a].startBar < c.sections[b].startBar; });
        bool valid = true;
        int pos = firstBar;
        for (std::size_t k : order) {
            const auto& s = c.sections[k];
            if (s.bars <= 0 || s.startBar < pos) { valid = false; count("mgl.decompile.sections", idx("sections", k)); }
            pos = std::max(pos, s.startBar + std::max(s.bars, 0));
        }
        auto filler = [&](const std::string& base, int start, int bars) {
            bool renamed = false;
            PlanSection p{sectionNames.make(base, "S_", 0, renamed), start, bars, -1};
            out.fillerSections.push_back(p.name);
            count("mgl.decompile.section_fill", "/sections");
            plan.push_back(p);
        };
        if (!valid || c.sections.empty()) {
            if (!valid) {
                out.sectionNames.assign(c.sections.size(), std::string());
                sectionNames = Names();
            }
            filler("ALL", firstBar, totalBars - firstBar);
        } else {
            int gap = 0;
            pos = firstBar;
            for (std::size_t k : order) {
                const auto& s = c.sections[k];
                if (s.startBar > pos) filler("GAP_" + std::to_string(++gap), pos, s.startBar - pos);
                plan.push_back(PlanSection{out.sectionNames[k], s.startBar, s.bars, static_cast<long>(k)});
                pos = s.startBar + s.bars;
            }
            if (pos < totalBars) filler("TAIL", pos, totalBars - pos);
        }
        for (std::size_t i = 0; i < c.sections.size(); ++i)
            if (c.sections[i].locked) count("mgl.decompile.lock", idx("sections", i));
    }

    for (const auto& p : plan) {
        SectionStmt s;
        s.name = p.name;
        s.bars = p.bars;
        if (p.original >= 0) {
            const Section& src = c.sections[static_cast<std::size_t>(p.original)];
            if (!src.type.empty() && src.type != "custom") {
                if (isEnumWord(src.type)) s.type = src.type;
                else count("mgl.decompile.unrepresentable", idx("sections", static_cast<std::size_t>(p.original)) + "/type");
            }
            if (src.energy >= 0.0 && src.energy <= 1.0) s.energy = src.energy;
            else count("mgl.decompile.unrepresentable", idx("sections", static_cast<std::size_t>(p.original)) + "/energy");
            if (src.tension >= 0.0 && src.tension <= 1.0) s.tension = src.tension;
            else count("mgl.decompile.unrepresentable", idx("sections", static_cast<std::size_t>(p.original)) + "/tension");
        }
        d.sections.push_back(std::move(s));
    }

    // timeline of the plan (positions of tempos and events)
    auto tlr = buildTimeline(d);
    if (!tlr.ok()) {
        out.diagnostics = tlr.diagnostics;
        return out;
    }
    const MusicalTimeline& tl = *tlr.timeline;

    // tempos
    for (std::size_t i = 0; i < tm.tempos().size(); ++i) {
        const auto& t = tm.tempos()[i];
        TempoStmt ts;
        // MG-1723: the shortest decimal (0 to 3 places) that compiles back to the same microseconds, so a 112 BPM file
        // reads TEMPO 112, not 112.00005973336519.
        const double exact = 60'000'000.0 / static_cast<double>(t.microsPerQuarter);
        bool found = false;
        for (double scale : {1.0, 10.0, 100.0, 1000.0}) {
            const double rounded = std::round(exact * scale) / scale;
            if (TempoChange::microsFromBpm(rounded) == t.microsPerQuarter) { ts.bpm = rounded; found = true; break; }
        }
        if (!found && TempoChange::microsFromBpm(exact) == t.microsPerQuarter) { ts.bpm = exact; found = true; }  // as before
        if (!found) { count("mgl.decompile.unrepresentable", idx("tempos", i)); continue; }
        if (t.tick > 0) {
            auto p = tl.tickToPosition(t.tick);
            if (!p.ok()) { count("mgl.decompile.unrepresentable", idx("tempos", i)); continue; }
            ts.at = p.value();
        }
        d.tempos.push_back(ts);
    }

    // harmony: chords cut at bar lines, one harmony per plan section
    {
        struct Piece { Tick start, end; std::size_t chord; };
        std::vector<std::vector<Piece>> bars(static_cast<std::size_t>(totalBars));
        bool ok = true;
        std::size_t bad = 0;
        std::string badPath;
        for (std::size_t k = 0; k < c.chords.size(); ++k) {
            const auto& ch = c.chords[k];
            if (ch.locked) count("mgl.decompile.lock", idx("chords", k));  // MG-155 patches cannot add notes under locked harmony
            auto parsed = theory::parseChordSymbol(ch.symbol);
            std::vector<int> a = ch.pitchClasses;
            std::sort(a.begin(), a.end());
            bool same = isChordSymbol(ch.symbol) && parsed.ok() && ch.duration > 0;
            if (same) {
                std::vector<int> b = parsed.value().pitchClasses();
                std::sort(b.begin(), b.end());
                same = parsed.value().root == ch.root && a == b && parsed.value().bass == ch.bass;
            }
            if (!same) { ok = false; if (bad++ == 0) badPath = idx("chords", k); continue; }
            const Tick end = ch.start + ch.duration;
            const int b0 = tm.tickToBar(ch.start).bar;
            int pieces = 0;
            for (int b = b0; b < totalBars && tm.barToTick(b) < end; ++b) {
                const Tick s = std::max(ch.start, tm.barToTick(b)), e = std::min(end, tm.barToTick(b + 1));
                if (e > s) { bars[static_cast<std::size_t>(b)].push_back({s, e, k}); ++pieces; }
            }
            if (pieces > 1) count("mgl.decompile.chord_split", idx("chords", k));
        }
        std::vector<HarmonyStmt> harmonies;
        std::vector<std::optional<std::string>> sectionHarmony(plan.size());
        Names harmonyNames;
        for (std::size_t si = 0; si < plan.size() && ok; ++si) {
            const auto& p = plan[si];
            int with = 0;
            for (int b = p.start; b < p.start + p.bars; ++b) with += bars[static_cast<std::size_t>(b)].empty() ? 0 : 1;
            if (with == 0) continue;
            if (with != p.bars) { ok = false; break; }
            HarmonyStmt h;
            bool renamed = false;
            h.name = harmonyNames.make(p.name + "_H", "H_", si, renamed);
            for (int b = p.start; b < p.start + p.bars && ok; ++b) {
                auto ps = bars[static_cast<std::size_t>(b)];
                std::sort(ps.begin(), ps.end(), [](const Piece& x, const Piece& y) { return x.start < y.start; });
                const Tick bs = tm.barToTick(b), be = tm.barToTick(b + 1);
                const Tick len = (be - bs) / static_cast<Tick>(ps.size());
                HarmonyBar hb;
                bool equal = len * static_cast<Tick>(ps.size()) == be - bs;
                for (std::size_t q = 0; q < ps.size() && equal; ++q)
                    equal = ps[q].start == bs + static_cast<Tick>(q) * len && ps[q].end - ps[q].start == len;
                if (equal) {
                    for (const auto& piece : ps) hb.chords.push_back(c.chords[piece.chord].symbol);
                } else {
                    // MG-1963: pieces that cover the bar without gaps but unequally (C for 3 beats, G for 1) are written
                    // on the finest equal grid of their boundaries, each symbol repeated over its parts (`C C C G`), at
                    // most 16 parts of whole ticks; anything else drops the harmony as before.
                    Tick grid = be - bs;
                    Tick at = bs;
                    for (const auto& piece : ps) {
                        if (piece.start != at || piece.end <= piece.start) { ok = false; break; }
                        grid = std::gcd(grid, piece.start - bs);
                        at = piece.end;
                    }
                    if (!ok || at != be || grid <= 0 || (be - bs) / grid > 16) { ok = false; break; }
                    for (const auto& piece : ps)
                        for (Tick part = 0; part < (piece.end - piece.start) / grid; ++part) hb.chords.push_back(c.chords[piece.chord].symbol);
                }
                h.bars.push_back(std::move(hb));
            }
            if (!ok) break;
            sectionHarmony[si] = h.name;
            harmonies.push_back(std::move(h));
        }
        if (!ok) {
            Counter& cc = counters["mgl.decompile.chord"];
            cc.count = c.chords.size();
            cc.firstPath = badPath.empty() ? std::string("/chords") : badPath;
            counters.erase("mgl.decompile.chord_split");
        } else {
            d.harmonies = std::move(harmonies);
            for (std::size_t si = 0; si < plan.size(); ++si) d.sections[si].harmony = sectionHarmony[si];
        }
    }

    // tracks and exact-note patches. MG-665: a note overlapping an earlier note of the same pitch goes to the first
    // overflow lane of its track where it fits; lanes are emitted after all original tracks.
    struct LaneNotes { std::size_t track; std::vector<PatchOp> ops; };
    std::vector<LaneNotes> lanes;
    for (std::size_t ti = 0; ti < c.tracks.size(); ++ti) {
        const Track& t = c.tracks[ti];
        const std::string tp = idx("tracks", ti);
        TrackStmt ts;
        ts.name = out.trackNames[ti];
        ts.role = roleName(t.role);
        if (t.channel >= 0 && t.channel <= 15) ts.channel = t.channel + 1;
        else count("mgl.decompile.unrepresentable", tp + "/channel");
        if (t.program >= 0 && t.program <= 127) ts.program = t.program;
        else count("mgl.decompile.unrepresentable", tp + "/program");
        if (!t.engine.empty()) count("mgl.decompile.engine", tp + "/engine");
        if (t.locked) count("mgl.decompile.lock", tp);
        if (t.muted || t.solo) count("mgl.decompile.mute_solo", tp);
        d.tracks.push_back(ts);

        struct Op { Tick tick; int order; std::size_t seq; PatchOp op; };
        std::vector<Op> ops;
        // notes: sorted; lane 0 is the track itself, same-pitch overlaps go to overflow lanes 1..k (MG-665)
        std::vector<std::size_t> order(t.notes.size());
        std::iota(order.begin(), order.end(), 0);
        std::stable_sort(order.begin(), order.end(), [&](std::size_t a, std::size_t b) {
            const Note& x = t.notes[a];
            const Note& y = t.notes[b];
            if (x.start != y.start) return x.start < y.start;
            if (x.pitch != y.pitch) return x.pitch < y.pitch;
            return x.id < y.id;
        });
        // MG-3764: without lanes, the start of the next note of the same pitch (in this order) bounds each note.
        std::vector<Tick> nextSamePitch(t.notes.size(), -1);
        if (!options.overlapLanes) {
            std::map<int, Tick> following;
            for (auto it = order.rbegin(); it != order.rend(); ++it) {
                const Note& n = t.notes[*it];
                auto f = following.find(n.pitch);
                if (f != following.end()) nextSamePitch[*it] = f->second;
                following[n.pitch] = n.start;
            }
        }
        std::vector<std::map<int, Tick>> busyUntil(1);
        const std::size_t firstLane = lanes.size();
        for (std::size_t k : order) {
            Note n = t.notes[k];
            const std::string np = tp + "/notes/" + std::to_string(k);
            if (n.locked) count("mgl.decompile.lock", np);
            if (!n.motifId.empty()) count("mgl.decompile.motif", np);
            if (const Tick next = nextSamePitch[k]; next >= 0 && next < n.end()) {
                if (next <= n.start) {
                    count("mgl.decompile.overlap_merged", np);
                    continue;
                }
                n.duration = next - n.start;
                count("mgl.decompile.overlap_trimmed", np);
            }
            auto dur = encodeDuration(n.duration, ppq);
            auto pos = tl.tickToPosition(n.start);
            if (!dur || !pos.ok() || n.pitch < 0 || n.pitch > 127 || n.velocity < 1 || n.velocity > 127 || n.start < 0) {
                count("mgl.decompile.unrepresentable", np);
                continue;
            }
            std::size_t lane = 0;
            for (; lane < busyUntil.size(); ++lane) {
                auto busy = busyUntil[lane].find(n.pitch);
                if (busy == busyUntil[lane].end() || n.start >= busy->second) break;
            }
            if (lane == busyUntil.size()) {
                busyUntil.emplace_back();
                lanes.push_back(LaneNotes{ti, {}});
            }
            busyUntil[lane][n.pitch] = n.end();
            PatchOp op;
            op.op = "note";
            op.pitch = pitchName(n.pitch);
            op.at = pos.value();
            op.length = *dur;
            op.velocity = n.velocity;
            if (n.articulation != Articulation::Normal) op.articulation = articulationName(n.articulation);
            if (lane > 0) {  // notes arrive in (start, pitch, id) order, so each lane's ops are already sorted
                count("mgl.decompile.overlap", np);
                lanes[firstLane + lane - 1].ops.push_back(std::move(op));
                continue;
            }
            ops.push_back({n.start, 0, ops.size(), std::move(op)});
        }
        // controls: CC and pitch bend; the last event per (tick, kind, controller) wins
        bool programAbsorbed = false;
        std::map<std::tuple<Tick, int, int>, std::size_t> lastOf;
        for (std::size_t k = 0; k < t.controls.size(); ++k) {
            const auto& e = t.controls[k];
            if (e.type == ControlType::ControlChange || e.type == ControlType::PitchBend)
                lastOf[{e.tick, static_cast<int>(e.type), e.type == ControlType::ControlChange ? e.a : 0}] = k;
        }
        for (std::size_t k = 0; k < t.controls.size(); ++k) {
            const auto& e = t.controls[k];
            const std::string cp = tp + "/controls/" + std::to_string(k);
            switch (e.type) {
            case ControlType::ProgramChange:
                if (!programAbsorbed && e.tick == 0 && e.a == t.program) { programAbsorbed = true; continue; }
                count("mgl.decompile.program_change", cp);
                continue;
            case ControlType::ChannelPressure:
            case ControlType::PolyPressure:
                count("mgl.decompile.pressure", cp);
                continue;
            case ControlType::ControlChange:
            case ControlType::PitchBend: break;
            }
            const bool cc = e.type == ControlType::ControlChange;
            if (lastOf[{e.tick, static_cast<int>(e.type), cc ? e.a : 0}] != k) { count("mgl.decompile.duplicate_control", cp); continue; }
            auto pos = tl.tickToPosition(e.tick);
            const bool inRange = cc ? (e.a >= 0 && e.a <= 127 && e.b >= 0 && e.b <= 127) : (e.b >= -8192 && e.b <= 8191);
            if (!pos.ok() || !inRange || e.tick < 0) { count("mgl.decompile.unrepresentable", cp); continue; }
            PatchOp op;
            op.op = cc ? "cc" : "bend";
            if (cc) op.controller = e.a;
            op.value = e.b;
            op.at = pos.value();
            ops.push_back({e.tick, 1, ops.size(), std::move(op)});
        }
        if (ops.empty()) continue;
        std::stable_sort(ops.begin(), ops.end(), [](const Op& a, const Op& b) {
            if (a.tick != b.tick) return a.tick < b.tick;
            if (a.order != b.order) return a.order < b.order;
            return a.seq < b.seq;
        });
        PatchStmt ps;
        ps.track = ts.name;
        ps.from = pickup ? 0 : 1;  // plan bars: score bar + 1, or score bar with a pickup (MG-2628)
        ps.to = pickup ? totalBars - 1 : totalBars;
        for (auto& o : ops) ps.ops.push_back(std::move(o.op));
        d.patches.push_back(std::move(ps));
    }

    // MG-665 overflow lanes: after all original tracks, same role/channel/program, notes only.
    for (auto& lane : lanes) {
        TrackStmt ls = d.tracks[lane.track];  // engine-less: name, role, channel and program only
        bool renamed = false;
        ls.name = trackNames.make(ls.name + "_overlap", "T_", lane.track, renamed);
        d.tracks.push_back(ls);
        out.overflowLanes.push_back(OverflowLane{ls.name, lane.track});
        PatchStmt ps;
        ps.track = ls.name;
        ps.from = pickup ? 0 : 1;
        ps.to = pickup ? totalBars - 1 : totalBars;
        ps.ops = std::move(lane.ops);
        d.patches.push_back(std::move(ps));
    }

    // report: one diagnostic per kind, in a fixed order
    for (const auto& k : kKinds) {
        auto it = counters.find(k.code);
        if (it == counters.end() || it->second.count == 0) continue;
        Diagnostic diag;
        diag.severity = k.severity;
        diag.code = k.code;
        diag.message = std::to_string(it->second.count) + " " + k.what;
        if (std::string(k.code) == "mgl.decompile.overlap") {
            for (std::size_t i = 0; i < out.overflowLanes.size(); ++i) diag.message += (i ? ", " : " ") + out.overflowLanes[i].name;
        }
        diag.path = it->second.firstPath;
        diag.hint = k.hint;
        out.diagnostics.push_back(std::move(diag));
    }
    const auto sem = validateSemantics(d);
    if (!sem.ok()) {
        for (const auto& x : sem.diagnostics)
            if (x.severity == Severity::Error) out.diagnostics.push_back(x);
        return out;
    }
    out.document = std::move(d);
    return out;
}

static DecompileResult decompileMidiImpl(const std::vector<std::uint8_t>& smfBytes, const DecompileOptions& options) {
    DecompileResult out;
    auto fail = [&](const Error& e) {
        Diagnostic d;
        d.code = "mgl.decompile.midi";
        d.message = "the MIDI data cannot be imported: [" + e.code + "] " + e.message;
        d.hint = "check that the file is a valid Standard MIDI File";
        out.diagnostics.push_back(std::move(d));
        return out;
    };
    auto smf = midi::readSmf(smfBytes);
    if (!smf.ok()) return fail(smf.error());
    midi::ImportReport rep;
    auto comp = midi::smfToComposition(smf.value(), rep);
    if (!comp.ok()) return fail(comp.error());
    out = decompile(comp.value(), options);
    for (const auto& w : rep.warnings) {
        Diagnostic d;
        d.severity = Severity::Note;
        d.code = "mgl.decompile.import";
        d.message = "MIDI import: [" + w.code + "] " + w.message;
        out.diagnostics.push_back(std::move(d));
    }
    return out;
}

RoundtripProjection roundtripProjection(const Composition& c) { return roundtripProjection(c, RoundtripOptions{}); }

RoundtripProjection roundtripProjection(const Composition& c, const RoundtripOptions& options) {
    RoundtripProjection p;
    const TimeMap& tm = c.timeMap;
    p.ppq = tm.ppq();
    for (const auto& t : tm.tempos()) p.tempos.emplace_back(t.tick, t.microsPerQuarter);
    for (const auto& m : tm.meters()) p.meters.emplace_back(m.bar, m.numerator, m.denominator);
    p.keyTonic = c.key.tonic;
    p.keyScale = c.key.scale;
    for (const auto& s : c.sections) p.sections.push_back({s.startBar, s.bars, s.type.empty() ? std::string("custom") : s.type, s.energy, s.tension});
    // MG-3466: every field, so two equal projections compare equal whatever order their sections were stored in.
    std::sort(p.sections.begin(), p.sections.end(), [](const auto& a, const auto& b) {
        return std::tie(a.startBar, a.bars, a.type, a.energy, a.tension) < std::tie(b.startBar, b.bars, b.type, b.energy, b.tension);
    });
    for (const auto& ch : c.chords) {
        const Tick end = ch.start + ch.duration;
        std::vector<int> pcs = ch.pitchClasses;
        std::sort(pcs.begin(), pcs.end());
        for (int b = tm.tickToBar(ch.start).bar; tm.barToTick(b) < end; ++b) {
            const Tick s = std::max(ch.start, tm.barToTick(b)), e = std::min(end, tm.barToTick(b + 1));
            if (e > s) p.chords.push_back({s, e - s, ch.symbol, ch.root, pcs, ch.bass});
        }
    }
    // MG-3466: every field, so chord pieces that share a start (overlapping chords split at a bar line) have one order.
    std::sort(p.chords.begin(), p.chords.end(), [](const auto& a, const auto& b) {
        return std::tie(a.start, a.duration, a.symbol, a.root, a.pcs, a.bass) < std::tie(b.start, b.duration, b.symbol, b.root, b.pcs, b.bass);
    });
    // MG-1963: adjacent pieces of the same chord within one bar are one piece, so a decompiled `C C C G` bar equals the
    // original C (3 beats) + G (1 beat). Both sides of every comparison go through this projection.
    {
        decltype(p.chords) merged;
        for (const auto& ch : p.chords) {
            if (!merged.empty()) {
                auto& last = merged.back();
                if (last.start + last.duration == ch.start && tm.tickToBar(last.start).bar == tm.tickToBar(ch.start).bar &&
                    last.symbol == ch.symbol && last.root == ch.root && last.pcs == ch.pcs && last.bass == ch.bass) {
                    last.duration += ch.duration;
                    continue;
                }
            }
            merged.push_back(ch);
        }
        p.chords = std::move(merged);
    }
    for (const auto& t : c.tracks) {
        RoundtripProjection::TrackRow row{static_cast<int>(t.role), t.channel, t.program, {}, {}};
        std::vector<const Note*> notes;
        for (const auto& n : t.notes) notes.push_back(&n);
        std::stable_sort(notes.begin(), notes.end(), [](const Note* a, const Note* b) {
            if (a->start != b->start) return a->start < b->start;
            if (a->pitch != b->pitch) return a->pitch < b->pitch;
            return a->id < b->id;
        });
        std::map<int, Tick> busy;
        for (const Note* n : notes) {
            auto it = busy.find(n->pitch);
            if (!options.keepOverlaps && it != busy.end() && n->start < it->second) continue;
            busy[n->pitch] = n->end();
            row.notes.push_back({n->start, n->duration, n->pitch, n->velocity, static_cast<int>(n->articulation)});
        }
        if (options.keepOverlaps)  // MG-665: every note, in a total order independent of note ids and lanes
            std::sort(row.notes.begin(), row.notes.end(), [](const auto& a, const auto& b) {
                return std::tie(a.start, a.pitch, a.duration, a.velocity, a.articulation) <
                       std::tie(b.start, b.pitch, b.duration, b.velocity, b.articulation);
            });
        std::map<std::tuple<Tick, int, int>, RoundtripProjection::ControlRow> last;
        for (const auto& e : t.controls) {
            if (e.type != ControlType::ControlChange && e.type != ControlType::PitchBend) continue;
            const bool cc = e.type == ControlType::ControlChange;
            last[{e.tick, static_cast<int>(e.type), cc ? e.a : 0}] = {e.tick, static_cast<int>(e.type), cc ? e.a : 0, e.b};
        }
        for (const auto& [k, v] : last) row.controls.push_back(v);
        p.tracks.push_back(std::move(row));
    }
    return p;
}

Composition foldOverflowLanes(const Composition& compiled, const DecompileResult& r) {
    Composition out = compiled;
    auto findTrack = [&](const std::string& name) -> long {
        for (std::size_t i = 0; i < out.tracks.size(); ++i)
            if (out.tracks[i].name == name) return static_cast<long>(i);
        return -1;
    };
    for (const auto& lane : r.overflowLanes) {
        if (lane.track >= r.trackNames.size()) continue;
        const long li = findTrack(lane.name), oi = findTrack(r.trackNames[lane.track]);
        if (li < 0 || oi < 0 || li == oi) continue;
        Track moved = std::move(out.tracks[static_cast<std::size_t>(li)]);
        out.tracks.erase(out.tracks.begin() + li);
        Track& owner = out.tracks[static_cast<std::size_t>(li < oi ? oi - 1 : oi)];
        for (auto& n : moved.notes) owner.notes.push_back(std::move(n));
        owner.sortEvents();
    }
    return out;
}

std::string RoundtripProjection::describe() const {
    std::ostringstream o;
    o << "ppq " << ppq << " key " << keyTonic << " " << keyScale << "\ntempos";
    for (const auto& [t, m] : tempos) o << " " << t << ":" << m;
    o << "\nmeters";
    for (const auto& [b, n, d] : meters) o << " " << b << ":" << n << "/" << d;
    o << "\nsections";
    for (const auto& s : sections) o << " [" << s.startBar << "+" << s.bars << " " << s.type << " " << s.energy << " " << s.tension << "]";
    o << "\nchords";
    for (const auto& ch : chords) o << " [" << ch.start << "+" << ch.duration << " " << ch.symbol << " r" << ch.root << " b" << ch.bass << "]";
    for (std::size_t i = 0; i < tracks.size(); ++i) {
        const auto& t = tracks[i];
        o << "\ntrack " << i << " role " << t.role << " ch " << t.channel << " prog " << t.program << " notes " << t.notes.size() << " controls " << t.controls.size();
        std::size_t shown = 0;
        for (const auto& n : t.notes) {
            if (shown++ == 12) { o << " ..."; break; }
            o << " (" << n.start << "," << n.duration << "," << n.pitch << "," << n.velocity << "," << n.articulation << ")";
        }
    }
    return o.str();
}

namespace {
// MG-1398: the plan of a compiled project when it still describes the song, else a result without a document.
DecompileResult planOfSong(const Composition& c, std::string_view plan) {
    DecompileResult r;
    auto loaded = loadPlanSource(plan);
    const auto seed = c.metadata.find("mgl.seed");
    if (!loaded.document || seed == c.metadata.end()) return r;
    CompileOptions o;
    const std::string& digits = seed->second;
    const auto [end, ec] = std::from_chars(digits.data(), digits.data() + digits.size(), o.seed);
    if (ec != std::errc() || end != digits.data() + digits.size()) return r;
    // MG-1544: the pad and bass guard is part of how the song was made; it is stored with the song, not in the plan.
    if (const gen::PadBassGuard guard = gen::padBassGuardOf(c); guard.on) {
        o.guardPadBass = true;
        o.oneNoteRiff = guard.oneNoteRiff;
    }
    const auto song = compile(*loaded.document, o);
    // MG-4340: marking a part private changes no music.
    if (!song.ok() || toJson(withoutPrivateMarks(*song.composition)).dump() != toJson(withoutPrivateMarks(c)).dump()) return r;  // any edit, also a name or a lock
    for (const auto& t : loaded.document->tracks) r.trackNames.push_back(t.name);
    for (const auto& s : loaded.document->sections) r.sectionNames.push_back(s.name);
    r.document = std::move(loaded.document);
    r.document->privateText = r.document->privateText || hasPrivateMarks(c);
    return r;
}
}  // namespace

// MG-166: results of the public entry points carry bounded, sanitized diagnostics.
DecompileResult decompile(const Composition& c) { return decompile(c, DecompileOptions{}); }

DecompileResult decompile(const Composition& c, const DecompileOptions& options) {
    DecompileResult r = decompileImpl(c, options);
    if (r.document) r.document->privateText = hasPrivateMarks(c);  // MG-4340
    boundDiagnostics(r.diagnostics);
    return r;
}

DecompileResult decompile(const Composition& c, std::string_view plan) { return decompile(c, plan, DecompileOptions{}); }

DecompileResult decompile(const Composition& c, std::string_view plan, const DecompileOptions& options) {
    DecompileResult r = planOfSong(c, plan);
    if (r.ok()) return r;
    r = decompile(c, options);
    Diagnostic d;
    d.severity = Severity::Note;
    d.code = "mgl.decompile.plan_not_used";
    d.message = "the project's own plan no longer gives this song; the plan below holds the exact notes instead";
    d.hint = "the song was edited, or it was compiled with --follow-chords, --drum-feel, --engine-mode or --base, which a plan does not keep";
    r.diagnostics.insert(r.diagnostics.begin(), std::move(d));
    return r;
}

DecompileResult decompileMidi(const std::vector<std::uint8_t>& smfBytes) { return decompileMidi(smfBytes, DecompileOptions{}); }

DecompileResult decompileMidi(const std::vector<std::uint8_t>& smfBytes, const DecompileOptions& options) {
    DecompileResult r = decompileMidiImpl(smfBytes, options);
    boundDiagnostics(r.diagnostics);
    return r;
}

}  // namespace mg::mgl
