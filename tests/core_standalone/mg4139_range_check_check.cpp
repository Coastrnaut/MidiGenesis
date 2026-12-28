// MG-4139 Qt-free check: the hard gate's range check (version 2) judges a track by the catalogued instrument of its
// program, also when that instrument is catalogued for another role (a cello in the bass role is a cello); the tuned and
// opened-file ranges come first, unchanged; the result names every range used and the check version; the lookup that
// makes notes (instrumentInSong, instrumentForTrack) is unchanged. Each case also runs its planted fault and checks that
// the case would catch it. ac05 (lead ruling 2026-12-22): the export package's quality_report.json names the version
// beside hardGatePassed. ac06 (T025, T026, research's outside converge): the MGL lint's gate range (lint.range.role_gate)
// uses the same lookup, so a plan with a cello in the bass role is linted against the cello's range.
#include "mg_test_main.h"

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <random>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/analysis/analysis.h"
#include "midigenesis/core/provenance_rights.h"
#include "midigenesis/export/package.h"
#include "midigenesis/mgl/lint.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/theory/low_tuning.h"
#include "midigenesis/theory/theory.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)
#define CHECK_MSG(x, msg) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s [%s] (%s:%d)\n", #x, std::string(msg).c_str(), __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg;
using namespace mg::analysis;

bool has(const std::string& s, const std::string& part) { return s.find(part) != std::string::npos; }

Composition song() {
    Composition c;
    c.timeMap.setTempo(0, 90);
    c.sections = {{"verse", "verse", 0, 2, 0.5, 0.5, false}};
    return c;
}
Track& addTrack(Composition& c, const char* name, TrackRole role, int program, int channel) {
    Track t;
    t.id = c.allocateId();
    t.name = name;
    t.role = role;
    t.program = program;
    t.channel = channel;
    c.tracks.push_back(t);
    return c.tracks.back();
}
void addNote(Composition& c, Track& t, Tick start, int pitch) { t.notes.push_back({c.allocateId(), start, 400, pitch, 90}); }

// One pitched track whose notes are `pitches`, one quarter apart.
Composition oneTrack(TrackRole role, int program, std::vector<int> pitches, const char* name = "BASS") {
    Composition c = song();
    Track& t = addTrack(c, name, role, program, 1);
    Tick at = 0;
    for (int p : pitches) {
        addNote(c, t, at, p);
        at += 480;
    }
    return c;
}

std::vector<std::string> rangeReasons(const GateResult& g) {
    std::vector<std::string> out;
    for (const auto& d : g.diagnostics)
        if (d.code == "gate.range") out.push_back(d.message);
    return out;
}

// True when a note of the track lies outside the range `ri` names: the verdict a lookup would give.
bool objects(const Composition& c, const theory::ResolvedInstrument& ri) {
    for (const auto& n : c.tracks.front().notes)
        if (n.pitch < ri.profile->low || n.pitch > ri.profile->high) return true;
    return false;
}

// ---- AC-1: a cello at E1 with ROLE BASS gets an objection, a synth bass at E1 does not ----
int ac01() {
    const Composition cello = oneTrack(TrackRole::Bass, 42, {28, 29, 33, 38});  // E1 F1 A1 D2
    const GateResult g = hardGate(cello, GateConfig{});
    CHECK(!g.passed);
    const auto reasons = rangeReasons(g);
    CHECK(reasons.size() == 3);  // E1, F1 and A1 are below the cello's C2; D2 is inside
    for (const auto& m : reasons) {
        CHECK_MSG(has(m, "cello range C2..E5 (36..76, from PROGRAM 42)"), m);  // FR-001, FR-006: today's form, the cello's range
        CHECK_MSG(has(m, "is below "), m);
    }
    CHECK(has(reasons[0], "note E1 (28)"));
    CHECK(g.ranges.size() == 1 && g.ranges[0].instrument == "cello" && g.ranges[0].low == 36 && g.ranges[0].high == 76 &&
          g.ranges[0].source == "program");

    const Composition synth = oneTrack(TrackRole::Bass, 38, {28, 29, 33, 38});
    const GateResult s = hardGate(synth, GateConfig{});
    CHECK(s.passed);
    CHECK(s.ranges.size() == 1 && s.ranges[0].instrument == "synth_bass" && s.ranges[0].source == "program");

    // Programs catalogued for the bass role keep their own range (US1 scenario 3).
    for (int p = 32; p <= 39; ++p) {
        const auto own = theory::instrumentForTrack(TrackRole::Bass, p);
        const auto judged = theory::instrumentForRangeCheck(song(), TrackRole::Bass, p);
        CHECK_MSG(own.source == theory::RangeSource::Program && judged.profile == own.profile && judged.source == own.source,
                  "bass program " + std::to_string(p));
    }

    // Planted fault: today's lookup judges the cello as the bass default synth_bass E1..G4 and passes E1.
    const auto planted = theory::instrumentInSong(cello, TrackRole::Bass, 42);
    CHECK(planted.profile->name == "synth_bass" && planted.source == theory::RangeSource::RoleDefault);
    CHECK_MSG(!objects(cello, planted), "the planted lookup must pass the cello, so this case catches it");
    return 0;
}

