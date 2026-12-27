// MG-1424: TUNING in a plan. Cases: realised FIXTURE (the exported file, read here byte by byte, plays the table), refused, and
// same_bytes MANIFEST (plans without TUNING export the bytes that the version corpus recorded before TUNING existed).
// Prints "tuning_table_check <case>: OK" on success.
#include "mg_test_main.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <vector>

#include "midigenesis/core/fs.h"
#include "midigenesis/core/project.h"
#include "midigenesis/export/production_midi.h"
#include "midigenesis/midi/smf.h"
#include "midigenesis/midi/tuning_table.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/format.h"
#include "midigenesis/mgl/parser.h"

using namespace mg;

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using Bytes = std::vector<std::uint8_t>;

std::string readText(const std::string& path) {
    auto b = midi::readFileBytes(path);
    return b.ok() ? std::string(b->begin(), b->end()) : std::string();
}

mgl::CompileResult play(const std::string& plan) {
    const auto parsed = mgl::parseText(plan);
    mgl::CompileResult r;
    if (!parsed.ok()) {
        r.diagnostics = parsed.diagnostics;
        return r;
    }
    return mgl::compile(*parsed.document, {});
}

Bytes exported(const Composition& c, midi::SmfExportReport* report = nullptr) {
    return midi::writeSmf(midi::compositionToSmf(c, midi::SmfExportVersion::V3, report));
}

// ---- a reader of its own: what a player hears, taken from the bytes alone ----
struct Heard {
    std::size_t track = 0;
    int channel = 0, key = 0, program = -1, volume = -1, pedal = -1;
    Tick start = 0;
    double cents = 0;       // of the bend at the start of the note
    bool bentWhileSounding = false;  // a bend after its start and before its end
    Tick lastBend = -1;
};
struct Player {
    int program = -1, volume = -1, pedal = -1, bend = 8192, rpnHigh = 127, rpnLow = 127, semitones = 2, fine = 0;
    double cents() const { return (bend - 8192) / 8192.0 * (100.0 * semitones + fine); }
};

std::vector<Heard> listen(const Bytes& file) {
    std::vector<Heard> heard;
    std::size_t at = 14, track = 0;
    while (at + 8 <= file.size()) {
        const std::size_t length = (std::size_t(file[at + 4]) << 24) | (std::size_t(file[at + 5]) << 16) | (std::size_t(file[at + 6]) << 8) | file[at + 7];
        std::size_t p = at + 8;
        const std::size_t end = p + length;
        const auto number = [&] {
            std::uint32_t v = 0;
            while (file[p] & 0x80) v = (v << 7) | (file[p++] & 0x7Fu);
            return (v << 7) | file[p++];
        };
        std::map<int, Player> players;
        std::map<std::pair<int, int>, std::size_t> sounding;  // channel, key -> index of the note
        Tick now = 0;
        int status = 0;
        while (p < end) {
            now += number();
            if (file[p] & 0x80) status = file[p++];
            if (status == 0xFF || status == 0xF0 || status == 0xF7) {
                if (status == 0xFF) ++p;
                const auto n = number();
                p += n;
                continue;
            }
            const int kind = status & 0xF0, ch = status & 0x0F, a = file[p++];
            const int b = kind == 0xC0 || kind == 0xD0 ? 0 : file[p++];
            Player& s = players[ch];
            if (kind == 0xC0) s.program = a;
            if (kind == 0xB0) {
                if (a == 7) s.volume = b;
                if (a == 64) s.pedal = b;
                if (a == 101) s.rpnHigh = b;
                if (a == 100) s.rpnLow = b;
                if (a == 6 && s.rpnHigh == 0 && s.rpnLow == 0) s.semitones = b;
                if (a == 38 && s.rpnHigh == 0 && s.rpnLow == 0) s.fine = b;
            }
            if (kind == 0xE0) {
                s.bend = a + 128 * b;
                for (const auto& [key, index] : sounding)
                    if (key.first == ch) {
                        Heard& n = heard[index];
                        if (n.lastBend > n.start && n.lastBend < now) n.bentWhileSounding = true;
                        n.lastBend = now;
                    }
            }
            if (kind == 0x90 && b > 0) {
                sounding[{ch, a}] = heard.size();
                heard.push_back({track, ch, a, s.program, s.volume, s.pedal, now, s.cents(), false, -1});
            } else if (kind == 0x80 || kind == 0x90) {
                if (const auto it = sounding.find({ch, a}); it != sounding.end()) {
                    Heard& n = heard[it->second];
                    if (n.lastBend > n.start && n.lastBend < now) n.bentWhileSounding = true;
                    sounding.erase(it);
                }
            }
        }
        at = end;
        ++track;
    }
    return heard;
}

