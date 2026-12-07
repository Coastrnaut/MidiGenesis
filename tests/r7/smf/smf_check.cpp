// MG-917 core.r7_smf_dump and core.r7_smf_write: the event model of `studio smf` (midigenesis/midi/smf_doc.h) against
// values pinned from the Python it replaces (scripts/experiments/smf.py, e07 compare, e64 rebuild, validity.smf_bytes,
// e59 write_smf), run once on synthetic and planted inputs only (tests/fixtures/r7/smf/expected/core_oracle.json, made
// by the scratch oracle recorded in specs/917-mg-917-studio-smf-dump-and-diff/equivalence.md; never a registered input).
//   dump:  D1 the synthetic file S1 (running status, velocity-0 note-on, program change, SysEx, controller, unmatched
//          off, same-key overlap, Latin-1 track name, duplicate tempo) reads to the smf.read events; notes, tempo and
//          metre maps equal smf.py; D2 the planted edits (identical, lost, added, velocity, shifted onset with a
//          drop report, other ppq, tempo change) compare as e07 does (F1, multiset counts, coverage); first_difference
//          equals smf.py; D3 pyRound6 equals Python round(x, 6); D4 the reader refusals; D5 JSON round trip.
//   write: W1 write(read(S1)) has smf.write's sha256; W2 rebuild with the file's own notes and with edited notes has
//          the e64 sha256; W3 writeVoices equals validity.smf_bytes and writeControl equals e59 write_smf; W4 writer
//          refusals (decreasing ticks, out-of-range values, bad hex).
//   subset: every key of WANT equals the same key of GOT's envelope result (or GOT itself without an envelope), with
//          int/double equality by value; used by the cli.r7_smf* scripts to compare CLI output with the oracle JSON.
// Usage: r7_smf_check dump|write <core_oracle.json>
//        r7_smf_check subset <got.json> <want.json>
#include "mg_test_main.h"

#include <cmath>
#include <cstdio>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/project.h"
#include "midigenesis/midi/smf_doc.h"

