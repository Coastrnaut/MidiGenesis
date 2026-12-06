// MG-681 (R6-036) governance.r6_fault_set_manifest: regenerates the seeded-fault set (the 24 frozen R6-004 songs of
// tests/fixtures/r6/main/songs compiled with seed 20261203, x the 5 frozen classes of tests/r6/faults/README.md, seed
// 6810000 + 100 * song number + class index) and checks: every pair is a fault or a named refusal; reruns are
// byte-identical; every label verifies against its songs (verifyFault); every fault song writes and reads back as a
// Standard MIDI File; the recurrence class raises exact recurrence (MG-671) above its ceiling (the original value);
// answer-key.json and manifest.json equal the committed files byte for byte and every manifest hash matches; tampered
// labels and a stale manifest hash are reported. Qt-free, offline.
// Usage: r6_fault_set_check <tests/fixtures> <tests/r6/faults> [--write] [--midi-out DIR]
// prints "r6_fault_set_check: OK".
#include "mg_test_main.h"

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <map>
#include <optional>
#include <set>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/analysis/fault_suite.h"
#include "midigenesis/analysis/transform_suite.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/project.h"
#include "midigenesis/evolution/campaign_guards.h"
#include "midigenesis/midi/smf.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/parser.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)
#define CHECK_MSG(x, msg) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s [%s] (%s:%d)\n", #x, std::string(msg).c_str(), __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::analysis;
namespace fs = std::filesystem;

namespace {

constexpr std::uint64_t kCompileSeed = 20261203;
constexpr std::uint64_t kSeedBase = 6810000;
const std::set<std::string> kRefusalCodes = {"fault.no_chord_tone", "fault.no_collision", "fault.no_section",
                                             "fault.no_steady_section", "fault.no_melody_bar"};

std::string readFile(const fs::path& p) {
    std::ifstream f(p, std::ios::binary);
    std::stringstream ss;
    ss << f.rdbuf();
    return ss.str();
}

std::string stripCr(std::string s) {
    s.erase(std::remove(s.begin(), s.end(), '\r'), s.end());
    return s;
}

void writeFile(const fs::path& p, const std::string& text) {
    std::ofstream f(p, std::ios::binary);
    f << text;
}

std::optional<Composition> compileSong(const fs::path& p) {
    auto r = mgl::parseAny(readFile(p));
    if (!r.ok()) return std::nullopt;
    mgl::CompileOptions o;
    o.seed = kCompileSeed;
    auto c = mgl::compile(*r.document, o);
    if (!c.ok()) return std::nullopt;
    return *c.composition;
}

bool anyContains(const std::vector<std::string>& v, const std::string& word) {
    return std::any_of(v.begin(), v.end(), [&](const std::string& s) { return s.find(word) != std::string::npos; });
}

std::size_t noteCount(const Composition& c) {
    std::size_t n = 0;
    for (const auto& t : c.tracks) n += t.notes.size();
    return n;
}

// Every corruption of a fault label must be reported (US2 AS1). Returns the number of kinds checked.
int tamper(const Composition& in, const Composition& out, const Json& L, const std::string& tag, int& failures) {
    int kinds = 0;
    auto expect = [&](const Json& bad, const char* what) {
        ++kinds;
        if (verifyFault(in, out, bad).empty()) {
            std::fprintf(stderr, "tampering not reported: %s %s\n", tag.c_str(), what);
            ++failures;
        }
    };
    {
        Json bad = L;
        bad["bar"] = bad["bar"].asInt() + 1;
        bad["bar_last"] = bad["bar_last"].asInt() + 1;
        expect(bad, "bar range");
    }
    {
        Json bad = L;
        bad["class"] = L["class"].asString() == "wrong_chord_tone" ? "register_collision" : "wrong_chord_tone";
        expect(bad, "class");
    }
    {
        Json bad = L;
        Json& ch = bad["changes"];
        if (!ch["moved_notes"].asArray().empty()) ch["moved_notes"].mutArray()[0]["pitch_to"] = ch["moved_notes"].asArray()[0]["pitch_to"].asInt() + 1;
        else if (!ch["added_notes"].asArray().empty()) ch["added_notes"].mutArray()[0]["pitch"] = ch["added_notes"].asArray()[0]["pitch"].asInt() + 1;
        else if (!ch["removed_notes"].asArray().empty()) ch["removed_notes"].mutArray()[0]["pitch"] = ch["removed_notes"].asArray()[0]["pitch"].asInt() + 1;
        else ch["tempo_set"].mutArray()[0]["micros_to"] = ch["tempo_set"].asArray()[0]["micros_to"].asInt() + 1;
        expect(bad, "pitch or tempo");
    }
    {
        Json bad = L;
        std::int64_t other = -1;
        for (const auto& t : in.tracks)
            if (static_cast<std::int64_t>(t.id) != L["track_id"].asInt()) { other = static_cast<std::int64_t>(t.id); break; }
        bad["track_id"] = other;
        expect(bad, "track");
    }
    {
        Composition extra = out;
        Note n;
        n.id = extra.allocateId();
        n.start = 0;
        n.duration = 120;
        n.pitch = 1;
        n.velocity = 64;
        extra.tracks.front().notes.push_back(n);
        extra.tracks.front().sortEvents();
        ++kinds;
        if (!anyContains(verifyFault(in, extra, L), "unlabelled")) {
            std::fprintf(stderr, "extra note not reported: %s\n", tag.c_str());
            ++failures;
        }
    }
    return kinds;
}

}  // namespace