// Cents of a sounding note above the D below or at it, in steps of 19 to the octave: the D major degrees are these steps.
double errorInCents(const Heard& n) {
    static const std::map<int, int> step{{0, 0}, {2, 3}, {4, 6}, {5, 8}, {7, 11}, {9, 14}, {11, 17}};
    const int above = ((n.key - 62) % 12 + 12) % 12;
    const auto it = step.find(above);
    if (it == step.end()) return 1e9;
    return std::abs(100.0 * above + n.cents - it->second * 1200.0 / 19.0);
}

int realised(const std::string& fixture) {
    const std::string plan = readText(fixture);
    CHECK(!plan.empty());
    const auto r = play(plan);
    if (!r.ok()) for (const auto& d : r.diagnostics) std::fprintf(stderr, "%s\n", formatDiagnostic(d).c_str());
    CHECK(r.ok());
    const Composition& song = *r.composition;
    for (const Track& t : song.tracks)
        for (const ControlEvent& e : t.controls) CHECK(e.type != ControlType::PitchBend);  // no bend is drawn in the song
    CHECK(std::any_of(r.diagnostics.begin(), r.diagnostics.end(), [](const mgl::Diagnostic& d) { return d.code == "mgl.compile.tuning_export_only"; }));

    midi::SmfExportReport report;
    const Bytes file = exported(song, &report);
    CHECK(report.tuningGaps.empty());
    CHECK(file == exported(song));
    const auto heard = listen(file);
    std::size_t notes = 0;
    for (const Track& t : song.tracks) notes += t.notes.size();
    CHECK(heard.size() == notes);

    double worst = 0;
    std::map<std::size_t, std::set<int>> channels;
    for (const Heard& n : heard) {
        const Track& t = song.tracks[n.track - 1];
        channels[n.track].insert(n.channel);
        if (t.channel == kPercussionChannel) {
            CHECK(n.channel == kPercussionChannel && n.cents == 0);
            continue;
        }
        CHECK(n.channel != kPercussionChannel);
        const double error = errorInCents(n);
        if (error > 1.0) std::fprintf(stderr, "track %zu key %d tick %lld: %.3f cents off\n", n.track, n.key, static_cast<long long>(n.start), error);
        CHECK(error <= 1.0);
        CHECK(!n.bentWhileSounding);
        CHECK(n.program == t.program);
        worst = std::max(worst, error);
    }
    std::set<int> all;
    std::size_t sum = 0;
    for (const auto& [track, set] : channels) { all.insert(set.begin(), set.end()); sum += set.size(); }
    CHECK(all.size() == sum && all.size() <= 16);  // no channel belongs to two parts
    CHECK(channels.at(2).size() >= 3);             // a chord of three degrees
    int pedalled = 0;
    const Tick bar = song.timeMap.barToTick(1);
    for (const Heard& n : heard)
        if (n.track == 2) {
            CHECK(n.volume == 90);
            const bool down = n.start >= bar && n.start < 2 * bar;
            CHECK((n.pedal == 127) == down);
            pedalled += down;
        }
    CHECK(pedalled > 0);

    // The part's own bends and its own bend range stay in force.
    Composition drawn = song;
    auto& lead = drawn.tracks[0];
    lead.controls.push_back({0, ControlType::ControlChange, 101, 0});
    lead.controls.push_back({0, ControlType::ControlChange, 100, 0});
    lead.controls.push_back({0, ControlType::ControlChange, 6, 12});
    lead.controls.push_back({2 * bar, ControlType::PitchBend, 0, 1024});  // 150 cents in a range of 12 semitones
    lead.sortEvents();
    for (const Heard& n : listen(exported(drawn)))
        if (n.track == 1) {
            Heard without = n;
            if (n.start >= 2 * bar) without.cents -= 150.0;
            CHECK(errorInCents(without) <= 1.0);
        }

    // The tuning stays with a saved song.
    const auto again = compositionFromJson(toJson(song));
    CHECK(again.ok() && exported(again.value()) == file);

    // Keyswitches of a production export sound on each channel of the part.
    auto production = mg::exporter::buildProductionSmf(song, {});
    CHECK(production.ok());
    for (const Heard& n : listen(midi::writeSmf(production->song)))
        if (song.tracks[n.track - 1].channel != kPercussionChannel) CHECK(errorInCents(n) <= 1.0);

    // A chord of more notes than there are channels: reported, never silent.
    Composition full = song;
    full.tracks.resize(2);
    for (int i = 0; i < 6; ++i) {
        Track t = full.tracks[1];
        t.name = "P" + std::to_string(i);
        t.channel = 3 + i;
        full.tracks.push_back(t);
    }
    midi::SmfExportReport crowded;
    exported(full, &crowded);
    CHECK(midi::tunedChannelsNeeded(full) > midi::kMelodicChannels);
    CHECK(!crowded.tuningGaps.empty() && crowded.tuningGaps[0].notes > 0);
    CHECK(crowded.describe().back().find("tuned by key") != std::string::npos || crowded.describe().back().find("could not be tuned") != std::string::npos);  // MG-3916: key tuning keeps most of them

    // A record that cannot be read is reported, too.
    Composition broken = song;
    broken.metadata[midi::kTuningMetadata] = "edo19 0 1 two";
    midi::SmfExportReport unread;
    Composition plain = song;
    plain.metadata.erase(midi::kTuningMetadata);
    CHECK(exported(broken, &unread) == exported(plain));
    CHECK(unread.describe().size() == unread.rewrites.size() + 1);

    // Notes between two degrees: in proportion, with a warning; 12 values leave none.
    const std::string head = "MGL 1\nKEY C_MAJOR\n", body = "SECTION A 1 BARS\nTHEME T { MOTIF C5 C#5 D5; RHYTHM 1/4 1/4 1/2 }\nTRACK L { ROLE LEAD; THEME T }\n";
    const auto between = play(head + "TUNING X 0 180 400 500 700 900 1100\n" + body);
    CHECK(between.ok());
    CHECK(std::count_if(between.diagnostics.begin(), between.diagnostics.end(), [](const mgl::Diagnostic& d) {
              return d.code == "mgl.compile.tuning_between" && d.severity == mgl::Severity::Warning && d.message.rfind("1 note(s)", 0) == 0; }) == 1);
    const auto three = listen(exported(*between.composition));
    CHECK(three.size() == 3 && std::abs(three[1].cents + 10) < 0.1 && std::abs(three[2].cents + 20) < 0.1);
    const auto twelve = play(head + "TUNING X 0 90 180 300 400 500 600 700 800 900 1000 1100\n" + body);
    CHECK(twelve.ok());
    CHECK(std::none_of(twelve.diagnostics.begin(), twelve.diagnostics.end(), [](const mgl::Diagnostic& d) { return d.code == "mgl.compile.tuning_between"; }));
    CHECK(std::abs(listen(exported(*twelve.composition))[1].cents + 10) < 0.1);

    // Both forms of the plan keep the table.
    const auto doc = mgl::parseText(plan);
    const auto text = mgl::formatText(*doc.document);
    CHECK(text.ok() && text.text->find("TUNING EDO19 0 189.474 378.947 505.263 694.737 884.211 1073.684\n") != std::string::npos);
    const auto json = mgl::loadJson(mgl::dumpCanonical(*doc.document));
    CHECK(json.ok() && json.document->tuning && json.document->tuning->name == "edo19" && json.document->tuning->cents == doc.document->tuning->cents);
    std::printf("%zu notes, largest error %.4f cents, %zu channels\ntuning_table_check realised: OK\n", heard.size(), worst, all.size());
    return 0;
}