namespace {
using namespace mg;
namespace doc = mg::midi::doc;

int failures = 0;
void fail(const std::string& what) {
    if (failures < 80) std::printf("FAIL %s\n", what.c_str());
    ++failures;
}
#define EXPECT(cond, what) do { if (!(cond)) fail(what); } while (0)

std::vector<std::uint8_t> fromHex(const std::string& h) {
    std::vector<std::uint8_t> out;
    for (std::size_t i = 0; i + 1 < h.size(); i += 2) out.push_back(static_cast<std::uint8_t>(std::stoi(h.substr(i, 2), nullptr, 16)));
    return out;
}

// Structural equality where an int and a double of the same value are equal (Python writes 1.0 where C++ may hold 1).
bool same(const Json& a, const Json& b) {
    if (a.isNumber() && b.isNumber()) return a.asDouble() == b.asDouble();
    if (a.type() != b.type()) return false;
    if (a.isArray()) {
        if (a.size() != b.size()) return false;
        for (std::size_t i = 0; i < a.size(); ++i)
            if (!same(a.asArray()[i], b.asArray()[i])) return false;
        return true;
    }
    if (a.isObject()) {
        if (a.size() != b.size()) return false;
        for (const auto& [k, v] : a.asObject()) {
            if (!b.contains(k)) return false;
            if (!same(v, b[k])) return false;
        }
        return true;
    }
    return a.dump() == b.dump();
}

void expectSame(const Json& got, const Json& want, const std::string& what) {
    if (!same(got, want)) fail(what + ": got " + got.dump() + " want " + want.dump());
}

std::string sha(const Result<std::vector<std::uint8_t>>& r) { return r.ok() ? sha256Hex(r.value()) : "error " + r.error().code; }

doc::Doc mustRead(const std::string& hex, const std::string& what) {
    auto r = doc::read(fromHex(hex));
    if (!r.ok()) {
        fail(what + " read: " + r.error().code);
        return {};
    }
    return r.value();
}

Json mapJson2(const std::vector<std::array<std::int64_t, 2>>& m) {
    Json a = Json::array();
    for (const auto& r : m) a.push(Json(JsonArray{Json(r[0]), Json(r[1])}));
    return a;
}
Json mapJson3(const std::vector<std::array<std::int64_t, 3>>& m) {
    Json a = Json::array();
    for (const auto& r : m) a.push(Json(JsonArray{Json(r[0]), Json(r[1]), Json(r[2])}));
    return a;
}

std::vector<std::uint8_t> header(int fmt, int ntrk, int ppq) {
    return {'M', 'T', 'h', 'd', 0, 0, 0, 6, 0, static_cast<std::uint8_t>(fmt), 0, static_cast<std::uint8_t>(ntrk),
            static_cast<std::uint8_t>(ppq >> 8), static_cast<std::uint8_t>(ppq & 0xff)};
}
std::vector<std::uint8_t> track(const std::vector<std::uint8_t>& body) {
    std::vector<std::uint8_t> t = {'M', 'T', 'r', 'k', 0, 0, static_cast<std::uint8_t>(body.size() >> 8), static_cast<std::uint8_t>(body.size() & 0xff)};
    t.insert(t.end(), body.begin(), body.end());
    return t;
}
std::vector<std::uint8_t> file1(const std::vector<std::uint8_t>& body) {
    auto f = header(0, 1, 96);
    auto t = track(body);
    f.insert(f.end(), t.begin(), t.end());
    return f;
}

void runDump(const Json& o) {
    // D1 the synthetic file
    const doc::Doc s1 = mustRead(o["S1_hex"].asString(), "S1");
    expectSame(doc::toJson(s1), o["S1_dump"], "D1 S1 events");
    expectSame(doc::notesJson(doc::notes(s1)), o["S1_notes"], "D1 S1 notes");
    expectSame(mapJson2(doc::tempoMap(s1)), o["S1_tempo"], "D1 S1 tempo map");
    expectSame(mapJson3(doc::metreMap(s1)), o["S1_metre"], "D1 S1 metre map");
    // hand-checked facts of S1 (independent of the oracle): the velocity-0 note-on is an off, the Latin-1 name is raw
    EXPECT(s1.tracks.size() == 2 && s1.tracks[0].name == std::string("Con\xe9"), "D1 Latin-1 name kept as raw bytes");
    EXPECT(s1.tracks.size() == 2 && s1.tracks[1].events.size() == 9 && s1.tracks[1].events[4].kind == doc::Kind::Off, "D1 velocity-0 on is off");

    // D2 planted edits
    const doc::Doc a = mustRead(o["A_hex"].asString(), "A");
    for (const auto& [name, c] : o["cases"].asObject()) {
        const doc::Doc b = mustRead(c["b_hex"].asString(), "case " + name);
        const Json items = c["items"];
        expectSame(doc::compareNotes(a, b, &items), c["compare"], "D2 compare " + name);
    }
    const Json& cases = o["cases"];
    expectSame(doc::firstDifference(a, mustRead(cases["velocity"]["b_hex"].asString(), "velocity")), o["first_difference_velocity"], "D2 first difference velocity");
    expectSame(doc::firstDifference(a, mustRead(cases["ppq960"]["b_hex"].asString(), "ppq960")), o["first_difference_ppq960"], "D2 first difference ppq");
    EXPECT(doc::firstDifference(a, a).isNull(), "D2 first difference of a file with itself is null");
    // without a drop report, compare has no coverage fields
    const Json bare = doc::compareNotes(a, a, nullptr);
    EXPECT(!bare.contains("reported") && !bare.contains("unreported") && !bare.contains("drop_items") && bare.contains("f1"), "D2 compare without a report");

    // D3 round(x, 6)
    for (const auto& [k, v] : o["round"].asObject()) {
        const double x = std::stod(k);
        EXPECT(doc::pyRound6(x) == v.asDouble(), "D3 round(" + k + ", 6)");
    }

    // D4 refusals
    EXPECT(!doc::read(file1({0x00, 0xff, 0x58, 0x01, 0x04, 0x00, 0xff, 0x2f, 0x00})).ok(), "D4 metre payload of 1 byte refused");
    EXPECT(!doc::read(file1({0x00, 0xff, 0x58, 0x02, 0x04, 0x3f, 0x00, 0xff, 0x2f, 0x00})).ok(), "D4 metre exponent 63 refused");
    EXPECT(!doc::read(file1({0x00, 0xff, 0x51, 0x08, 1, 2, 3, 4, 5, 6, 7, 8, 0x00, 0xff, 0x2f, 0x00})).ok(), "D4 tempo payload of 8 bytes refused");
    EXPECT(doc::read(file1({0x00, 0xff, 0x58, 0x02, 0x04, 0x3e, 0x00, 0xff, 0x2f, 0x00})).ok(), "D4 metre exponent 62 read");
    EXPECT(!doc::read(fromHex("4d546864")).ok(), "D4 truncated header refused");

    // D5 JSON round trip
    auto back = doc::fromJson(doc::toJson(s1));
    EXPECT(back.ok() && doc::toJson(back.value()).dump() == doc::toJson(s1).dump(), "D5 toJson/fromJson round trip");
    auto nb = doc::notesFromJson(doc::notesJson(doc::notes(s1)));
    EXPECT(nb.ok() && nb.value() == doc::notes(s1), "D5 notes round trip");
}

void runWrite(const Json& o) {
    const doc::Doc s1 = mustRead(o["S1_hex"].asString(), "S1");
    // W1
    EXPECT(sha(doc::write(s1)) == o["S1_write_sha"].asString(), "W1 write(read(S1)) equals smf.write: " + sha(doc::write(s1)));
    // W2
    auto same1 = doc::rebuild(s1, doc::notes(s1));
    EXPECT(same1.ok() && sha(doc::write(same1.value())) == o["S1_rebuild_identity_sha"].asString(), "W2 rebuild with own notes equals e64");
    auto edits = doc::notesFromJson(o["S1_rebuild_edit_notes"]);
    EXPECT(edits.ok(), "W2 edit notes parse");
    if (edits.ok()) {
        auto ed = doc::rebuild(s1, edits.value());
        EXPECT(ed.ok() && sha(doc::write(ed.value())) == o["S1_rebuild_edit_sha"].asString(), "W2 rebuild with edited notes equals e64");
    }
    EXPECT(!doc::rebuild(s1, {doc::Note{7, 0, 60, 10, 90, 0}}).ok(), "W2 rebuild refuses a note on a missing track");
    // W3
    EXPECT(sha(doc::writeVoices(o["voices_doc"])) == o["voices_sha"].asString(), "W3 writeVoices equals validity.smf_bytes: " + sha(doc::writeVoices(o["voices_doc"])));
    const Json& ci = o["control_in"];
    std::vector<doc::ControlNote> cn;
    for (const auto& n : ci["notes"].asArray()) cn.push_back({n.asArray()[0].asInt(), n.asArray()[1].asInt(), n.asArray()[2].asInt(), n.asArray()[3].asInt()});
    const auto ctrl = doc::writeControl(ci["tempo"].asInt(), static_cast<int>(ci["num"].asInt()), static_cast<int>(ci["den"].asInt()), cn);
    EXPECT(sha(ctrl) == o["control_sha"].asString(), "W3 writeControl equals e59 write_smf: " + sha(ctrl));
    // W4 refusals
    doc::Doc bad = s1;
    if (!bad.tracks.empty() && bad.tracks[0].events.size() >= 2) {
        bad.tracks[0].events[1].tick = 1000;  // the next event is earlier
        auto r = doc::write(bad);
        EXPECT(!r.ok() && r.error().code == "smf.doc.ticks_decrease", "W4 decreasing ticks refused");
    }
    EXPECT(!doc::eventFromJson(Json::parse(R"([0, "on", 16, 60, 90])").value()).ok() || !doc::write([] {
               doc::Doc d;
               d.tracks.push_back({"t", {doc::Event{0, doc::Kind::On, 16, 60, 90, ""}}});
               return d;
           }()).ok(),
           "W4 channel 16 refused");
    EXPECT(!doc::eventFromJson(Json::parse(R"([0, "meta", 1, "abc"])").value()).ok() || !doc::write([] {
               doc::Doc d;
               d.tracks.push_back({"t", {doc::Event{0, doc::Kind::Meta, 1, 0, 0, "abc"}}});
               return d;
           }()).ok(),
           "W4 odd hex refused");
    EXPECT(!doc::writeVoices(Json::parse(R"({"voices": [{"name": "x", "notes": [{"tick": 0, "dur": 1, "pitch": 128}]}]})").value()).ok(), "W4 voice pitch 128 refused");
    EXPECT(!doc::writeControl(1 << 24, 4, 4, {}).ok(), "W4 control tempo of 2^24 refused");
}
}  // namespace

