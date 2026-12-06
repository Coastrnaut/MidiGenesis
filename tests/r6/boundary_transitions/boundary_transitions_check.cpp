// MG-766 (R6-201) core.r6_boundary_transitions: the boundary-aware transition step.
//   US1-1 planted pitched transition leads (pickup_lead, riser), seeds 1-3, boundary-aware: in every non-final section
//         whose last bar holds a note, the last note's pitch class is an approach tone of the arrival root (the nearest
//         scale pitch classes strictly above and below the root of the declared chord at the boundary) and it ends at
//         the boundary;
//   US1-2 cadence_end: no pickup at the boundary where a declared cadence ends (the lead equals the MG-760-free
//         default there), pickup at the other boundary;
//   US1-3 drum_fill: last-bar velocities non-decreasing in (start, pitch) order, never lower than default, onsets and
//         pitches equal default;
//   US1-4 the same plan, seed and mode twice: byte-identical SMF;
//   US1-5 default equals no option on the planted and the 24 R6-004 songs; no R6-004 song uses a `transition` engine,
//         so its boundary-aware output equals MG-760's rule output (no transition step applied);
//   US1-6 direct cases (final section, unknown position, empty window, no approach tone in register, duplicate
//         collision, tie rules, arrival root outside the scale, fill never lowers) and no new diagnostic on any song;
//   US1-7 mixed_leads: BASS and KEYS equal default, the contour lead meets the MG-760 closing rule, the transition lead
//         has the pickup and not the closing tone;
//   US3-4 the rule set is the three transition ids, none a seam id, disjoint from the E29 held-out guard set.
// The checks verify the step's own rule (mechanism), not musical quality: for this arm seam.closing_tonic,
// seam.closing_long_note and seam.density_step are by construction (contracts/boundary-transition.md).
// Usage: r6_boundary_transitions_check <planted songs dir> <R6-004 songs dir>
#include "mg_test_main.h"

#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/core/project.h"
#include "midigenesis/generators/math.h"
#include "midigenesis/generators/transition_generation.h"
#include "midigenesis/midi/smf.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/editor.h"
#include "midigenesis/orchestration/autonomy_loop.h"