int refused() {
    const std::string rest = "SECTION A 1 BARS\nHARMONY main { C }\nTRACK P { ENGINE pad_voice_led; ROLE PAD }\n";
    struct Case { const char* line; const char* code; const char* path; int column; };
    const Case cases[] = {
        {"TUNING X 1 200 400 500 700 900 1100", "mgl.sem.tuning_value", "/tuning/cents/0", 10},
        {"TUNING X 0 200 200 500 700 900 1100", "mgl.sem.tuning_value", "/tuning/cents/2", 16},
        {"TUNING X 0 200 400 500 700 900 1200", "mgl.sem.tuning_value", "/tuning/cents/6", 32},
        {"TUNING X 0 200 400 500 701 902 903.5", "", "", 0},  // 196.5 cents from its place: allowed
        {"TUNING X 0 401 402 500 700 900 1100", "mgl.sem.tuning_value", "/tuning/cents/1", 12},
        {"TUNING X 0 200 400 500 700 900", "mgl.sem.tuning_length", "/tuning", 8},
        {"TUNING X 0 200 400 500 700 900 1000 1100", "mgl.sem.tuning_length", "/tuning", 8},
        {"TUNING ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456 0 200 400 500 700 900 1100", "mgl.sem.bad_tuning_name", "/tuning/name", 8},
        {"TUNING X", "mgl.parse.expected", "", 0},
        {"TUNING 0 200", "mgl.parse.expected", "", 8},
        {"TUNING X 0 200 four 500", "mgl.parse.unexpected_token", "", 16},
        {"TUNING X 0 200 400 500 700 900 1100\nTUNING X 0 200 400 500 700 900 1100", "mgl.parse.duplicate_statement", "", 1},
    };
    for (const Case& c : cases) {
        const auto r = play("MGL 1\nKEY C_MAJOR\n" + std::string(c.line) + "\n" + rest);
        if (!*c.code) {
            CHECK(r.ok());
            continue;
        }
        const auto it = std::find_if(r.diagnostics.begin(), r.diagnostics.end(), [&](const mgl::Diagnostic& d) { return d.code == c.code; });
        if (r.ok() || it == r.diagnostics.end() || it->path != c.path || (c.column && it->location.column != c.column) || it->location.line < 3) {
            std::fprintf(stderr, "'%s': expected %s at column %d\n", c.line, c.code, c.column);
            for (const auto& d : r.diagnostics) std::fprintf(stderr, "  %s\n", formatDiagnostic(d).c_str());
            return 1;
        }
    }
    // The JSON form of the plan.
    for (const auto& [tuning, code] : std::map<std::string, std::string>{{R"({"name": "x"})", "mgl.schema.missing_field"}, {R"({"name": "x", "cents": []})", "mgl.schema.empty"},
                                                                          {R"({"name": "x", "cents": [0, "two"]})", "mgl.schema.type"},
                                                                          {R"({"name": "x", "cents": [0], "octave": 1200})", "mgl.schema.unknown_field"}}) {
        const auto r = mgl::loadJson(R"({"mgl_version": 1, "tuning": )" + tuning + "}");
        if (r.ok() || std::none_of(r.diagnostics.begin(), r.diagnostics.end(), [&, c = code](const mgl::Diagnostic& d) { return d.code == c && d.path.rfind("/tuning", 0) == 0; })) {
            std::fprintf(stderr, "%s: expected %s\n", tuning.c_str(), code.c_str());
            for (const auto& d : r.diagnostics) std::fprintf(stderr, "  %s\n", formatDiagnostic(d).c_str());
            return 1;
        }
    }
    // Too many channels, also when channels may repeat.
    std::string many = "MGL 1\nKEY C_MAJOR\nTUNING X 0 180 390 505 702 890 1090\nSECTION A 1 BARS\nHARMONY main { C }\n";
    for (int i = 0; i < 8; ++i) many += "TRACK P" + std::to_string(i) + " { ENGINE comp_block; ROLE CHORDS }\n";
    for (const std::string& plan : {many, std::string(many).insert(6, "CHANNELS REPEAT\n")}) {
        const auto r = play(plan);
        CHECK(!r.ok());
        const auto it = std::find_if(r.diagnostics.begin(), r.diagnostics.end(), [](const mgl::Diagnostic& d) { return d.code == "mgl.compile.tuning_channels"; });
        CHECK(it != r.diagnostics.end() && it->path == "/tuning" && it->location.line >= 3);
    }
    // TUNING is no reserved word.
    CHECK(play("MGL 1\nSECTION TUNING 1 BARS\nHARMONY main { C }\nTRACK P { ENGINE pad_voice_led; ROLE PAD; SECTIONS TUNING }\n").ok());
    std::printf("tuning_table_check refused: OK\n");
    return 0;
}