MG_TEST_MAIN_ARGS(r6_fault_set_check, int argc, char** argv) {
    if (argc < 3) {
        std::fprintf(stderr, "usage: r6_fault_set_check <tests/fixtures> <tests/r6/faults> [--write] [--midi-out DIR]\n");
        return 2;
    }
    const fs::path fixtures = argv[1];
    const fs::path dir = argv[2];
    bool write = false;
    fs::path midiOut;
    for (int i = 3; i < argc; ++i) {
        const std::string a = argv[i];
        if (a == "--write") write = true;
        else if (a == "--midi-out" && i + 1 < argc) midiOut = argv[++i];
        else { std::fprintf(stderr, "unknown argument %s\n", a.c_str()); return 2; }
    }
    if (!midiOut.empty()) fs::create_directories(midiOut);

    const std::vector<std::string> classes = {"wrong_chord_tone", "register_collision", "broken_section_count",
                                              "tempo_drift", "recurrence_over_ceiling"};
    CHECK(faultClasses() == classes);
    {
        Composition empty;
        auto r = plantFault(empty, FaultRequest{"x", "missing_bass", 1});
        CHECK(!r.ok() && r.error().code == "fault.unknown_class");
    }

    std::vector<fs::path> songs;
    for (const auto& e : fs::directory_iterator(fixtures / "r6" / "main" / "songs"))
        if (e.path().extension() == ".mgl") songs.push_back(e.path());
    std::sort(songs.begin(), songs.end());
    CHECK(songs.size() == 24);

    Json key = Json::object();
    key["schema"] = kFaultSetSchema;
    key["generator_version"] = kFaultSuiteVersion;
    key["compile_seed"] = static_cast<std::int64_t>(kCompileSeed);
    key["song_dir"] = "tests/fixtures/r6/main/songs";
    key["seed_rule"] = "6810000 + 100 * song number + class index";
    Json cl = Json::array();
    for (const auto& c : classes) cl.push(c);
    key["classes"] = cl;
    Json entries = Json::array();
    Json manifestSongs = Json::array();
    std::map<std::string, int> planted, refused;
    int tamperKinds = 0, tamperFailures = 0;

    for (const auto& songPath : songs) {
        const std::string song = songPath.stem().string();
        const int number = std::stoi(song.substr(song.find('-') + 1));
        const auto input = compileSong(songPath);
        CHECK_MSG(input.has_value(), song + " does not compile");
        const auto before = evo::exactRecurrence(*input);
        for (std::size_t ci = 0; ci < classes.size(); ++ci) {
            const std::string& cls = classes[ci];
            const std::uint64_t seed = kSeedBase + 100 * static_cast<std::uint64_t>(number) + ci;
            const std::string tag = song + " " + cls;
            FaultRequest req{song, cls, seed, {}};
            if (cls == "recurrence_over_ceiling")  // README class 5: the first place in seeded order that raises it
                req.accept = [](const Composition& in, const Composition& out) {
                    const auto b = evo::exactRecurrence(in), a = evo::exactRecurrence(out);
                    return b.known && a.known && a.value > b.value;
                };
            auto r1 = plantFault(*input, req);
            auto r2 = plantFault(*input, req);
            CHECK_MSG(r1.ok() == r2.ok(), tag);
            if (!r1.ok()) {
                CHECK_MSG(kRefusalCodes.count(r1.error().code) == 1, tag + ": " + r1.error().code);
                CHECK_MSG(r1.error().code == r2.error().code, tag);
                Json e = Json::object();
                e["status"] = "refused";
                e["song"] = song;
                e["class"] = cls;
                e["seed"] = static_cast<std::int64_t>(seed);
                Json err = Json::object();
                err["code"] = r1.error().code;
                err["message"] = r1.error().message;
                e["error"] = err;
                entries.push(e);
                ++refused[cls];
                continue;
            }
            const auto& res = r1.value();
            CHECK_MSG(toJson(res.output).dump() == toJson(r2.value().output).dump() && res.label.dump() == r2.value().label.dump(), tag + " rerun");
            CHECK_MSG(res.label["seed"].asInt() == static_cast<std::int64_t>(seed) && res.label["class"].asString() == cls, tag);
            CHECK_MSG(compositionSha256(res.output) != compositionSha256(*input), tag + " no change");
            const auto problems = verifyFault(*input, res.output, res.label);
            CHECK_MSG(problems.empty(), tag + ": " + (problems.empty() ? std::string() : problems.front()));
            // The faulted track is never a drum track.
            for (const auto& t : input->tracks)
                if (static_cast<std::int64_t>(t.id) == res.label["track_id"].asInt())
                    CHECK_MSG(t.role != TrackRole::Drums && t.role != TrackRole::Percussion && t.channel != kPercussionChannel, tag);
            // Standard MIDI File round trip.
            const auto bytes = midi::writeSmf(midi::compositionToSmf(res.output));
            auto smf = midi::readSmf(bytes);
            CHECK_MSG(smf.ok(), tag + " smf read");
            midi::ImportReport report;
            auto back = midi::smfToComposition(smf.value(), report);
            CHECK_MSG(back.ok() && noteCount(back.value()) == noteCount(res.output), tag + " smf round trip");
            Json L = res.label;
            if (cls == "recurrence_over_ceiling") {
                const auto after = evo::exactRecurrence(res.output);
                CHECK_MSG(before.known && after.known && after.value > before.value, tag + " recurrence not raised");
                Json rec = Json::object();
                rec["measure"] = evo::kCampaignGuardsVersion;
                rec["before"] = before.value;
                rec["after"] = after.value;
                rec["ceiling"] = before.value;
                L["recurrence"] = rec;
            }
            entries.push(L);
            ++planted[cls];
            Json ms = Json::object();
            ms["song"] = song;
            ms["class"] = cls;
            ms["composition_sha256"] = compositionSha256(res.output);
            ms["smf_sha256"] = sha256Hex(bytes);
            manifestSongs.push(ms);
            if (!midiOut.empty()) {
                std::ofstream f(midiOut / (song + "." + cls + ".mid"), std::ios::binary);
                f.write(reinterpret_cast<const char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
            }
            tamperKinds += tamper(*input, res.output, res.label, tag, tamperFailures);
        }
    }
    key["entries"] = entries;
    const std::string keyText = key.dump(1) + "\n";

    // Counts (SC-001).
    int total = 0, rich = 0;
    for (const auto& c : classes) {
        std::printf("  %s: planted %d, refused %d\n", c.c_str(), planted[c], refused[c]);
        total += planted[c] + refused[c];
        if (planted[c] >= 20) ++rich;
    }
    CHECK(total == 120);
    CHECK(rich >= 4);
    CHECK(tamperFailures == 0);

    // Manifest (FR-007).
    const fs::path keyPath = dir / "answer-key.json", manPath = dir / "manifest.json", readme = dir / "README.md";
    CHECK_MSG(fs::exists(readme), "tests/r6/faults/README.md missing (classes must be frozen first)");
    Json man = Json::object();
    man["schema"] = kFaultManifestSchema;
    man["generator_version"] = kFaultSuiteVersion;
    Json files = Json::object();
    files["answer-key.json"] = sha256Hex(keyText);
    files["README.md"] = sha256Hex(stripCr(readFile(readme)));
    man["files"] = files;
    man["songs"] = manifestSongs;
    const std::string manText = man.dump(1) + "\n";
    if (write) {
        writeFile(keyPath, keyText);
        writeFile(manPath, manText);
    }
    CHECK_MSG(stripCr(readFile(keyPath)) == keyText, "answer-key.json differs from the regenerated set");
    CHECK_MSG(stripCr(readFile(manPath)) == manText, "manifest.json differs from the regenerated set");

    // Stale manifest hashes are reported by name (US2 AS2).
    {
        auto committed = Json::parse(stripCr(readFile(manPath)));
        CHECK(committed.ok());
        auto staleFile = [&](const Json& m) -> std::string {
            for (const char* f : {"answer-key.json", "README.md"}) {
                const std::string actual = sha256Hex(stripCr(readFile(dir / f)));
                if (m["files"][f].asString() != actual) return f;
            }
            const auto& listed = m["songs"].asArray();
            const auto& regenerated = manifestSongs.asArray();
            if (listed.size() != regenerated.size()) return "songs";
            for (std::size_t i = 0; i < listed.size(); ++i)
                if (listed[i].dump() != regenerated[i].dump()) return listed[i]["song"].asString() + "." + listed[i]["class"].asString();
            return {};
        };
        CHECK(staleFile(committed.value()).empty());
        Json bad = committed.value();
        bad["files"]["README.md"] = std::string(64, '0');
        CHECK(staleFile(bad) == "README.md");
        Json bad2 = committed.value();
        bad2["songs"].mutArray()[0]["smf_sha256"] = std::string(64, '0');
        CHECK(staleFile(bad2) == bad2["songs"].asArray()[0]["song"].asString() + "." + bad2["songs"].asArray()[0]["class"].asString());
        tamperKinds += 2;
    }
    std::printf("pairs %d, tampering cases %d\n", total, tamperKinds);
    std::printf("r6_fault_set_check: OK\n");
    return 0;
}
