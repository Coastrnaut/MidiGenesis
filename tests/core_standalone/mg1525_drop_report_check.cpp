// MG-1525 (backlog.cap_0173.ac04_drop_report_per_file, CAP-0173 part 4): every item of the export drop report
// (export_report.json of a bundle) names only its own file and events. A planted song with a MIDI-only difference (a
// same-pitch overlap the MIDI writer shortens), a shared one (D dorian, a key the signature cannot name) and a score-only
// one (controller events) is exported into the temp folder; the report and the written MIDI files are read back and the
// per-file rule of specs/1525-.../contracts/drop-report-per-file.md is applied. Planted contrast: a copy with one score
// item relabelled as full_composition.mid must break the rule. Qt-free (mg_core only), offline, no audio.
#include "mg_test_main.h"

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/export/package.h"
#include "midigenesis/midi/smf.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
namespace fs = std::filesystem;

namespace {

constexpr Tick B = 1920;

std::string readText(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    std::stringstream s;
    s << in.rdbuf();
    return s.str();
}
std::vector<std::uint8_t> readBytes(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    return std::vector<std::uint8_t>((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
}

Composition plantedSong() {
    Composition c;
    c.title = "drop report fixture";
    c.key = KeySignature{2, "dorian"};
    c.keyDeclared = true;
    Track bass;
    bass.id = c.allocateId();
    bass.name = "bass";
    bass.role = TrackRole::Bass;
    bass.channel = 0;
    bass.program = 33;
    // Two notes of one pitch where the first still sounds when the second starts: the MIDI writer shortens the first.
    for (const auto& [start, dur] : std::vector<std::pair<Tick, Tick>>{{0, 960}, {480, 960}, {B, 960}}) {
        Note n;
        n.id = c.allocateId();
        n.start = start;
        n.duration = dur;
        n.pitch = 38;
        n.velocity = 90;
        bass.notes.push_back(n);
    }
    Track pad;
    pad.id = c.allocateId();
    pad.name = "pad";
    pad.role = TrackRole::Pad;
    pad.channel = 1;
    pad.program = 89;
    for (int bar = 0; bar < 2; ++bar) {
        Note n;
        n.id = c.allocateId();
        n.start = bar * B;
        n.duration = B;
        n.pitch = 62 + 2 * bar;
        n.velocity = 70;
        pad.notes.push_back(n);
    }
    for (Tick t : {Tick(0), Tick(960), Tick(B)}) {
        ControlEvent ce;
        ce.tick = t;
        ce.type = ControlType::ControlChange;
        ce.a = 7;
        ce.b = 100;
        pad.controls.push_back(ce);
    }
    c.tracks = {bass, pad};
    return c;
}

const std::set<std::string>& scoreOnly() {
    static const std::set<std::string> k{"tempo_change", "overlap_truncated", "percussion_track", "microtiming", "controllers", "velocities",
                                         "chord_symbol", "legato", "top_voice_accent"};
    return k;
}
const std::set<std::string>& midiOnly() {
    static const std::set<std::string> k{"same_pitch_overlap", "muted_track"};
    return k;
}
bool isMidiTarget(const std::string& t) { return t.size() > 4 && t.compare(t.size() - 4, 4, ".mid") == 0; }

std::string describe(const Json& item) {
    return item["target"].asString() + " " + item["kind"].asString() + " tick " + std::to_string(item["tick"].asInt(-1)) + " " + item["detail"].asString();
}

// The per-file rule (FR-001..FR-004). Returns "" when it holds, else the first offending item. `bundle` is where the
// MIDI files named by the targets are read from.
std::string perFileRule(const Json& report, const fs::path& bundle) {
    std::map<std::string, int> perTarget;
    std::map<std::string, midi::SmfFile> files;
    for (const Json& item : report["items"].asArray()) {
        const std::string target = item["target"].asString();
        const std::string kind = item["kind"].asString();
        if (target.empty()) return "no target: " + describe(item);
        ++perTarget[target];
        if (isMidiTarget(target) && scoreOnly().count(kind)) return "score-only kind under a MIDI file: " + describe(item);
        if (target == "score.musicxml" && midiOnly().count(kind)) return "MIDI-only kind under the score: " + describe(item);
        if (!isMidiTarget(target) || (kind != "same_pitch_overlap" && kind != "key_change")) continue;
        if (!files.count(target)) {
            auto f = midi::readSmf(readBytes(bundle / fs::path(target)));
            if (!f) return "cannot read " + target + " for " + describe(item);
            files[target] = f.value();
        }
        const midi::SmfFile& f = files[target];
        const Tick tick = item["tick"].asInt(-1);
        bool found = false;
        for (const auto& tr : f.tracks) {
            std::string name;
            for (const auto& e : tr.events)
                if (e.isMeta() && e.metaType == 0x03) name.assign(e.data.begin(), e.data.end());
            if (kind == "same_pitch_overlap" && target == "full_composition.mid" && name != item["trackName"].asString()) continue;
            for (const auto& e : tr.events) {
                if (e.tick != tick) continue;
                if (kind == "key_change" && e.isMeta() && e.metaType == 0x59) found = true;
                if (kind == "same_pitch_overlap" && e.kind() == 0x90 && e.data.size() == 2 && e.data[1] > 0 && e.data[0] == item["pitch"].asInt(-1)) found = true;
            }
        }
        if (!found) return "no matching event in " + target + " for " + describe(item);
    }
    int sum = 0;
    for (const auto& [t, n] : perTarget) sum += n;
    if (sum != report["total"].asInt(-1)) return "per-file counts " + std::to_string(sum) + " != total " + std::to_string(report["total"].asInt(-1));
    return "";
}

int run() {
    const fs::path w = fs::temp_directory_path() / "mg1525_drop_report";
    std::error_code ec;
    fs::remove_all(w, ec);
    fs::create_directories(w);
    exporter::BundleOptions o;
    o.renderAudio = false;
    o.includeVariations = false;
    auto b = exporter::exportBundle(plantedSong(), nullptr, w.string(), "song", o);
    CHECK(b.ok());
    const fs::path bundle = fs::path(b.value().directory);
    auto parsed = Json::parse(readText(bundle / "export_report.json"));
    CHECK(parsed.ok());
    const Json report = parsed.value();
    int midiOnlyItems = 0, scoreOnlyItems = 0, keyItems = 0;
    std::set<std::string> targets;
    std::multiset<std::string> overlapIn;  // FR-001: the one planted overlap, once per file that it was fixed in
    for (const Json& item : report["items"].asArray()) {
        const std::string kind = item["kind"].asString();
        targets.insert(item["target"].asString());
        if (kind == "same_pitch_overlap") overlapIn.insert(item["target"].asString());
        midiOnlyItems += midiOnly().count(kind) ? 1 : 0;
        scoreOnlyItems += scoreOnly().count(kind) ? 1 : 0;
        keyItems += kind == "key_change" ? 1 : 0;
        std::fprintf(stderr, "item: %s\n", describe(item).c_str());
    }
    CHECK(midiOnlyItems >= 1 && scoreOnlyItems >= 1 && keyItems >= 1);  // SC-001: every class of item is present
    CHECK(targets.count("full_composition.mid") && targets.count("score.musicxml"));
    CHECK(overlapIn.size() == 2 && overlapIn.count("full_composition.mid") == 1);  // the full file and the bass part's own file
    CHECK(isMidiTarget(*overlapIn.begin()) && isMidiTarget(*overlapIn.rbegin()) && *overlapIn.begin() != *overlapIn.rbegin());
    const std::string verdict = perFileRule(report, bundle);
    if (!verdict.empty()) std::fprintf(stderr, "rule: %s\n", verdict.c_str());
    CHECK(verdict.empty());  // SC-001..SC-003
    // Planted fault (SC-004): the first controllers item relabelled as the MIDI file.
    Json bad = report;
    bool relabelled = false;
    for (Json& item : bad["items"].mutArray())
        if (!relabelled && item["kind"].asString() == "controllers") {
            item["target"] = "full_composition.mid";
            relabelled = true;
        }
    CHECK(relabelled);
    const std::string caught = perFileRule(bad, bundle);
    std::fprintf(stderr, "planted: %s\n", caught.c_str());
    CHECK(caught.rfind("score-only kind under a MIDI file: full_composition.mid controllers", 0) == 0);
    fs::remove_all(w, ec);
    return 0;
}

}  // namespace

MG_TEST_MAIN(mg1525_drop_report_check) {
    const int rc = run();
    if (rc == 0) std::printf("mg1525_drop_report_check: OK\n");
    return rc;
}