namespace {
using namespace mg;
namespace fs = std::filesystem;

int failures = 0;
void fail(const std::string& what) {
    if (failures < 80) std::printf("FAIL %s\n", what.c_str());
    ++failures;
}
#define EXPECT(cond, what) do { if (!(cond)) fail(what); } while (0)

std::string readFile(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    std::ostringstream s;
    s << in.rdbuf();
    return s.str();
}

struct Compiled {
    bool ok = false;
    Composition comp;
    std::string smfSha;
    std::vector<std::string> codes;
};

Compiled compileWith(const std::string& source, std::uint64_t seed, std::optional<gen::EngineMode> mode) {
    Compiled r;
    auto loaded = mgl::loadPlanSource(source);
    if (!loaded.document) return r;
    mgl::CompileOptions o;
    o.seed = seed;
    if (mode) o.engineMode = *mode;
    auto c = mgl::compile(*loaded.document, o);
    for (const auto& d : c.diagnostics) r.codes.push_back(d.code);
    if (!c.composition) return r;
    r.comp = *c.composition;
    r.smfSha = sha256Hex(midi::writeSmf(midi::compositionToSmf(r.comp, midi::SmfExportVersion::V3)));
    r.ok = true;
    return r;
}

bool sameNotes(const std::vector<Note>& a, const std::vector<Note>& b) {
    if (a.size() != b.size()) return false;
    for (std::size_t i = 0; i < a.size(); ++i)
        if (a[i].start != b[i].start || a[i].duration != b[i].duration || a[i].pitch != b[i].pitch || a[i].velocity != b[i].velocity) return false;
    return true;
}

bool isTransition(const std::string& engine) {
    auto info = gen::GeneratorRegistry::builtin().info(engine);
    return info.ok() && info.value().category == "transition";
}

Tick sectionStart(const Composition& c, std::size_t si) { return c.timeMap.barToTick(c.sections[si].startBar); }
Tick sectionEnd(const Composition& c, std::size_t si) { return c.timeMap.barToTick(c.sections[si].startBar + c.sections[si].bars); }

std::vector<Note> inSpan(const std::vector<Note>& v, Tick a, Tick b) {
    std::vector<Note> out;
    for (const auto& n : v)
        if (n.start >= a && n.start < b) out.push_back(n);
    return out;
}

const Note* lastNote(const std::vector<Note>& v, Tick a, Tick b) {
    const Note* last = nullptr;
    for (const auto& n : v)
        if (n.start >= a && n.start < b && (!last || n.start > last->start || (n.start == last->start && n.pitch > last->pitch))) last = &n;
    return last;
}

// The approach pitch classes of the arrival root at tick t (declared chord there, else the tonic).
std::vector<int> approach(const Composition& c, Tick t) {
    int root = ((c.key.tonic % 12) + 12) % 12;
    for (const auto& ch : c.chords)
        if (ch.start <= t && t < ch.start + ch.duration) root = ((ch.root % 12) + 12) % 12;
    auto scale = theory::findScale(c.key.scale);
    const auto pcs = theory::scalePitchClasses(c.key.tonic, scale.ok() ? scale.value() : theory::builtinScales().front());
    auto in = [&](int pc) { return std::find(pcs.begin(), pcs.end(), pc) != pcs.end(); };
    std::vector<int> out;
    for (int d = 1; d < 12; ++d)
        if (in((root + d) % 12)) { out.push_back((root + d) % 12); break; }
    for (int d = 1; d < 12; ++d)
        if (in((root - d + 12) % 12)) { out.push_back((root - d + 12) % 12); break; }
    return out;
}

// US1-1: pickups at every non-final section of every pitched transition track; returns the number checked.
int checkPickups(const Composition& c, const std::string& what, const std::vector<std::size_t>& skip = {}) {
    int checked = 0;
    for (const auto& t : c.tracks) {
        if (!isTransition(t.engine) || t.role == TrackRole::Drums || t.role == TrackRole::Percussion) continue;
        for (std::size_t si = 0; si + 1 < c.sections.size(); ++si) {
            if (std::find(skip.begin(), skip.end(), si) != skip.end()) continue;
            const Tick s1 = sectionEnd(c, si);
            const Tick w = std::max(sectionStart(c, si), c.timeMap.barToTick(c.timeMap.tickToBar(s1 - 1).bar));
            const Note* last = lastNote(t.notes, w, s1);
            if (!last) continue;
            ++checked;
            const auto ap = approach(c, s1);
            EXPECT(std::find(ap.begin(), ap.end(), last->pitch % 12) != ap.end(),
                   what + " " + t.name + " section " + c.sections[si].label + ": last note pc " + std::to_string(last->pitch % 12) +
                       " is an approach tone of the arrival root");
            EXPECT(last->end() == s1, what + " " + t.name + " section " + c.sections[si].label + ": held to the boundary");
        }
    }
    return checked;
}

const Track* trackNamed(const Composition& c, const std::string& name) {
    for (const auto& t : c.tracks)
        if (t.name == name) return &t;
    return nullptr;
}

Note mk(Tick start, Tick dur, int pitch, int vel = 80) {
    Note n;
    n.start = start;
    n.duration = dur;
    n.pitch = pitch;
    n.velocity = vel;
    return n;
}

void directCases() {
    gen::Context ctx;
    ctx.key = KeySignature{0, "major"};
    gen::FormCue mid;
    mid.sectionIndex = 0;
    mid.sectionCount = 2;
    const Tick end = 1920 * 2;  // two bars of 4/4; window = bar 2 [1920, 3840)
    {  // final section and unknown position: unchanged
        std::vector<Note> v = {mk(3000, 240, 64)}, v0 = v;
        gen::FormCue fin = mid;
        fin.sectionIndex = 1;
        gen::tr::applyBoundaryTransition(v, fin, ctx, 0, end, TrackRole::Lead, 48, 84);
        EXPECT(sameNotes(v, v0), "direct: final section unchanged");
        gen::FormCue unk;
        unk.sectionCount = 2;
        gen::tr::applyBoundaryTransition(v, unk, ctx, 0, end, TrackRole::Lead, 48, 84);
        EXPECT(sameNotes(v, v0), "direct: sectionIndex -1 unchanged");
    }
    {  // empty window: unchanged
        std::vector<Note> v = {mk(0, 240, 64)}, v0 = v;
        gen::tr::applyBoundaryTransition(v, mid, ctx, 0, end, TrackRole::Lead, 48, 84);
        EXPECT(sameNotes(v, v0), "direct: no note in the last bar unchanged");
    }
    {  // pickup to the nearest approach tone of the tonic C (B or D), held; earlier notes untouched
        std::vector<Note> v = {mk(0, 240, 64), mk(3360, 240, 67)};
        gen::tr::applyBoundaryTransition(v, mid, ctx, 0, end, TrackRole::Lead, 48, 84);
        EXPECT(v[0].pitch == 64 && v[0].duration == 240, "direct: earlier note untouched");
        EXPECT(v[1].pitch == 71 && v[1].duration == end - 3360, "direct: G4 -> B4 (nearest of B and D), held to the boundary");
    }
    {  // tie rules: equal starts -> the highest pitch is the last note; equal distance -> the lower candidate
        std::vector<Note> v = {mk(3360, 240, 60), mk(3360, 240, 67)};
        gen::tr::applyBoundaryTransition(v, mid, ctx, 0, end, TrackRole::Lead, 48, 84);
        EXPECT(v[0].pitch == 60 && v[1].pitch == 71, "direct: highest note at the last start moves (G4 -> B4)");
        std::vector<Note> u = {mk(3360, 240, 72)};  // C5: B4 (1 down) beats D5 (2 up)
        gen::tr::applyBoundaryTransition(u, mid, ctx, 0, end, TrackRole::Lead, 48, 84);
        EXPECT(u[0].pitch == 71, "direct: C5 -> B4 (1 down beats D5 2 up)");
        gen::Context f = ctx;  // arrival root C# (declared chord): approach D and C; from C#4 (61) both are 1 away -> C4
        ChordEvent ch;
        ch.start = end;
        ch.duration = 1920;
        ch.symbol = "C#";
        ch.root = 1;
        f.chords.push_back(ch);
        std::vector<Note> x = {mk(3360, 240, 61)};
        gen::tr::applyBoundaryTransition(x, mid, f, 0, end, TrackRole::Lead, 48, 84);
        EXPECT(x[0].pitch == 60, "direct: equal distance keeps the lower candidate (C#4 -> C4)");
    }
    {  // duplicate collision: B4 already sounds at that start -> next nearest D5
        std::vector<Note> v = {mk(3360, 240, 71), mk(3360, 240, 72)};
        gen::tr::applyBoundaryTransition(v, mid, ctx, 0, end, TrackRole::Lead, 48, 84);
        EXPECT(v[0].pitch == 71 && v[1].pitch == 74, "direct: C5 -> D5 when B4 sounds at the same start");
    }
    {  // arrival root outside the scale (C# chord in C major): nearest scale pcs around it are D and C
        gen::Context f = ctx;
        ChordEvent ch;
        ch.start = end;
        ch.duration = 1920;
        ch.symbol = "C#";
        ch.root = 1;
        f.chords.push_back(ch);
        std::vector<Note> v = {mk(3360, 240, 65)};
        gen::tr::applyBoundaryTransition(v, mid, f, 0, end, TrackRole::Lead, 48, 84);
        EXPECT(v[0].pitch == 62, "direct: root C# -> approach D or C; F4 -> D4 (3 down beats C5 7 up)");
    }
    {  // register without an approach tone: unchanged
        std::vector<Note> v = {mk(3360, 240, 64)}, v0 = v;
        gen::tr::applyBoundaryTransition(v, mid, ctx, 0, end, TrackRole::Lead, 63, 70);
        EXPECT(sameNotes(v, v0), "direct: register E4..A#4 holds no B or D -> unchanged");
    }
    {  // declared cadence ending at the boundary: pickup skipped
        gen::FormCue cad = mid;
        cad.cadences.push_back({1920 + 1440, end, "authentic", 0, {0}});
        std::vector<Note> v = {mk(3360, 240, 67)}, v0 = v;
        gen::tr::applyBoundaryTransition(v, cad, ctx, 0, end, TrackRole::Lead, 48, 84);
        EXPECT(sameNotes(v, v0), "direct: a cadence ending at the boundary skips the pickup");
    }
    {  // fill ramp: never lowers, non-decreasing in (start, pitch) order; body untouched
        std::vector<Note> v = {mk(0, 120, 36, 30), mk(1920, 120, 38, 90), mk(2400, 120, 45, 60), mk(2400, 120, 42, 100), mk(2880, 120, 41, 70)};
        gen::tr::applyBoundaryTransition(v, mid, ctx, 0, end, TrackRole::Drums, 0, 127);
        EXPECT(v[0].velocity == 30, "direct fill: body velocity untouched");
        EXPECT(v[1].velocity == 90 && v[3].velocity == 100 && v[2].velocity == 100 && v[4].velocity == 100,
               "direct fill: running maximum in (start, pitch) order (42 before 45 at the same start)");
        EXPECT(v[2].start == 2400 && v[2].pitch == 45 && v[4].pitch == 41, "direct fill: onsets and pitches unchanged");
    }
}

}  // namespace

