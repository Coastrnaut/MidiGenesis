// MG-618 Qt-free check: the hard gate lists every reason when it fails, resolves each track's instrument range from
// its role and PROGRAM (or names the role default it used), quotes a declared REGISTER, caps per-track range reasons
// with a summary, and exposes the reasons as JSON for the CLI and export surfaces. Written before the implementation.
#include "mg_test_main.h"
#include "mg_temp_dir.h"
#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <random>
#include <sstream>
#include <string>

#include "midigenesis/analysis/analysis.h"
#include "midigenesis/export/package.h"
#include "midigenesis/theory/theory.h"

namespace {
int failures = 0;
void check(bool ok, const char* what) {
    if (!ok) {
        std::printf("FAIL %s\n", what);
        ++failures;
    }
}
using namespace mg;
using namespace mg::analysis;

bool has(const std::string& s, const char* part) { return s.find(part) != std::string::npos; }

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

std::vector<const Diagnostic*> withCode(const GateResult& g, const char* code) {
    std::vector<const Diagnostic*> out;
    for (const auto& d : g.diagnostics)
        if (d.code == code) out.push_back(&d);
    return out;
}

Composition bassSong(int lowest, int program = 38) {
    Composition c = song();
    Track& b = addTrack(c, "BASS", TrackRole::Bass, program, 1);
    addNote(c, b, 0, lowest);
    addNote(c, b, 480, 29);
    addNote(c, b, 960, 33);
    addNote(c, b, 1440, 38);
    return c;
}
}  // namespace