// ---- AC-2: the range used is named, also when it passes ----
int ac02() {
    Composition c = song();
    Track& drums = addTrack(c, "DRUMS", TrackRole::Drums, 0, 9);
    addNote(c, drums, 0, 36);
    Track& lead = addTrack(c, "LEAD", TrackRole::Lead, 120, 1);  // program 120 is not catalogued
    addNote(c, lead, 0, 72);
    Track& bass = addTrack(c, "BASS", TrackRole::Bass, 33, 2);
    addNote(c, bass, 0, 36);
    const GateResult g = hardGate(c, GateConfig{});
    CHECK(g.passed);
    CHECK(g.ranges.size() == 2);  // drums are not range-checked
    CHECK(g.ranges[0].track == "LEAD" && g.ranges[0].instrument == "synth_lead" && g.ranges[0].low == 36 &&
          g.ranges[0].high == 96 && g.ranges[0].source == "role_default");
    CHECK(g.ranges[1].track == "BASS" && g.ranges[1].instrument == "electric_bass" && g.ranges[1].source == "program");

    const Json j = gateRangesJson(g);
    CHECK(j["version"].asInt() == 2);
    CHECK(j["tracks"].asArray().size() == 2);
    CHECK(j["tracks"].asArray()[0]["source"].asString() == "role_default");

    // A program in two roles: its own role first (81 is the arp synth for an arpeggio), the first entry in a third role.
    CHECK(theory::instrumentForRangeCheck(song(), TrackRole::Arpeggio, 81).profile->name == "arp_synth");
    CHECK(theory::instrumentForRangeCheck(song(), TrackRole::Lead, 81).profile->name == "synth_lead");
    const auto pad81 = theory::instrumentForRangeCheck(song(), TrackRole::Pad, 81);
    CHECK(pad81.profile->name == "synth_lead" && pad81.source == theory::RangeSource::Program);
    // The drum kit (program 0) is never a range: program 0 in another role is the piano.
    CHECK(theory::catalogueInstrumentForProgram(0) && theory::catalogueInstrumentForProgram(0)->name == "acoustic_piano");
    CHECK(theory::catalogueInstrumentForProgram(120) == nullptr);

    // Planted fault: a listing that keeps only the tracks with a reason says nothing about a passing song.
    std::vector<RangeUse> failingOnly;
    CHECK_MSG(failingOnly.size() != g.ranges.size(), "the planted listing must differ, so this case catches it");
    return 0;
}

