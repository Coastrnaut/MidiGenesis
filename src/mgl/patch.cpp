// MGL exact note directives (MG-155). Contract: specs/155-mg-155-exact-note-directives/contracts/patch-directives.md.
// All patches are applied to a working copy; the caller's composition is replaced only when every patch succeeds.
#include "midigenesis/mgl/patch.h"

#include <algorithm>
#include <set>

#include "midigenesis/mgl/semantic.h"

namespace mg::mgl {
namespace {

struct Args { bool target, pitch, at, length, velocity, articulation, controller, value; };

// required / allowed argument sets per op
bool argsFor(const std::string& op, Args& required, Args& allowed) {
    required = Args{};
    allowed = Args{};
    if (op == "clear") { allowed.target = true; return true; }
    if (op == "note") {
        required.pitch = required.at = required.length = true;
        allowed = required;
        allowed.velocity = allowed.articulation = true;
        return true;
    }
    if (op == "velocity") { required.velocity = allowed.velocity = true; return true; }
    if (op == "articulation") { required.articulation = allowed.articulation = true; return true; }
    if (op == "cc") { required.controller = required.value = required.at = true; allowed = required; return true; }
    if (op == "bend") { required.value = required.at = true; allowed = required; return true; }
    if (op == "pressure") { required.value = required.at = true; allowed = required; allowed.pitch = true; return true; }  // MG-1393
    return false;
}

std::string opPath(std::size_t i, std::size_t k) { return "/patches/" + std::to_string(i) + "/ops/" + std::to_string(k); }

}  // namespace

std::optional<Articulation> articulationFromName(const std::string& name) {
    static const std::pair<const char*, Articulation> kNames[] = {{"normal", Articulation::Normal},   {"staccato", Articulation::Staccato},
                                                                  {"legato", Articulation::Legato},   {"accent", Articulation::Accent},
                                                                  {"tenuto", Articulation::Tenuto},   {"marcato", Articulation::Marcato}};
    for (const auto& [n, a] : kNames)
        if (name == n) return a;
    return std::nullopt;
}

std::vector<Diagnostic> checkPatches(const Document& doc) {
    DiagnosticSink sink(500);
    const int firstBar = doc.pickup ? 0 : 1;
    for (std::size_t i = 0; i < doc.patches.size(); ++i) {
        const PatchStmt& ps = doc.patches[i];
        const std::string p = "/patches/" + std::to_string(i);
        if (ps.from < firstBar || ps.to < ps.from)
            sink.error("mgl.patch.region", "patch region bars " + std::to_string(ps.from) + ".." + std::to_string(ps.to) + " is not a valid range", p, ps.loc,
                       "write BARS a..b with " + std::to_string(firstBar) + " <= a <= b");
        for (std::size_t k = 0; k < ps.ops.size(); ++k) {
            const PatchOp& o = ps.ops[k];
            const std::string op = opPath(i, k);
            Args req, allow;
            if (!argsFor(o.op, req, allow)) {
                sink.error("mgl.patch.argument", "unknown patch operation '" + o.op + "'", op, ps.loc, "use clear, note, velocity, articulation, cc, bend or pressure");
                continue;
            }
            const bool have[] = {o.target.has_value(), o.pitch.has_value(), o.at.has_value(), o.length.has_value(), o.velocity.has_value(),
                                 o.articulation.has_value(), o.controller.has_value(), o.value.has_value()};
            const bool need[] = {req.target, req.pitch, req.at, req.length, req.velocity, req.articulation, req.controller, req.value};
            const bool may[] = {allow.target, allow.pitch, allow.at, allow.length, allow.velocity, allow.articulation, allow.controller, allow.value};
            static const char* names[] = {"target", "pitch", "at", "length", "velocity", "articulation", "controller", "value"};
            std::string missing, extra;
            for (int a = 0; a < 8; ++a) {
                if (need[a] && !have[a]) missing += std::string(missing.empty() ? "" : ", ") + names[a];
                if (have[a] && !may[a]) extra += std::string(extra.empty() ? "" : ", ") + names[a];
            }
            if (!missing.empty() || !extra.empty())
                sink.error("mgl.patch.argument",
                           "patch operation '" + o.op + "'" + (missing.empty() ? "" : " is missing " + missing) + (extra.empty() ? "" : (missing.empty() ? "" : " and") + std::string(" does not take ") + extra),
                           op, ps.loc, "see the MGL patch contract for the arguments of each operation");
            auto range = [&](const std::string& field, const std::string& what, long long v, long long lo, long long hi) {
                if (v < lo || v > hi)
                    sink.error("mgl.sem.range", what + " " + std::to_string(v) + " is out of range", op + "/" + field, ps.loc,
                               "allowed: " + std::to_string(lo) + ".." + std::to_string(hi));
            };
            if (o.pitch && !pitchToMidi(*o.pitch).ok())
                sink.error("mgl.sem.range", "pitch " + *o.pitch + " is out of range", op + "/pitch", ps.loc, "MIDI 0..127 (C-1..G9)");
            if (o.velocity) range("velocity", "velocity", *o.velocity, 1, 127);
            if (o.controller) range("controller", "controller", *o.controller, 0, 127);
            if (o.value) {
                if (o.op == "bend") range("value", "pitch bend", *o.value, -8192, 8191);
                else range("value", o.op == "pressure" ? "pressure" : "controller value", *o.value, 0, 127);
            }
        }
    }
    return sink.take();
}

PatchResult applyPatches(Composition& c, const Document& doc, const MusicalTimeline& tl) {
    PatchResult out;
    Composition work = c;
    DiagnosticSink sink(500);
    auto fail = [&](const std::string& code, const std::string& message, const std::string& path, SourceLocation loc, const std::string& hint) {
        sink.error(code, message, path, loc, hint);
        out.diagnostics = sink.take();
        out.ok = false;
        return out;
    };
    for (std::size_t i = 0; i < doc.patches.size(); ++i) {
        const PatchStmt& ps = doc.patches[i];
        const std::string p = "/patches/" + std::to_string(i);
        auto tr = std::find_if(work.tracks.begin(), work.tracks.end(), [&](const Track& t) { return t.name == ps.track; });
        if (tr == work.tracks.end())
            return fail("mgl.patch.unknown_track", "the composition has no track '" + ps.track + "'", p + "/track", ps.loc, "patch an existing track by its name");
        // MG-1716: a patch that starts after the song's last bar (the composition being patched) is refused.
        if (const int bars = work.totalBars(); bars > 0 && tl.scoreBar(ps.from) >= bars) {
            const int last = tl.mglBar(bars - 1), first = tl.mglBar(0);
            return fail("mgl.patch.beyond_song",
                        "patch bars " + std::to_string(ps.from) + ".." + std::to_string(ps.to) + " start after the last bar of the song (bar " + std::to_string(last) + ")",
                        p, ps.loc, "patch bars within " + std::to_string(first) + ".." + std::to_string(last));
        }
        Track& track = *tr;
        auto rs = tl.barStart(ps.from);
        auto re = tl.barStart(ps.to + 1);
        if (!rs.ok()) return fail(rs.error().code, rs.error().message, p, ps.loc, "check the patch region");
        if (!re.ok()) return fail(re.error().code, re.error().message, p, ps.loc, "check the patch region");
        const Tick start = rs.value(), end = re.value();
        if (work.timeMap.barToTick(tl.scoreBar(ps.from)) != start || work.timeMap.barToTick(tl.scoreBar(ps.to + 1)) != end)
            return fail("mgl.patch.timeline_mismatch", "the plan timeline and the composition time map disagree on bars " + std::to_string(ps.from) + ".." + std::to_string(ps.to),
                        p, ps.loc, "use the composition's PPQ, pickup and meters in the plan");
        if (track.locked)
            return fail("mgl.patch.locked_track", "track '" + track.name + "' is locked", p + "/track", ps.loc, "unlock the track to patch it");
        for (const auto& s : work.sections) {
            if (!s.locked) continue;
            const Tick ss = work.timeMap.barToTick(s.startBar), se = work.timeMap.barToTick(s.startBar + s.bars);
            if (ss < end && se > start)
                return fail("mgl.patch.locked_section", "section '" + s.label + "' overlapping the patch region is locked", p, ps.loc,
                            "unlock the section or patch other bars");
        }
        const bool chordLocked = std::any_of(work.chords.begin(), work.chords.end(), [&](const ChordEvent& ch) {
            return ch.locked && ch.start < end && ch.start + ch.duration > start;
        });
        auto inside = [&](const Note& n) { return n.start >= start && n.end() <= end; };
        std::set<StableId> modified;
        bool regionWide = false;
        for (std::size_t k = 0; k < ps.ops.size(); ++k) {
            const PatchOp& o = ps.ops[k];
            const std::string op = opPath(i, k);
            if (o.op == "clear") {
                regionWide = true;
                const std::string target = o.target.value_or("all");
                if (target != "controls") {
                    if (chordLocked)
                        return fail("mgl.patch.locked_chord", "a locked chord overlaps the region; notes cannot be removed", op, ps.loc,
                                    "unlock the chord or limit the patch to expression edits");
                    for (const auto& n : track.notes)
                        if (n.locked && inside(n))
                            return fail("mgl.patch.locked_note", "locked note " + std::to_string(n.id) + " at tick " + std::to_string(n.start) + " would be removed", op, ps.loc,
                                        "unlock the note or patch around it");
                    const auto before = track.notes.size();
                    std::erase_if(track.notes, [&](const Note& n) { return inside(n); });
                    out.report.notesRemoved += static_cast<int>(before - track.notes.size());
                }
                if (target != "notes") {
                    const auto before = track.controls.size();
                    std::erase_if(track.controls, [&](const ControlEvent& e) { return e.tick >= start && e.tick < end; });
                    out.report.controlsRemoved += static_cast<int>(before - track.controls.size());
                }
                continue;
            }
            if (o.op == "note") {
                auto t0 = tl.positionToTick(*o.at);
                if (!t0.ok()) return fail(t0.error().code, t0.error().message, op + "/at", ps.loc, "use a position inside the region");
                auto len = tl.durationToTicks(*o.length);
                if (!len.ok()) return fail(len.error().code, len.error().message, op + "/length", ps.loc, "use a length representable at the plan PPQ");
                const Tick ns = t0.value(), ne = ns + len.value();
                if (ns < start || ne > end)
                    return fail("mgl.patch.outside_region", "note from tick " + std::to_string(ns) + " to " + std::to_string(ne) + " leaves the region [" +
                                                                std::to_string(start) + ", " + std::to_string(end) + ")", op, ps.loc,
                                "widen the region or shorten the note");
                if (chordLocked)
                    return fail("mgl.patch.locked_chord", "a locked chord overlaps the region; notes cannot be added", op, ps.loc,
                                "unlock the chord or limit the patch to expression edits");
                const int pitch = pitchToMidi(*o.pitch).value();
                for (const auto& n : track.notes)
                    if (n.pitch == pitch && n.start < ne && ns < n.end())
                        return fail("mgl.patch.overlap", "the new note overlaps note " + std::to_string(n.id) + " of the same pitch (invalid in MIDI)", op, ps.loc,
                                    "CLEAR the region first or move the note");
                Note n;
                n.id = work.allocateId();
                n.start = ns;
                n.duration = len.value();
                n.pitch = pitch;
                n.velocity = o.velocity.value_or(90);
                n.articulation = o.articulation ? articulationFromName(*o.articulation).value_or(Articulation::Normal) : Articulation::Normal;
                track.notes.push_back(n);
                ++out.report.notesAdded;
                continue;
            }
            if (o.op == "velocity" || o.op == "articulation") {
                regionWide = true;
                for (auto& n : track.notes) {
                    if (!inside(n)) continue;
                    const bool change = o.op == "velocity" ? n.velocity != *o.velocity
                                                           : n.articulation != articulationFromName(*o.articulation).value_or(Articulation::Normal);
                    if (!change) continue;
                    if (n.locked)
                        return fail("mgl.patch.locked_note", "locked note " + std::to_string(n.id) + " at tick " + std::to_string(n.start) + " would change", op, ps.loc,
                                    "unlock the note or patch around it");
                    if (o.op == "velocity") n.velocity = *o.velocity;
                    else n.articulation = *articulationFromName(*o.articulation);
                    modified.insert(n.id);
                }
                continue;
            }
            // cc / bend / pressure
            auto t0 = tl.positionToTick(*o.at);
            if (!t0.ok()) return fail(t0.error().code, t0.error().message, op + "/at", ps.loc, "use a position inside the region");
            const Tick tick = t0.value();
            if (tick < start || tick >= end)
                return fail("mgl.patch.outside_region", "event at tick " + std::to_string(tick) + " lies outside the region [" + std::to_string(start) + ", " +
                                                            std::to_string(end) + ")", op, ps.loc, "widen the region or move the event");
            ControlEvent e;
            e.tick = tick;
            if (o.op == "cc") { e.type = ControlType::ControlChange; e.a = *o.controller; e.b = *o.value; }
            else if (o.op == "bend") { e.type = ControlType::PitchBend; e.a = 0; e.b = *o.value; }
            else if (o.pitch) { e.type = ControlType::PolyPressure; e.a = pitchToMidi(*o.pitch).value(); e.b = *o.value; }
            else { e.type = ControlType::ChannelPressure; e.a = 0; e.b = *o.value; }
            auto same = std::find_if(track.controls.begin(), track.controls.end(), [&](const ControlEvent& x) {
                return x.tick == e.tick && x.type == e.type && (e.type == ControlType::PitchBend || e.type == ControlType::ChannelPressure || x.a == e.a);
            });
            if (same != track.controls.end()) { *same = e; ++out.report.controlsReplaced; }
            else { track.controls.push_back(e); ++out.report.controlsAdded; }
        }
        if (regionWide) {
            for (const auto& n : track.notes)
                if (!inside(n) && n.start < end && n.end() > start)
                    sink.warning("mgl.patch.boundary_note", "note " + std::to_string(n.id) + " crosses the region boundary and was left unchanged", p, ps.loc,
                                 "widen the region to include it");
        }
        out.report.notesModified += static_cast<int>(modified.size());
        track.sortEvents();
    }
    c = std::move(work);
    out.ok = true;
    out.diagnostics = sink.take();
    return out;
}

}  // namespace mg::mgl
