// MG-648 (R6-027) Qt-free check: every package export lists each export difference as an item of export_report.json
// (planted tempo, key and same-pitch overlap cases; chord lengths and doubled pitches are kept since MG-1267/MG-1268), the MIDI file fixes the
// same-pitch overlap, the report is deterministic, hashed in the manifest and carries the score structure check, and a
// missing planted item is detected. Written before the implementation.
#include "mg_test_main.h"
#include "mg_temp_dir.h"
#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <map>
#include <random>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/core/fs.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/project.h"
#include "midigenesis/export/package.h"
#include "midigenesis/midi/smf.h"

namespace {
int failures = 0;
void check(bool ok, const std::string& what) {
    if (!ok) {
        std::printf("FAIL %s\n", what.c_str());
        ++failures;
    }
}
using namespace mg;
using exporter::ExportDrop;
using exporter::ExportDropReport;
namespace fs = std::filesystem;

Note note(Composition& c, Tick start, Tick dur, int pitch) {
    Note n;
    n.id = c.allocateId();
    n.start = start;
    n.duration = dur;
    n.pitch = pitch;
    n.velocity = 90;
    return n;
}

// The planted song (same cases as tests/fixtures/r6_export/planted.mgproj).
Composition planted() {
    Composition c;
    c.title = "R6-027 planted export fixture";
    c.timeMap.setTempoMicros(0, 500000);
    c.timeMap.setTempoMicros(1920, 493827);  // 121.5 BPM: rounded in the score
    c.timeMap.setTempoMicros(9600, 600000);  // after the last measure: dropped from the score
    c.key = {0, "major"};
    c.keyChanges = {{1, {2, "dorian"}}, {10, {7, "major"}}};  // dorian: MIDI signature approximates; bar 10: after the end
    c.sections = {{"a", "a", 0, 2, 0.5, 0.5, false}};
    Track t;
    t.id = c.allocateId();
    t.name = "piano";
    t.role = TrackRole::Piano;
    t.channel = 0;
    t.notes = {note(c, 0, 960, 60), note(c, 0, 480, 64), note(c, 0, 480, 67),  // chord with different lengths
               note(c, 960, 480, 62), note(c, 960, 480, 62),                  // duplicate pitch at one onset
               note(c, 1920, 960, 65), note(c, 2400, 480, 65)};               // same-pitch overlap
    c.tracks.push_back(t);
    return c;
}

Composition clean() {
    Composition c;
    c.title = "clean";
    c.timeMap.setTempoMicros(0, 500000);
    c.key = {0, "major"};
    c.sections = {{"a", "a", 0, 2, 0.5, 0.5, false}};
    Track t;
    t.id = c.allocateId();
    t.name = "lead";
    t.role = TrackRole::Lead;
    t.channel = 0;
    for (int i = 0; i < 8; ++i) t.notes.push_back(note(c, i * 480, 480, 60 + (i % 5)));
    c.tracks.push_back(t);
    return c;
}

Composition drumsOnly() {
    Composition c = clean();
    c.tracks[0].name = "drums";
    c.tracks[0].role = TrackRole::Drums;
    c.tracks[0].channel = 9;
    Track t2 = c.tracks[0];
    t2.id = c.allocateId();
    t2.name = "perc";
    t2.role = TrackRole::Percussion;
    c.tracks.push_back(t2);
    return c;
}

std::string readFile(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    std::stringstream ss;
    ss << in.rdbuf();
    return ss.str();
}

struct Want { std::string target, kind, disposition; int track; Tick tick; int pitch; };

bool matches(const ExportDrop& d, const Want& w) {
    return d.target == w.target && d.kind == w.kind && d.disposition == w.disposition && d.track == w.track && d.tick == w.tick && d.pitch == w.pitch;
}
// The missing-item detector of AS7: every expected planted item that has no match in the report.
std::vector<std::string> missingPlanted(const ExportDropReport& r, const std::vector<Want>& want) {
    std::vector<std::string> missing;
    for (const auto& w : want) {
        bool found = std::any_of(r.items.begin(), r.items.end(), [&](const ExportDrop& d) { return matches(d, w); });
        if (!found) missing.push_back(w.target + " " + w.kind + " tick " + std::to_string(w.tick) + " pitch " + std::to_string(w.pitch));
    }
    return missing;
}

const char* kXml = "score.musicxml";
const char* kMid = "full_composition.mid";
const std::vector<Want> kPlanted = {
    {kXml, "tempo_change", "changed", -1, 1920, -1},  // 121.5 BPM rounded
    {kXml, "tempo_change", "dropped", -1, 9600, -1},  // after the last measure
    {kXml, "key_change", "dropped", -1, 10 * 1920, -1},
    {kMid, "key_change", "changed", -1, 1920, -1},    // D dorian written as a minor/major signature
    {kMid, "same_pitch_overlap", "fixed", 0, 960, 62},
    {kMid, "same_pitch_overlap", "fixed", 0, 1920, 65},
    {kXml, "overlap_truncated", "changed", 0, 1920, -1},
};
const std::vector<std::string> kPlantedKinds = {"tempo_change", "key_change", "same_pitch_overlap"};
// MG-1267/MG-1268: the planted chord of mixed lengths and the doubled pitch are now written as further voices.
const std::vector<std::string> kNoLongerProduced = {"chord_duration", "duplicate_pitch"};
}  // namespace