MG_TEST_MAIN_ARGS(r7_smf_check, int argc, char** argv) {
    if (argc < 3) {
        std::printf("usage: r7_smf_check dump|write <core_oracle.json>\n");
        return 2;
    }
    const std::string mode = argv[1];
    if (mode == "subset") {
        auto load = [](const char* path) {
            std::ifstream f(path, std::ios::binary);
            std::ostringstream t;
            t << f.rdbuf();
            return Json::parse(t.str());
        };
        if (argc < 4) return 2;
        auto got = load(argv[2]), want = load(argv[3]);
        if (!got.ok() || !want.ok() || !want.value().isObject()) {
            std::printf("FAIL subset: cannot parse %s or %s\n", argv[2], argv[3]);
            return 1;
        }
        const Json& g = got.value().contains("result") ? got.value()["result"] : got.value();
        for (const auto& [k, v] : want.value().asObject()) {
            if (!g.contains(k)) fail("subset: key " + k + " missing from " + argv[2]);
            else expectSame(g[k], v, std::string("subset ") + argv[2] + " key " + k);
        }
        if (failures) return 1;
        std::printf("r7_smf_check: OK (subset)\n");
        return 0;
    }
    std::ifstream in(argv[2], std::ios::binary);
    std::ostringstream s;
    s << in.rdbuf();
    auto o = Json::parse(s.str());
    if (!o.ok()) {
        std::printf("FAIL cannot parse %s: %s\n", argv[2], o.error().message.c_str());
        return 1;
    }
    if (mode == "dump") runDump(o.value());
    else if (mode == "write") runWrite(o.value());
    else {
        std::printf("unknown mode %s\n", mode.c_str());
        return 2;
    }
    if (failures) {
        std::printf("r7_smf_check %s: %d failure(s)\n", mode.c_str(), failures);
        return 1;
    }
    std::printf("r7_smf_check: OK (%s)\n", mode.c_str());
    return 0;
}
