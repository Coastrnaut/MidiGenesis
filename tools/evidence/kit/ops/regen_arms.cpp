// MG-1062 (Round 8 F15-b): the basic and context arms of selective regeneration as kit operations regen_basic/1 and
// regen_context/1. Both build the same fixture song from the attempt's brief seed (4 bars of C major, chords C F G C, a
// 4-note lead hook in bar 1 picked from 4 fixed shapes, a locked cadence note in bar 4; no copied music), regenerate
// the lead in bars 2-3 with strategy contour_arch and the attempt's definition seed, and write the whole result as
// song.mid. They differ only in the context option: regen_context/1 sets the MG-1061 context arm and accepts the
// MG-1062 options params.motif (boolean) and params.register_low / register_high (integers); regen_basic/1 accepts no
// parameter. A refusal (for example regen.context_conflict) is a failed attempt carrying the code. Offline, Qt-free.
#include "registry.h"

#include "midigenesis/generators/edit.h"
#include "midigenesis/midi/smf.h"

#include <cstdint>
#include <string>

namespace mgevidence::kit {

namespace {

OpOutcome failed(const std::string& code, const std::string& message) {
    OpOutcome o;
    o.status = "failed";
    o.code = code;
    o.message = message;
    return o;
}

constexpr mg::Tick kBar = 1920;  // 4/4 at 480 ticks per beat

mg::ChordEvent chord(mg::Tick start, const char* symbol, int root, std::vector<int> pcs) {
    mg::ChordEvent ch;
    ch.start = start;
    ch.duration = kBar;
    ch.symbol = symbol;
    ch.root = root;
    ch.pitchClasses = std::move(pcs);
    return ch;
}

// The fixture of the clarification: hook shape = brief seed mod 4.
mg::Composition fixtureSong(const std::string& title, std::uint64_t briefSeed) {
    mg::Composition c;
    c.title = title;
    c.chords = {chord(0, "C", 0, {0, 4, 7}), chord(kBar, "F", 5, {5, 9, 0}), chord(2 * kBar, "G", 7, {7, 11, 2}),
                chord(3 * kBar, "C", 0, {0, 4, 7})};
    struct H { mg::Tick start, dur; int pitch; };
    static const std::vector<std::vector<H>> shapes = {
        {{0, 480, 60}, {480, 240, 64}, {720, 240, 67}, {960, 960, 72}},
        {{0, 240, 67}, {240, 240, 65}, {480, 480, 64}, {960, 960, 60}},
        {{0, 720, 64}, {720, 240, 62}, {960, 480, 60}, {1440, 480, 67}},
        {{0, 480, 72}, {480, 480, 71}, {960, 480, 67}, {1440, 480, 64}},
    };
    mg::Track lead;
    lead.id = c.allocateId();
    lead.name = "lead";
    lead.role = mg::TrackRole::Lead;
    lead.engine = "contour_arch";
    for (const auto& h : shapes[briefSeed % shapes.size()]) {
        mg::Note n;
        n.id = c.allocateId();
        n.start = h.start;
        n.duration = h.dur;
        n.pitch = h.pitch;
        n.velocity = 90;
        lead.notes.push_back(n);
    }
    for (const auto& [start, pitch] : std::vector<std::pair<mg::Tick, int>>{{kBar, 62}, {kBar + 960, 65}, {2 * kBar, 67}}) {
        mg::Note n;
        n.id = c.allocateId();
        n.start = start;
        n.duration = 960;
        n.pitch = pitch;
        n.velocity = 80;
        lead.notes.push_back(n);
    }
    mg::Note cadence;
    cadence.id = c.allocateId();
    cadence.start = 3 * kBar;
    cadence.duration = kBar;
    cadence.pitch = 60;
    cadence.velocity = 90;
    cadence.locked = true;
    lead.notes.push_back(cadence);
    c.tracks.push_back(lead);
    return c;
}

OpOutcome runArm(const OpContext& c, bool context) {
    mg::edit::RegenSpec spec;
    for (const auto& [k, v] : c.params.asObject()) {
        if (!context) return failed("evidence.kit.param", "regen_basic has no parameter " + k);
        if (k == "motif") {
            if (!v.isBool()) return failed("evidence.kit.param", "motif must be a boolean");
            spec.motif = v.asBool();
        } else if (k == "register_low" || k == "register_high") {
            if (!v.isInt()) return failed("evidence.kit.param", k + " must be an integer");
            (k == "register_low" ? spec.registerLow : spec.registerHigh) = static_cast<int>(v.asInt());
        } else {
            return failed("evidence.kit.param", "regen_context has no parameter " + k);
        }
    }
    std::uint64_t briefSeed = 0;
    for (char ch : c.briefSeed)
        if (ch >= '0' && ch <= '9') briefSeed = briefSeed * 10 + static_cast<std::uint64_t>(ch - '0');
    mg::Composition song = fixtureSong(c.attemptId, briefSeed);
    spec.tracks = {song.tracks.front().id};
    spec.startBar = 1;
    spec.endBar = 3;
    spec.seed = c.seed;
    spec.contextAware = context;
    auto rep = mg::edit::regenerateRegion(song, spec);
    if (!rep.ok()) return failed(rep.error().code, rep.error().message);
    OpOutcome o;
    o.artifactName = "song.mid";
    const auto bytes = mg::midi::writeSmf(mg::midi::compositionToSmf(song));
    o.artifact.assign(bytes.begin(), bytes.end());
    return o;
}

}  // namespace

OpOutcome opRegenBasic(const OpContext& c) { return runArm(c, false); }
OpOutcome opRegenContext(const OpContext& c) { return runArm(c, true); }

}  // namespace mgevidence::kit
