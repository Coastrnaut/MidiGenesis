// mg_evidence harmonise-compare (MG-1510): several families of chord methods on one given melody. Offline.
//
// The methods do not read the melody. Each is tried with the same seeds, and the try whose chords share the most notes
// with the melody is kept. One MIDI file per family is written with the unchanged melody and the new chords, so that
// two of them can be compared by ear. Contract: specs/1510-mg-1510-experiment-runner-mg-evidence-musician-measure-part-2/
// contracts/harmonise-compare.md.
#include "canonjson.h"
#include "cli.h"
#include "commands.h"
#include "files.h"
#include "refusals.h"

#include "midigenesis/core/score.h"
#include "midigenesis/generators/math.h"
#include "midigenesis/generators/pipeline.h"
#include "midigenesis/midi/smf.h"
#include "midigenesis/theory/theory.h"

#include <algorithm>
#include <cmath>
#include <map>
#include <set>
#include <string>
#include <vector>

namespace mgevidence {
namespace {

constexpr const char* kSchema = "mg.evidence.harmonise/1";
constexpr int kMaxBars = 64;
const std::set<std::string> kFamilies = {"progression", "tonal", "graph"};

// What one method gave: the best of its tries, or why it refused.
struct Method {
    std::string family, id;
    int seedsTried = 0;
    bool hasResult = false;
    std::uint64_t seed = 0;
    double fit = 0.0;
    std::vector<mg::Note> chords;
    std::string code, message;
};

[[noreturn]] void usage(const std::string& why) {
    throw EvidenceError(kExitUsage, "evidence.usage.argument", "harmonise-compare: " + why);
}

std::string needed(const Args& a, const std::string& name) {
    const auto value = a.value(name);
    if (!value || value->empty()) usage("--" + name + " is missing");
    return *value;
}

// A whole number from `low` to `high`; `fallback` when the option is not given.
std::int64_t number(const Args& a, const std::string& name, std::int64_t fallback, std::int64_t low, std::int64_t high) {
    const auto text = a.value(name);
    if (!text) return fallback;
    const bool digits = !text->empty() && text->size() <= 9 &&
                        std::all_of(text->begin(), text->end(), [](char c) { return c >= '0' && c <= '9'; });
    const std::int64_t value = digits ? std::stoll(*text) : -1;
    if (value < low || value > high)
        usage("--" + name + " must be a number from " + std::to_string(low) + " to " + std::to_string(high));
    return value;
}

int pitchClass(int pitch) { return ((pitch % 12) + 12) % 12; }

// The share of the melody's sounding time in which a chord note of the same name sounds, in any octave.
double fitOf(const std::vector<mg::Note>& melody, const std::vector<mg::Note>& chords) {
    mg::Tick sounding = 0, shared = 0;
    for (const auto& m : melody) {
        sounding += m.duration;
        std::vector<std::pair<mg::Tick, mg::Tick>> parts;
        for (const auto& c : chords) {
            const mg::Tick from = std::max(m.start, c.start), to = std::min(m.end(), c.end());
            if (from < to && pitchClass(c.pitch) == pitchClass(m.pitch)) parts.push_back({from, to});
        }
        std::sort(parts.begin(), parts.end());
        mg::Tick counted = m.start;  // two chord notes of one name must not count twice
        for (const auto& [from, to] : parts) {
            if (to <= counted) continue;
            shared += to - std::max(from, counted);
            counted = to;
        }
    }
    return sounding > 0 ? static_cast<double>(shared) / static_cast<double>(sounding) : 0.0;
}

// The methods that choose chords, sorted by family and id; only the named ones when `names` is not empty.
std::vector<Method> chooseMethods(const std::vector<std::string>& names) {
    std::vector<Method> methods;
    for (const auto& info : mg::gen::GeneratorRegistry::builtin().list()) {
        const bool givesChords = std::find(info.roles.begin(), info.roles.end(), mg::TrackRole::Chords) != info.roles.end();
        if (!kFamilies.count(info.category) || !givesChords) continue;
        if (!names.empty() && std::find(names.begin(), names.end(), info.id) == names.end()) continue;
        Method m;
        m.family = info.category;
        m.id = info.id;
        methods.push_back(std::move(m));
    }
    for (const auto& name : names)
        if (std::none_of(methods.begin(), methods.end(), [&](const Method& m) { return m.id == name; }))
            usage("no chord method is called " + name);
    std::sort(methods.begin(), methods.end(),
              [](const Method& a, const Method& b) { return std::tie(a.family, a.id) < std::tie(b.family, b.id); });
    return methods;
}

void needTwoFamilies(const std::vector<Method>& methods, const std::string& what) {
    std::set<std::string> families;
    for (const auto& m : methods) families.insert(m.family);
    if (families.size() < 2)
        throw EvidenceError(kExitRefused, "evidence.harmonise.one_family",
                            what + " " + std::to_string(families.size()) + " family of methods; a comparison needs two");
}

void tryMethod(Method& m, const mg::gen::Context& ctx, int bars, const std::vector<mg::Note>& melody, int seeds,
               std::uint64_t firstSeed) {
    const auto& registry = mg::gen::GeneratorRegistry::builtin();
    mg::gen::StrategyInput input = mg::gen::catalogFixtureInput(registry.info(m.id).value());  // for its pitch range
    input.ctx = ctx;
    input.role = mg::TrackRole::Chords;
    input.startBar = 0;
    input.bars = bars;
    for (int i = 0; i < seeds; ++i) {
        const std::uint64_t seed = firstSeed + static_cast<std::uint64_t>(i);
        auto chords = registry.run(m.id, input, mg::RandomStream(seed));
        ++m.seedsTried;
        if (!chords.ok()) {
            m.code = chords.error().code;
            m.message = chords.error().message;
            continue;
        }
        if (chords.value().empty()) {
            m.code = "evidence.harmonise.no_chords";
            m.message = "the method gave no notes";
            continue;
        }
        const double fit = fitOf(melody, chords.value());
        if (m.hasResult && fit <= m.fit) continue;  // of equal fits the lower seed stays
        m.hasResult = true;
        m.seed = seed;
        m.fit = fit;
        m.chords = std::move(chords.value());
    }
}

// The names of the notes that sound at the start of each bar, from the lowest up, such as "C E G".
mg::Json chordsPerBar(const std::vector<mg::Note>& chords, const mg::gen::Context& ctx, int bars) {
    const bool flats = mg::theory::keyPrefersFlats(ctx.key.tonic, ctx.key.scale);
    mg::Json rows = mg::Json::array();
    for (int bar = 0; bar < bars; ++bar) {
        const mg::Tick at = ctx.timeMap.barToTick(bar);
        std::set<int> pitches;
        for (const auto& n : chords)
            if (n.start <= at && at < n.end()) pitches.insert(n.pitch);
        std::string names;
        std::set<int> named;
        for (const int pitch : pitches)
            if (named.insert(pitchClass(pitch)).second)
                names += (names.empty() ? "" : " ") + mg::theory::spellPitchClass(pitchClass(pitch), flats);
        mg::Json row = mg::Json::object();
        row["bar"] = bar + 1;
        row["notes"] = names;
        rows.push(row);
    }
    return rows;
}

// The song with the melody track as it was and one new track of chords.
std::string midiOf(const mg::Composition& song, const mg::Track& melody, const Method& m) {
    mg::Composition out = song;
    out.tracks = {melody};
    mg::Track chords;
    chords.id = out.allocateId();
    chords.name = "Chords " + m.id;
    chords.role = mg::TrackRole::Chords;
    chords.channel = melody.channel == 0 ? 1 : 0;
    for (mg::Note n : m.chords) {
        n.id = out.allocateId();
        chords.notes.push_back(n);
    }
    chords.sortEvents();
    out.tracks.push_back(std::move(chords));
    const auto bytes = mg::midi::writeSmf(mg::midi::compositionToSmf(out));
    return std::string(bytes.begin(), bytes.end());
}

// The melody: the N-th track with notes, which must not be drums.
const mg::Track& melodyTrack(const mg::Composition& song, std::int64_t wanted) {
    std::int64_t count = 0;
    for (const auto& track : song.tracks) {
        if (track.notes.empty() || ++count != wanted) continue;
        if (track.role == mg::TrackRole::Drums || track.role == mg::TrackRole::Percussion)
            usage("track " + std::to_string(wanted) + " is a drum track, not a melody");
        return track;
    }
    usage("there is no track " + std::to_string(wanted) + " with notes; the song has " + std::to_string(count));
}

Outcome run(const Args& a) {
    const std::string songFile = needed(a, "song"), outFolder = needed(a, "out");
    if (hasSealedName(songFile) || hasSealedName(outFolder))
        throw EvidenceError(kExitRefused, "evidence.harmonise.sealed_name", "a path names the sealed set");
    needed(a, "melody-track");
    const std::int64_t trackNumber = number(a, "melody-track", 1, 1, 999);
    const int seeds = static_cast<int>(number(a, "seeds", 8, 1, 64));
    const auto firstSeed = static_cast<std::uint64_t>(number(a, "seed", 1, 0, 999999999));
    const auto named = a.lists.find("method");
    std::vector<Method> methods = chooseMethods(named == a.lists.end() ? std::vector<std::string>{} : named->second);
    needTwoFamilies(methods, "the named methods belong to");

    const fs::path out = pathFromUtf8(outFolder);
    std::error_code ec;
    if (fs::exists(out, ec) && !fs::is_empty(out, ec))
        throw EvidenceError(kExitIo, "evidence.io.exists", outFolder + " is not an empty folder");

    const auto bytes = readBytes(pathFromUtf8(songFile));
    if (!bytes) throw EvidenceError(kExitIo, "evidence.io.read", "cannot read " + songFile);
    const auto smf = mg::midi::readSmf(std::vector<std::uint8_t>(bytes->begin(), bytes->end()));
    if (!smf.ok()) throw EvidenceError(kExitIo, "evidence.io.midi", songFile + ": " + smf.error().message);
    mg::midi::ImportReport imported;
    const auto song = mg::midi::smfToComposition(smf.value(), imported);
    if (!song.ok()) throw EvidenceError(kExitIo, "evidence.io.midi", songFile + ": " + song.error().message);

    const mg::Track& melody = melodyTrack(song.value(), trackNumber);
    mg::gen::Context ctx = mg::gen::contextFromComposition(song.value());
    ctx.chords.clear();  // only methods that need no given chords can take part
    mg::Tick end = 0;
    for (const auto& n : melody.notes) end = std::max(end, n.end());
    const int bars = ctx.timeMap.tickToBar(end - 1).bar + 1;
    if (bars > kMaxBars) usage("the melody has " + std::to_string(bars) + " bars; at most 64 are allowed");

    for (auto& m : methods) tryMethod(m, ctx, bars, melody.notes, seeds, firstSeed);
    std::vector<Method> withResult;
    for (const auto& m : methods)
        if (m.hasResult) withResult.push_back(m);
    needTwoFamilies(withResult, "chords came from only");

    std::map<std::string, const Method*> best;  // per family; of equal fits the first id stays
    for (const auto& m : withResult)
        if (!best.count(m.family) || m.fit > best[m.family]->fit) best[m.family] = &m;

    mg::Json rows = mg::Json::array();
    for (const auto& m : methods) {
        mg::Json row = mg::Json::object();
        row["family"] = m.family;
        row["id"] = m.id;
        row["seeds_tried"] = m.seedsTried;
        if (m.hasResult) {
            row["seed"] = static_cast<std::int64_t>(m.seed);
            row["fit"] = std::round(m.fit * 10000.0) / 10000.0;
            row["chords"] = chordsPerBar(m.chords, ctx, bars);
            if (best[m.family]->id == m.id) row["file"] = m.family + ".mid";
        } else {
            mg::Json refused = mg::Json::object();
            refused["code"] = m.code;
            refused["message"] = m.message;
            row["refused"] = refused;
        }
        rows.push(row);
    }
    mg::Json report = mg::Json::object();
    report["schema"] = kSchema;
    report["song_sha256"] = sha256(*bytes);
    report["melody_track"] = trackNumber;
    report["bars"] = bars;
    report["seeds"] = seeds;
    report["first_seed"] = static_cast<std::int64_t>(firstSeed);
    report["note"] = "The methods do not read the melody: each was tried with the same seeds and the best fit kept, so a family "
                     "with more methods gets more tries. The fit is "
                     "the share of the melody's sounding time on chord notes; it is not a judgement of quality.";
    report["methods"] = rows;

    fs::create_directories(out, ec);
    bool written = atomicWrite(out / "report.json", dumps(report, Form::Pretty));
    for (const auto& [family, m] : best) written = atomicWrite(out / (family + ".mid"), midiOf(song.value(), melody, *m)) && written;
    if (!written) throw EvidenceError(kExitIo, "evidence.io.write", "cannot write into " + outFolder);
    return Outcome::ok(report);
}

}  // namespace

Command harmoniseCompareCommand() {
    Command c;
    c.name = "harmonise-compare";
    c.summary = "chords from several families of methods over one given melody, with their fit (MG-1510; offline)";
    c.schema = kSchema;
    c.usage = "--song SONG.mid --melody-track N --out DIR [--method ID]... [--seeds K] [--seed S] [--json]";
    c.valueOptions = {"song", "melody-track", "out", "seeds", "seed"};
    c.listOptions = {"method"};
    c.run = run;
    return c;
}

}  // namespace mgevidence