MG_TEST_MAIN(gate_reasons_check) {
    std::setvbuf(stdout, nullptr, _IONBF, 0);

    // ---- instrument resolution (FR-002) ----
    {
        auto r = theory::instrumentForTrack(TrackRole::Bass, 38);
        check(r.profile && r.profile->name == "synth_bass" && r.source == theory::RangeSource::Program, "bass + program 38 -> synth_bass from PROGRAM");
        auto cello = theory::instrumentForTrack(TrackRole::Strings, 42);
        check(cello.profile && cello.profile->name == "cello" && cello.source == theory::RangeSource::Program, "strings + program 42 -> cello");
        auto unknown = theory::instrumentForTrack(TrackRole::Bass, 87);  // MG-3712: 39 is catalogued now
        check(unknown.profile && unknown.profile->name == "synth_bass" && unknown.source == theory::RangeSource::RoleDefault,
              "bass + uncatalogued program 87 -> role default");
        auto other = theory::instrumentForTrack(TrackRole::Bass, 0);  // program 0 is the piano's, another role
        check(other.profile && other.profile->name == "synth_bass" && other.source == theory::RangeSource::RoleDefault,
              "a program catalogued under another role is not used");
    }

    // ---- the lab case: D1 bass fails naming the range, E1 passes (FR-003, SC-002) ----
    {
        GateConfig cfg;
        auto d1 = hardGate(bassSong(26), cfg);
        check(!d1.passed, "D1 (26) bass fails the gate");
        auto range = withCode(d1, "gate.range");
        check(range.size() == 1, "exactly one range reason for one low note");
        if (!range.empty()) {
            const std::string& m = range[0]->message;
            check(has(m, "BASS"), "reason names the track");
            check(has(m, "D1 (26)"), "reason names the pitch with name and number");
            check(has(m, "synth_bass"), "reason names the instrument");
            check(has(m, "28..67"), "reason names the numeric range");
            check(has(m, "E1..G4"), "reason names the range as note names");
            check(has(m, "PROGRAM 38"), "reason names the PROGRAM source");
            check(has(m, "below"), "reason says below the range");
            check(range[0]->noteId != 0 && range[0]->trackId != 0, "reason locates the note and track");
        }
        auto e1 = hardGate(bassSong(28), cfg);
        check(e1.passed, "E1 (28) bass passes the gate");
    }

    // ---- role default named when PROGRAM is not catalogued for the role ----
    {
        auto g = hardGate(bassSong(26, 87), GateConfig{});  // MG-3712: 39 is catalogued now
        auto range = withCode(g, "gate.range");
        check(!g.passed && !range.empty() && has(range[0]->message, "role default") && has(range[0]->message, "PROGRAM 87"),
              "uncatalogued program: reason says the role default range was used");
    }

    // ---- declared PROGRAM honoured: cello range, not the wider strings default (US2 scenario 4) ----
    {
        Composition c = song();
        Track& s = addTrack(c, "CELLO", TrackRole::Strings, 42, 2);
        addNote(c, s, 0, 60);
        addNote(c, s, 480, 80);
        auto g = hardGate(c, GateConfig{});
        auto range = withCode(g, "gate.range");
        check(!g.passed && range.size() == 1 && has(range[0]->message, "cello") && has(range[0]->message, "36..76") && has(range[0]->message, "above"),
              "cello note 80 fails naming cello 36..76");
        c.tracks[0].program = 48;  // the strings ensemble: 28..103
        check(hardGate(c, GateConfig{}).passed, "the same note passes with the strings program");
    }

    // ---- declared REGISTER is quoted (FR-004); a reversed register is ignored ----
    {
        GateConfig cfg;
        cfg.declaredRegisters["BASS"] = DeclaredRegister{26, 50, "D1..D3"};
        auto g = hardGate(bassSong(26), cfg);
        auto range = withCode(g, "gate.range");
        check(!g.passed && !range.empty() && has(range[0]->message, "REGISTER D1..D3"), "range reason quotes the declared REGISTER");
        GateConfig inside;
        inside.declaredRegisters["BASS"] = DeclaredRegister{28, 50, "E1..D3"};
        check(hardGate(bassSong(28), inside).passed, "a REGISTER inside the PROGRAM's range passes");
        GateConfig reversed;
        reversed.declaredRegisters["BASS"] = DeclaredRegister{50, 26, "D3..D1"};
        auto rg = hardGate(bassSong(26), reversed);
        auto rr = withCode(rg, "gate.range");
        check(!rg.passed && !rr.empty() && !has(rr[0]->message, "REGISTER"), "a reversed REGISTER is ignored");
    }

    // ---- every reason: two categories at once (FR-001) ----
    {
        GateConfig cfg;
        cfg.requiredRoles = {TrackRole::Lead};
        cfg.exactBars = 4;
        auto g = hardGate(bassSong(26), cfg);
        check(!g.passed, "multi-reason song fails");
        check(!withCode(g, "gate.missing_role").empty(), "missing role reported");
        check(!withCode(g, "gate.duration").empty(), "duration reported");
        check(!withCode(g, "gate.range").empty(), "range reported alongside");
    }

    // ---- every out-of-range note, capped per track with a summary (FR-005, SC-003) ----
    {
        Composition c = song();
        Track& b = addTrack(c, "BASS", TrackRole::Bass, 38, 1);
        addNote(c, b, 0, 26);
        addNote(c, b, 960, 27);
        auto two = withCode(hardGate(c, GateConfig{}), "gate.range");
        check(two.size() == 2, "two low notes give two reasons from one run");

        Composition many = song();
        Track& m = addTrack(many, "BASS", TrackRole::Bass, 38, 1);
        for (int i = 0; i < 40; ++i) addNote(many, m, i * 120, i % 2 ? 20 : 70);  // 20 below and 20 above
        for (int i = 0; i < 4; ++i) addNote(many, m, 5000 + i * 120, 40);       // in range
        auto g = hardGate(many, GateConfig{});
        auto range = withCode(g, "gate.range");
        check(range.size() == 33, "40 bad notes: 32 note reasons plus one summary");
        if (range.size() == 33) {
            const Diagnostic& s = *range.back();
            check(s.noteId == 0, "summary has no note id");
            check(has(s.message, "40 notes"), "summary gives the total count");
            check(has(s.message, "8 not listed"), "summary says how many were not listed");
            check(has(s.message, "lowest G#0 (20)") && has(s.message, "highest A#4 (70)"), "summary gives lowest and highest");
        }
        GateConfig small;
        small.maxRangeReasonsPerTrack = 1;
        check(withCode(hardGate(c, small), "gate.range").size() == 2, "cap 1: one note reason and one summary");
    }

    // ---- unchanged exclusions ----
    {
        Composition c = song();
        Track& d = addTrack(c, "DRUMS", TrackRole::Drums, 0, 9);
        addNote(c, d, 0, 20);
        check(hardGate(c, GateConfig{}).passed, "drums are not range-checked");
        GateConfig exc;
        exc.rangeExceptions = {TrackRole::Bass};
        check(hardGate(bassSong(26), exc).passed, "range exceptions skip the role");
        GateConfig off;
        off.enforceInstrumentRanges = false;
        check(hardGate(bassSong(26), off).passed, "enforce_ranges false gives no range reason");
        Composition empty = song();
        addTrack(empty, "BASS", TrackRole::Bass, 38, 1);
        check(withCode(hardGate(empty, GateConfig{}), "gate.range").empty(), "empty track gives no range reason");
    }

    // ---- reasons JSON (FR-006, FR-007) ----
    {
        Composition bad = bassSong(26);
        auto g = hardGate(bad, GateConfig{});
        Json j = gateReasonsJson(bad, g);
        check(j.isArray() && j.asArray().size() == 1, "one reason in JSON");
        if (j.isArray() && !j.asArray().empty()) {
            const Json& r = j.asArray()[0];
            check(r["code"].asString() == "gate.range", "JSON reason code");
            check(r["track"].asString() == "BASS", "JSON reason track name");
            check(has(r["message"].asString(), "28..67"), "JSON reason message");
            check(r["tick"].asInt() == 0, "JSON reason tick");
        }
        Composition good = bassSong(28);
        check(gateReasonsJson(good, hardGate(good, GateConfig{})).asArray().empty(), "no reasons when passing");
    }

    // ---- export quality report (FR-007): reasons on failure only ----
    {
        namespace fs = std::filesystem;
        const fs::path root = fs::temp_directory_path() / ("mg618_gate_" + std::to_string(std::random_device{}()));
        const mgtest::TempGuard tempGuard(root);  // chore C49: removed on every exit, MG_KEEP_TEMP=1 keeps it
        std::error_code mk;
        fs::create_directories(root, mk);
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
        const std::string bad = report(bassSong(26), "low");
        check(has(bad, "\"hardGatePassed\": false") && has(bad, "hardGateReasons") && has(bad, "28..67"), "failing export lists hardGateReasons");
        const std::string good = report(bassSong(28), "floor");
        check(has(good, "\"hardGatePassed\": true") && !has(good, "hardGateReasons"), "passing export has no reasons list");
        std::error_code ec;
        fs::remove_all(root, ec);
    }

    if (failures) {
        std::printf("gate_reasons_check: %d failure(s)\n", failures);
        return 1;
    }
    std::printf("gate_reasons_check: OK\n");
    return 0;
}