// ---- AC-3: tuned and opened songs keep their range ----
int ac03() {
    Composition tuned = oneTrack(TrackRole::Bass, 33, {24, 26, 27, 31});  // C1 D1 Eb1 G1
    tuned.metadata[theory::kLowTunedMetadata] = "drop_c";
    const GateResult t = hardGate(tuned, GateConfig{});
    CHECK(t.passed);
    CHECK(t.ranges.size() == 1 && t.ranges[0].source == "tuning" && t.ranges[0].low == 24);
    // Planted fault: the lookup without the tuning step judges the electric bass E1..G4 and objects to C1.
    CHECK_MSG(objects(tuned, theory::instrumentForTrack(TrackRole::Bass, 33)), "the planted lookup must object, so this case catches it");
    // Known limit (lead, 2026-12-22), not the wanted behaviour: in a low-tuned song another instrument in the bass role (a
    // cello, PROGRAM 42) is judged by the tuned bass range, as before, although a cello cannot play below C2 (36). This
    // case only protects "as before" until a later entry fixes it. Planted fault: a changed verdict (the cello's own
    // range) objects to C1, so this case would notice any change.
    Composition tunedCello = oneTrack(TrackRole::Bass, 42, {24, 26, 27, 31});
    tunedCello.metadata[theory::kLowTunedMetadata] = "drop_c";
    const GateResult tc = hardGate(tunedCello, GateConfig{});
    CHECK(tc.passed);
    CHECK(tc.ranges.size() == 1 && tc.ranges[0].source == "tuning" && tc.ranges[0].low == 24);
    CHECK_MSG(objects(tunedCello, {theory::catalogueInstrumentForProgram(42), theory::RangeSource::Program}),
              "the planted order must object, so this case catches it");

    Composition opened = oneTrack(TrackRole::Bass, 38, {23, 28, 31});  // B0 from a MIDI file
    opened.metadata[kSourceKey] = "smf-import";
    CHECK(readFromFile(opened));
    const GateResult o = hardGate(opened, GateConfig{});
    CHECK(o.passed);
    CHECK(o.ranges.size() == 1 && o.ranges[0].instrument == "synth_bass" && o.ranges[0].low == 23);

    // A synth program catalogued for another role (81, synth lead) in the bass role of an opened song: the widened synth
    // bass range still comes first.
    Composition openedLead = oneTrack(TrackRole::Bass, 81, {23, 28});
    openedLead.metadata[kSourceKey] = "smf-import";
    const GateResult ol = hardGate(openedLead, GateConfig{});
    CHECK(ol.passed);
    CHECK(ol.ranges.size() == 1 && ol.ranges[0].low == 23);
    // Planted fault: the other role's instrument before the opened rule (synth lead from C2) objects to B0.
    CHECK_MSG(objects(openedLead, {theory::catalogueInstrumentForProgram(81), theory::RangeSource::Program}),
              "the planted order must object, so this case catches it");
    return 0;
}

// ---- AC-4: verdicts name the version; the lookup that makes notes is unchanged ----
int ac04() {
    const GateResult pass = hardGate(oneTrack(TrackRole::Bass, 38, {28}), GateConfig{});
    const GateResult fail = hardGate(oneTrack(TrackRole::Bass, 42, {28}), GateConfig{});
    CHECK(pass.passed && !fail.passed);
    CHECK(pass.rangeCheckVersion == 2 && fail.rangeCheckVersion == 2);
    CHECK(gateRangesJson(fail)["version"].asInt() == 2);
    // FR-005: the composer's lookup and the catalogue lookup keep today's answers.
    const auto making = theory::instrumentInSong(song(), TrackRole::Bass, 42);
    CHECK(making.profile->name == "synth_bass" && making.source == theory::RangeSource::RoleDefault);
    const auto cello = theory::instrumentForTrack(TrackRole::Strings, 42);
    CHECK(cello.profile->name == "cello" && cello.source == theory::RangeSource::Program);
    CHECK(theory::instrumentForTrack(TrackRole::Bass, 0).profile->name == "synth_bass");
    // Planted fault: the version left at 1 is caught by the checks above.
    static_assert(kRangeCheckVersion != 1, "the version must have risen");
    return 0;
}

// The verdict of a quality report as a reader takes it: the version that gave it (absent = 1, a package made before
// MG-4139), or 0 when the report carries no verdict. Planted faults are fed through the same reader.
int reportVersion(const std::string& text) {
    auto j = Json::parse(text);
    if (!j.ok() || !j.value().contains("hardGatePassed")) return 0;
    return j.value().contains("hardGateRangeCheckVersion") ? static_cast<int>(j.value()["hardGateRangeCheckVersion"].asInt()) : 1;
}