MG_TEST_MAIN(r6_export_drop_report_check) {
    const fs::path root = fs::temp_directory_path() / ("mg648_drop_" + std::to_string(std::random_device{}()));
    const mgtest::TempGuard tempGuard(root);  // chore C49: removed on every exit, MG_KEEP_TEMP=1 keeps it
    std::error_code mk;
    fs::create_directories(root, mk);
    exporter::BundleOptions bo;
    bo.renderAudio = false;
    bo.includeVariations = false;

    // ---- US1 AS1-AS5: every planted case is an item with its fields ----
    const Composition c = planted();
    auto b = exporter::exportBundle(c, nullptr, root.string(), "planted", bo);
    check(b.ok(), "planted export succeeds");
    if (!b.ok()) {
        std::printf("r6_export_drop_report_check: export failed: %s\n", b.error().message.c_str());
        return 1;
    }
    const ExportDropReport& r = b.value().dropReport;
    for (const auto& m : missingPlanted(r, kPlanted)) check(false, "planted item missing: " + m);
    for (const auto& d : r.items)
        check(std::find(kNoLongerProduced.begin(), kNoLongerProduced.end(), d.kind) == kNoLongerProduced.end(), "no " + d.kind + " item (kept as a further voice)");
    for (const auto& d : r.items) {
        check(d.disposition == "dropped" || d.disposition == "changed" || d.disposition == "fixed", "disposition is one of three: " + d.disposition);
        check(d.disposition != "fixed" || d.kind == "same_pitch_overlap", "only same_pitch_overlap is fixed");
        check(!d.detail.empty(), "every item has a detail");
        if (d.track >= 0) check(d.trackName == "piano", "track name recorded");
    }
    // velocities are listed for the part (category kind, no silent drop)
    check(std::any_of(r.items.begin(), r.items.end(), [](const ExportDrop& d) { return d.kind == "velocities" && d.track == 0; }), "velocities item per part");

    // ---- FR-005: counts equal items ----
    {
        std::map<std::string, int> n;
        for (const auto& d : r.items) ++n[d.kind];
        check(n == r.counts(), "counts equal the item list");
    }
    // ---- FR-007: sorted order ----
    {
        auto key = [](const ExportDrop& d) { return std::make_tuple(d.target, d.track, d.tick, d.pitch, d.kind, d.detail); };
        check(std::is_sorted(r.items.begin(), r.items.end(), [&](const ExportDrop& a, const ExportDrop& x) { return key(a) < key(x); }), "items sorted");
    }

    // ---- FR-001, FR-006: sidecar, manifest hash, structure check ----
    const fs::path dir = pathFromUtf8(b.value().directory);
    const std::string side = readFile(dir / "export_report.json");
    check(!side.empty(), "export_report.json written");
    check(side == r.toJson().dump(1) + "\n", "sidecar equals the returned report");
    {
        auto j = Json::parse(side);
        check(j.ok(), "sidecar parses");
        if (j.ok()) {
            const Json& v = j.value();
            check(v["schema"].asString() == "midigenesis.export_report" && v["version"].asInt() == 1, "schema and version");
            check(v["total"].asInt() == static_cast<std::int64_t>(r.items.size()), "total equals items");
            check(v["musicxmlStructure"]["checked"].asBool(), "structure check ran on the bundle score");
            check(v["musicxmlStructure"]["issues"].asArray().empty(), "planted score has no structure issues");
            check(v["items"].asArray().size() == r.items.size(), "sidecar item count");
            bool nullSongLevel = false;
            for (const auto& it : v["items"].asArray())
                if (it["kind"].asString() == "tempo_change") nullSongLevel = it["track"].isNull() && it["pitch"].isNull();
            check(nullSongLevel, "song-level items write null track and pitch");
            check(side.find(root.string()) == std::string::npos && side.find(":\\") == std::string::npos, "no absolute paths in the report");
        }
        auto man = Json::parse(readFile(dir / "manifest.json"));
        check(man.ok() && man.value()["files"]["export_report.json"].asString() == sha256Hex(std::vector<std::uint8_t>(side.begin(), side.end())),
              "manifest lists the sidecar sha256");
    }

    // ---- SC-004: the MIDI file has no same-pitch overlap and keeps the note count ----
    {
        auto bytes = midi::readFileBytes((dir / "full_composition.mid").string());
        check(bytes.ok(), "read back full_composition.mid");
        if (bytes.ok()) {
            auto smf = midi::readSmf(bytes.value());
            midi::ImportReport rep;
            auto back = smf.ok() ? midi::smfToComposition(smf.value(), rep) : Result<Composition>::fail("x", "x");
            check(back.ok(), "MIDI imports");
            if (back.ok()) {
                std::size_t count = 0;
                bool overlap = false;
                for (const auto& t : back.value().tracks) {
                    count += t.notes.size();
                    for (std::size_t i = 0; i < t.notes.size(); ++i)
                        for (std::size_t k = 0; k < t.notes.size(); ++k)
                            if (i != k && t.notes[i].pitch == t.notes[k].pitch && t.notes[i].start <= t.notes[k].start && t.notes[k].start < t.notes[i].end()) overlap = true;
                }
                check(count == c.tracks[0].notes.size(), "note count kept");
                check(!overlap, "no same-pitch overlap in the written MIDI file");
            }
        }
    }

    // ---- FR-007 / SC-003: repeat export byte-identical ----
    {
        auto b2 = exporter::exportBundle(c, nullptr, root.string(), "planted_again", bo);
        check(b2.ok() && readFile(pathFromUtf8(b2.value().directory) / "export_report.json") == side, "repeat export gives an identical report");
    }

    // ---- US1 AS6: a clean song has no planted-kind item ----
    {
        auto bc = exporter::exportBundle(clean(), nullptr, root.string(), "clean", bo);
        check(bc.ok(), "clean export succeeds");
        if (bc.ok()) {
            for (const auto& d : bc.value().dropReport.items)
                check(std::find(kPlantedKinds.begin(), kPlantedKinds.end(), d.kind) == kPlantedKinds.end(), "clean song invents no " + d.kind + " item");
            check(fs::exists(pathFromUtf8(bc.value().directory) / "export_report.json"), "clean song still writes the report");
        }
    }

    // ---- Edge case: a drum-only song (MG-1269: each drum track is a percussion part, no percussion_track item) ----
    {
        auto bd = exporter::exportBundle(drumsOnly(), nullptr, root.string(), "drums", bo);
        check(bd.ok(), "drum-only export succeeds");
        if (bd.ok()) {
            for (const auto& d : bd.value().dropReport.items) check(d.kind != "percussion_track", "no percussion_track item");
            const std::string score = readFile(pathFromUtf8(bd.value().directory) / "score.musicxml");
            int parts = 0;
            for (std::size_t p = score.find("<clef><sign>percussion</sign></clef>"); p != std::string::npos; p = score.find("<clef><sign>percussion</sign></clef>", p + 1)) ++parts;
            check(parts == 2, "one percussion part per drum track");
        }
    }

    // ---- US2 AS3: no score, no structure check, no score items ----
    {
        exporter::BundleOptions noXml = bo;
        noXml.includeMusicXml = false;
        auto bn = exporter::exportBundle(c, nullptr, root.string(), "noxml", noXml);
        check(bn.ok(), "export without score succeeds");
        if (bn.ok()) {
            const auto& rn = bn.value().dropReport;
            check(!rn.musicxmlStructureChecked, "structure not checked without a score");
            check(std::none_of(rn.items.begin(), rn.items.end(), [&](const ExportDrop& d) { return d.target == kXml; }), "no score items without a score");
            check(std::any_of(rn.items.begin(), rn.items.end(), [](const ExportDrop& d) { return d.kind == "same_pitch_overlap"; }), "MIDI items still listed");
        }
    }

    // ---- US1 AS7: a removed planted item is detected ----
    {
        ExportDropReport cut = r;
        auto it = std::find_if(cut.items.begin(), cut.items.end(), [](const ExportDrop& d) { return d.kind == "same_pitch_overlap"; });
        if (it != cut.items.end()) cut.items.erase(it);
        auto miss = missingPlanted(cut, kPlanted);
        check(miss.size() == 1 && miss[0].find("same_pitch_overlap") != std::string::npos, "missing planted item is named");
    }

    std::error_code ec;
    fs::remove_all(root, ec);
    if (failures) {
        std::printf("r6_export_drop_report_check: %d failure(s)\n", failures);
        return 1;
    }
    std::printf("r6_export_drop_report_check: OK\n");
    return 0;
}
