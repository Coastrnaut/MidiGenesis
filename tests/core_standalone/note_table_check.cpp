// MG-3786 backlog.cap_0504.ac02_generator_output_identical_across_libm: one table of notes for every system. Each registered
// strategy at three seeds, each performance editor on one phrase, one annealing search and three whole songs give the checksums in
// tests/fixtures/portable_math/note_table_v<N>.tsv, on Windows, Linux and macOS. A value never changes in place: a wanted change goes
// into the next version with its reason.
//   note_table_check TABLE                 compare
//   note_table_check --write TABLE REASON  write a new table; an existing file is never replaced
#include "mg_test_main.h"

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <map>
#include <sstream>

#include "midigenesis/core/fs.h"
#include "midigenesis/core/project.h"
#include "midigenesis/evolution/local_refinement.h"
#include "midigenesis/generators/performance_edit.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/midi/smf.h"

using namespace mg;

namespace {

using Table = std::map<std::string, std::string>;  // "kind<TAB>id<TAB>seed" -> "notes<TAB>sha256"

std::string key(const std::string& kind, const std::string& id, std::uint64_t seed) { return kind + "\t" + id + "\t" + std::to_string(seed); }
std::string value(const Result<std::vector<Note>>& r) {
    return r.ok() ? std::to_string(r.value().size()) + "\t" + gen::catalogFingerprint(r.value()) : "-1\t" + r.error().code;
}

// Sixteen notes in each of eight bars, inside the strategy's own range; drum keys for the drum editors.
std::vector<Note> phrase(const std::string& id, const gen::StrategyInput& in) {
    const int steps[] = {0, 3, 7, 10, 12, 7, 3, 2}, drums[] = {36, 42, 38, 42, 36, 42, 38, 46};
    std::vector<Note> v;
    for (int i = 0; i < 128; ++i) {
        const int pitch = gen::percussionEditor(id) ? drums[i % 8] : std::min(in.high, in.low + steps[i % 8]);
        v.push_back({static_cast<StableId>(i + 1), i * 120, 110, pitch, 60 + (i * 7) % 50});
    }
    return v;
}

const char* const kSongs[] = {
    "MGL 1\nCOMPOSITION \"One\"\nKEY D_MINOR\nTEMPO 128\nMETER 4/4\nSECTION VERSE 8 BARS { TYPE VERSE; ENERGY 0.5 }\n"
    "HARMONY main { Dm | Bb | F | C }\nTRACK LEAD { ENGINE levy_flight_melody; ROLE LEAD; REGISTER C4..C6 }\n"
    "TRACK BASS { ENGINE bass_octave; ROLE BASS; REGISTER C2..C3 }\n",
    "MGL 1\nCOMPOSITION \"Two\"\nKEY C_MAJOR\nTEMPO 96\nMETER 3/4\nSECTION VERSE 8 BARS { TYPE VERSE; ENERGY 0.6 }\n"
    "HARMONY main { C | Am | F | G }\nTRACK LEAD { ENGINE expect_implication_realization; ROLE LEAD; REGISTER C4..C6 }\n"
    "TRACK KEYS { ENGINE comp_block; ROLE PIANO; REGISTER C3..C5 }\n",
    "MGL 1\nCOMPOSITION \"Three\"\nKEY E_MINOR\nTEMPO 140\nMETER 4/4\nSECTION VERSE 8 BARS { TYPE VERSE; ENERGY 0.8 }\n"
    "HARMONY main { Em | C | G | D }\nTRACK LEAD { ENGINE shepard_ascent; ROLE LEAD; REGISTER C3..C6 }\n"
    "TRACK PAD { ENGINE fourier_contour; ROLE PAD; REGISTER C4..C6 }\n"};

std::string song(const char* text, std::uint64_t seed) {
    const auto parsed = mgl::parseText(text);
    if (!parsed.ok()) return "-1\tmgl.parse";
    mgl::CompileOptions options;
    options.seed = seed;
    const auto compiled = mgl::compile(*parsed.document, options);
    if (!compiled.ok()) return "-1\tmgl.compile";
    std::size_t notes = 0;
    for (const Track& t : compiled.composition->tracks) notes += t.notes.size();
    const auto bytes = midi::writeSmf(midi::compositionToSmf(*compiled.composition, midi::SmfExportVersion::V3));
    return std::to_string(notes) + "\t" + sha256Hex(std::string(bytes.begin(), bytes.end()));
}

// Annealing over an exact score (whole numbers over 1024), so only the search's own power and exponential decide.
std::string search(std::uint64_t seed) {
    Composition c;
    Track t;
    t.id = c.allocateId();
    t.name = "Lead";
    t.role = TrackRole::Lead;
    for (int i = 0; i < 32; ++i) t.notes.push_back({c.allocateId(), i * 240, 240, 60 + (i * 5) % 12, 90});
    c.tracks.push_back(t);
    evo::RefinementConfig cfg;
    cfg.method = evo::RefinementMethod::Annealing;
    cfg.region.track = 0;
    cfg.region.startBar = 0;
    cfg.region.bars = 4;
    cfg.iterations = 300;
    cfg.initialTemperature = 0.05;
    cfg.cooling = 0.99;
    cfg.seed = seed;
    const auto r = evo::refine(c, cfg, [](const Composition& x) {
        int bad = 0;
        for (const Note& n : x.tracks[0].notes) bad += std::abs(n.pitch - 67) + std::abs(n.velocity - 80) / 8;
        return -bad / 1024.0;
    });
    if (!r.ok()) return "-1\t" + r.error().code;
    std::string all = std::to_string(r->accepted) + ":";
    for (const auto& s : r->log) all += s.accepted ? '1' : '0';
    return std::to_string(r->best.tracks[0].notes.size()) + "\t" + sha256Hex(all + gen::catalogFingerprint(r->best.tracks[0].notes));
}

Table made() {
    Table t;
    const auto& reg = gen::GeneratorRegistry::builtin();
    for (const auto& info : reg.list(true)) {
        const auto in = gen::catalogFixtureInput(info);
        for (const std::uint64_t seed : {std::uint64_t{1}, std::uint64_t{2}, gen::kCatalogFixtureSeed})
            t[key("strategy", info.id, seed)] = value(reg.run(info.id, in, RandomStream(seed)));
        if (!gen::performanceEditor(info.id)) continue;
        RandomStream rng(1);
        t[key("editor", info.id, 1)] = value(gen::editPerformance(reg, info.id, phrase(info.id, in), in, rng, nullptr));
    }
    for (const std::uint64_t seed : {1, 2, 3}) t[key("refine", "annealing", seed)] = search(seed);
    for (const std::uint64_t n : {1, 2, 3}) t[key("song", "song" + std::to_string(n), n)] = song(kSongs[n - 1], n);
    return t;
}

int write(const std::string& path, const std::string& reason) {
    if (std::filesystem::exists(pathFromUtf8(path)) || reason.empty()) {
        std::printf("a table is written once and needs a reason\n");
        return 1;
    }
    std::ofstream out(pathFromUtf8(path), std::ios::binary);
    out << "# mg.note_table/1: kind, id, seed, notes, checksum. One table for all systems; never changed in place (MG-3786).\n# " << reason << "\n";
    for (const auto& [k, v] : made()) out << k << "\t" << v << "\n";
    return out.good() ? 0 : 1;
}

int compare(const std::string& path) {
    std::ifstream in(pathFromUtf8(path), std::ios::binary);
    Table kept;
    std::string line;
    int bad = 0;
    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.empty() || line[0] == '#') continue;
        std::istringstream f(line);
        std::string kind, id, seed, notes, sum;
        f >> kind >> id >> seed >> notes >> sum;
        if (!kept.emplace(kind + "\t" + id + "\t" + seed, notes + "\t" + sum).second) std::printf("REPEATED %s\n", line.c_str()), ++bad;
    }
    const Table now = made();
    int songs = 0;
    for (const auto& [k, v] : now) {
        const auto it = kept.find(k);
        if (it == kept.end()) std::printf("NEW %s: not in the table\n", k.c_str()), ++bad;
        else if (it->second != v) std::printf("DIFFERENT %s: %s, the table has %s\n", k.c_str(), v.c_str(), it->second.c_str()), ++bad;
        if ((k.starts_with("song") || k.starts_with("refine")) && !v.starts_with("-1")) ++songs;
    }
    for (const auto& [k, v] : kept)
        if (!now.contains(k)) std::printf("GONE %s\n", k.c_str()), ++bad;
    if (songs != 6) std::printf("a song or a search does not run\n"), ++bad;
    std::printf("note table: %zu rows, %d different\n", now.size(), bad);
    if (bad == 0) std::printf("note_table_check: OK\n");
    return bad ? 1 : 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(note_table_check, int argc, char** argv) {
    if (argc == 4 && std::string(argv[1]) == "--write") return write(argv[2], argv[3]);
    if (argc == 2) return compare(argv[1]);
    std::printf("usage: note_table_check TABLE | --write TABLE REASON\n");
    return 2;
}