int sameBytes(const std::string& manifest) {
    const auto m = Json::parse(readText(manifest));
    CHECK(m.ok());
    const auto dir = std::filesystem::path(pathFromUtf8(manifest)).parent_path();
    int compared = 0;
    for (const Json& e : m.value()["entries"].asArray()) {
        const Json& sha = e["expect"]["smf_sha256"];
        if (!sha.isString() || e["revision"].asString() == "9") continue;  // revision 9 has TUNING
        const std::string text = readText(pathToUtf8(dir / pathFromUtf8(e["file"].asString())));
        CHECK(!text.empty());
        std::optional<mgl::Document> document;
        if (e["form"].asString() == "json") {
            const auto json = Json::parse(text);
            CHECK(json.ok());
            const auto current = mgl::migrateJson(json.value());
            CHECK(current.ok());
            document = mgl::fromJson(*current.json).document;
        } else {
            document = mgl::parseText(text).document;
        }
        CHECK(document && !document->tuning);
        mgl::CompileOptions options;
        options.seed = static_cast<std::uint64_t>(e["seed"].asInt(1));
        options.soundRules = 1;  // the recorded files are from the rules before MG-3487 and MG-2796
        const auto r = mgl::compile(*document, options);
        CHECK(r.ok() && r.composition->metadata.count(midi::kTuningMetadata) == 0);
        const std::string got = sha256Hex(exported(*r.composition));
        if (got != sha.asString()) std::fprintf(stderr, "%s: other bytes than recorded\n", e["id"].asString().c_str());
        CHECK(got == sha.asString());
        ++compared;
    }
    CHECK(compared >= 20);
    std::printf("%d plans\ntuning_table_check same_bytes: OK\n", compared);
    return 0;
}
}  // namespace

MG_TEST_MAIN_ARGS(tuning_table_check, int argc, char** argv) {
    const std::string what = argc > 1 ? argv[1] : "", path = argc > 2 ? argv[2] : "";
    if (what == "realised") return realised(path);
    if (what == "refused") return refused();
    if (what == "same_bytes") return sameBytes(path);
    std::fprintf(stderr, "usage: tuning_table_check realised PLAN | refused | same_bytes MANIFEST\n");
    return 2;
}