MG_TEST_MAIN_ARGS(r6_boundary_transitions_check, int argc, char** argv) {
    if (argc != 3) {
        std::fprintf(stderr, "usage: r6_boundary_transitions_check <planted songs dir> <R6-004 songs dir>\n");
        return 2;
    }
    const fs::path planted = argv[1], r6004 = argv[2];
    const auto BA = gen::EngineMode::BoundaryAware;
    const auto DEF = gen::EngineMode::Default;

    // US3-4: the rule set
    const auto rules = gen::tr::boundaryTransitionRules();
    EXPECT((rules == std::vector<std::string>{"transition.pickup_approach", "transition.pickup_end", "transition.fill_ramp"}),
           "rule set is the three transition ids");
    EXPECT(std::none_of(rules.begin(), rules.end(), [](const std::string& r) { return r.rfind("seam.", 0) == 0; }), "no seam id");
    EXPECT(orch::objectiveGuardOverlap(rules, orch::e29HeldOutGuardIds()).empty(), "disjoint from the E29 held-out guard set");
    {
        auto withSeam = rules;
        withSeam.push_back("seam.pitch_jump");
        auto guards = orch::e29HeldOutGuardIds();
        const bool guarded = std::find(guards.begin(), guards.end(), "seam.pitch_jump") != guards.end();
        EXPECT(!guarded || orch::objectiveGuardOverlap(withSeam, guards) == std::vector<std::string>{"seam.pitch_jump"},
               "a planted seam.pitch_jump rule is reported by the overlap check");
        EXPECT(guarded, "seam.pitch_jump is in the E29 held-out guard set");
    }
    directCases();

    int compiles = 0, pickups = 0, fills = 0;
    std::vector<std::string> plantedFiles = {"pickup_lead.mgl", "drum_fill.mgl", "cadence_end.mgl", "riser.mgl", "mixed_leads.mgl"};
    bool anyChange[5] = {false, false, false, false, false};
    for (std::size_t pi = 0; pi < plantedFiles.size(); ++pi) {
        const std::string& file = plantedFiles[pi];
        const std::string src = readFile(planted / file);
        EXPECT(!src.empty(), file + ": readable");
        for (std::uint64_t seed = 1; seed <= 3; ++seed) {
            const std::string what = file + " seed " + std::to_string(seed);
            const Compiled none = compileWith(src, seed, std::nullopt), def = compileWith(src, seed, DEF), ba = compileWith(src, seed, BA),
                           ba2 = compileWith(src, seed, BA);
            compiles += 4;
            EXPECT(none.ok && def.ok && ba.ok && ba2.ok, what + ": compiles in every mode");
            if (!(none.ok && def.ok && ba.ok && ba2.ok)) continue;
            EXPECT(none.smfSha == def.smfSha, what + ": default equals no option (US1-5)");
            EXPECT(ba.smfSha == ba2.smfSha, what + ": boundary-aware deterministic (US1-4)");
            EXPECT(ba.codes == def.codes, what + ": no new diagnostic (US1-6)");
            EXPECT(ba.comp.tracks.size() == def.comp.tracks.size(), what + ": same tracks");
            if (ba.comp.tracks.size() != def.comp.tracks.size()) continue;
            for (std::size_t ti = 0; ti < ba.comp.tracks.size(); ++ti) {
                const Track &d = def.comp.tracks[ti], &b = ba.comp.tracks[ti];
                EXPECT(d.notes.size() == b.notes.size(), what + " " + d.name + ": no note added or removed");
                if (!sameNotes(d.notes, b.notes)) anyChange[pi] = true;
                const bool transition = isTransition(d.engine);
                if (!transition && d.role != TrackRole::Lead)
                    EXPECT(sameNotes(d.notes, b.notes), what + " " + d.name + ": non-lead non-transition track equals default (US1-7)");
                if (transition && (d.role == TrackRole::Drums || d.role == TrackRole::Percussion)) {  // US1-3
                    for (std::size_t si = 0; si + 1 < ba.comp.sections.size(); ++si) {
                        const Tick s1 = sectionEnd(ba.comp, si);
                        const Tick w = std::max(sectionStart(ba.comp, si), ba.comp.timeMap.barToTick(ba.comp.timeMap.tickToBar(s1 - 1).bar));
                        auto wd = inSpan(d.notes, w, s1), wb = inSpan(b.notes, w, s1);
                        EXPECT(wd.size() == wb.size(), what + ": fill window size");
                        if (wd.size() != wb.size() || wb.empty()) continue;
                        ++fills;
                        int prev = 0;
                        for (std::size_t k = 0; k < wb.size(); ++k) {
                            EXPECT(wb[k].start == wd[k].start && wb[k].pitch == wd[k].pitch, what + ": fill onsets and pitches equal default");
                            EXPECT(wb[k].velocity >= wd[k].velocity, what + ": fill never lowers a velocity");
                            EXPECT(wb[k].velocity >= prev, what + ": fill velocities non-decreasing");
                            prev = wb[k].velocity;
                        }
                    }
                }
            }
            if (file == "pickup_lead.mgl" || file == "riser.mgl" || file == "mixed_leads.mgl") pickups += checkPickups(ba.comp, what);
            if (file == "cadence_end.mgl") {  // US1-2: no pickup at the end of section A (declared cadence), pickup at B
                pickups += checkPickups(ba.comp, what, {0});
                const Track *d = trackNamed(def.comp, "LEAD"), *b = trackNamed(ba.comp, "LEAD");
                if (d && b) EXPECT(sameNotes(inSpan(d->notes, 0, sectionEnd(ba.comp, 0)), inSpan(b->notes, 0, sectionEnd(ba.comp, 0))),
                                   what + ": section A (cadence at its end) equals default");
            }
            if (file == "mixed_leads.mgl") {  // US1-7: the contour lead closes on the tonic (MG-760), the transition lead does not
                const Track* lead = trackNamed(ba.comp, "LEAD");
                for (std::size_t si = 0; lead && si < ba.comp.sections.size(); ++si) {
                    const Tick s1 = sectionEnd(ba.comp, si);
                    if (const Note* l = lastNote(lead->notes, sectionStart(ba.comp, si), s1)) {
                        EXPECT(l->pitch % 12 == 0 && l->end() == s1, what + ": contour lead closes on the tonic (MG-760 rule)");
                    }
                }
            }
        }
    }
    EXPECT(anyChange[0] && anyChange[1] && anyChange[3] && anyChange[4], "the step changes pickup_lead, drum_fill, riser and mixed_leads");
    EXPECT(pickups >= 18, "pickups checked in at least 18 sections (got " + std::to_string(pickups) + ")");
    EXPECT(fills >= 6, "fills checked in at least 6 boundaries (got " + std::to_string(fills) + ")");

    // US1-5: R6-004 songs hold no transition engine; default identity; boundary-aware equals the MG-760 rule output.
    std::vector<fs::path> mains;
    for (const auto& e : fs::directory_iterator(r6004))
        if (e.path().extension() == ".mgl") mains.push_back(e.path());
    std::sort(mains.begin(), mains.end());
    EXPECT(mains.size() == 24, "24 R6-004 songs (got " + std::to_string(mains.size()) + ")");
    for (const auto& m : mains) {
        const std::string src = readFile(m);
        for (std::uint64_t seed = 1; seed <= 3; ++seed) {
            const std::string what = m.filename().string() + " seed " + std::to_string(seed);
            const Compiled none = compileWith(src, seed, std::nullopt), def = compileWith(src, seed, DEF), ba = compileWith(src, seed, BA);
            compiles += 3;
            EXPECT(none.ok && def.ok && ba.ok, what + ": compiles");
            if (!(none.ok && def.ok && ba.ok)) continue;
            EXPECT(none.smfSha == def.smfSha, what + ": default equals no option");
            EXPECT(ba.codes == def.codes, what + ": no new diagnostic");
            for (const auto& t : ba.comp.tracks) {
                EXPECT(!isTransition(t.engine), what + ": track " + t.name + " uses no transition engine");
                if (t.role != TrackRole::Lead) {
                    const Track* d = trackNamed(def.comp, t.name);
                    EXPECT(d && sameNotes(d->notes, t.notes), what + ": non-lead track " + t.name + " equals default (no transition step)");
                }
            }
        }
    }

    if (failures) {
        std::printf("r6_boundary_transitions_check: %d failure(s)\n", failures);
        return 1;
    }
    std::printf("r6_boundary_transitions_check: OK (%d compiles, %d pickups, %d fills, %zu R6-004 songs)\n", compiles, pickups, fills, mains.size());
    return 0;
}