int ac05() {
    namespace fs = std::filesystem;
    const fs::path root = fs::temp_directory_path() / ("mg4139_export_" + std::to_string(std::random_device{}()));
    fs::create_directories(root);
    exporter::BundleOptions bo;
    bo.renderAudio = false;
    bo.includeVariations = false;
    bo.includeMusicXml = false;
    auto report = [&](const Composition& c, const char* name) -> std::string {
        auto b = exporter::exportBundle(c, nullptr, root.string(), name, bo);
        if (!b.ok()) return "export failed: " + b.error().message;
        std::ifstream in(fs::path(b.value().directory) / "quality_report.json", std::ios::binary);
        std::stringstream ss;
        ss << in.rdbuf();
        return ss.str();
    };
    const std::string cello = report(oneTrack(TrackRole::Bass, 42, {28, 29, 33, 38}), "cello");
    const std::string synth = report(oneTrack(TrackRole::Bass, 38, {28, 29, 33, 38}), "synth");
    std::error_code ec;
    fs::remove_all(root, ec);
    CHECK_MSG(has(cello, "\"hardGatePassed\": false") && reportVersion(cello) == kRangeCheckVersion, cello);
    CHECK_MSG(has(synth, "\"hardGatePassed\": true") && reportVersion(synth) == kRangeCheckVersion, synth);
    // Planted fault: the same report without the field reads as version 1, a verdict of the old check.
    std::string old = cello;
    const auto at = old.find("\"hardGateRangeCheckVersion\"");
    CHECK(at != std::string::npos);
    old.erase(at, old.find('\n', at) + 1 - at);
    CHECK_MSG(reportVersion(old) == 1 && reportVersion(old) != kRangeCheckVersion, old);
    return 0;
}
// ---- T026: the lint's gate range is the range check's (a cello in the bass role is linted as a cello) ----
std::string plan(int program) {
    return "MGL 1\nCOMPOSITION \"Lint Range\"\nTEMPO 90\nKEY D_MINOR\nMETER 4/4\nSECTION VERSE 2 BARS { TYPE verse }\nHARMONY { Dm | Bb }\n"
           "THEME LOW { MOTIF E1 F1 A1 D2; RHYTHM 1/4 1/4 1/4 1/4 }\nTRACK BASS { ROLE bass; THEME LOW; PROGRAM " +
           std::to_string(program) + " }\n";
}
std::vector<std::string> lintRangeFindings(int program) {
    const auto parsed = mgl::parseAny(plan(program));
    std::vector<std::string> out;
    if (!parsed.ok()) { out.push_back("parse failed"); return out; }
    for (const auto& f : mgl::lintPlan(*parsed.document).findings)
        if (f.rule == "lint.range.role_gate") out.push_back(f.message);
    return out;
}
int ac06() {
    const auto cello = lintRangeFindings(42);
    CHECK_MSG(cello.size() == 1, std::to_string(cello.size()));
    CHECK_MSG(has(cello[0], "(cello C2..E5 (36..76))") && has(cello[0], "E1..D2 (28..38)"), cello[0]);
    // The hard gate judges the same track by the same range.
    const GateResult g = hardGate(oneTrack(TrackRole::Bass, 42, {28, 29, 33, 38}), GateConfig{});
    const auto reasons = rangeReasons(g);
    CHECK(!reasons.empty() && has(reasons.front(), "cello range C2..E5 (36..76"));
    const auto synth = lintRangeFindings(38);
    CHECK_MSG(synth.empty(), synth.empty() ? "" : synth.front());
    // Planted fault: the old lookup (instrumentForTrack, the role default for PROGRAM 42 in the bass role) accepts the theme.
    const theory::ResolvedInstrument old = theory::instrumentForTrack(TrackRole::Bass, 42);
    CHECK(old.source == theory::RangeSource::RoleDefault && old.profile->low <= 28 && old.profile->high >= 38);
    const theory::ResolvedInstrument now = theory::instrumentForRangeCheck(nullptr, TrackRole::Bass, 42);
    CHECK(now.source == theory::RangeSource::Program && now.profile->name == "cello");
    return 0;
}
}  // namespace

MG_TEST_MAIN_ARGS(mg4139_range_check_check, int argc, char** argv) {
    const std::string name = argc > 1 ? argv[1] : "";
    int rc = 1;
    if (name == "ac01") rc = ac01();
    else if (name == "ac02") rc = ac02();
    else if (name == "ac03") rc = ac03();
    else if (name == "ac04") rc = ac04();
    else if (name == "ac05") rc = ac05();
    else if (name == "ac06") rc = ac06();
    else CHECK_MSG(false, "unknown case " + name);
    if (rc != 0) return 1;
    std::printf("mg4139_range_check_check %s: OK\n", name.c_str());
    return 0;
}
