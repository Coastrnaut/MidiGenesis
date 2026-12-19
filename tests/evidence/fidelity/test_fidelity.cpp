// MG-3713: evidence.fidelity_compare, evidence.fidelity_members and evidence.fidelity_run. Planted synthetic MIDI only:
// one change per loss category (each found in its category and nowhere else), the seven normalisations of the
// definition's amendment 1 (each lossless), an off-grid PPQ change (a loss), member lists, and round trips through a
// stubbed product binary (this executable: `midi-export` and `stub-import` copy the file, or refuse, or change one
// velocity). Usage: mg_evidence_fidelity_test CASE [CHART [POLLER]] | midi-export IN [--dialect D] --out OUT | stub-import IN [...] --out OUT
// MG-3720: the stub logs its arguments to $MG_FIDELITY_STUB_LOG, exits 2 for dialect `usage` and sleeps on a path
// holding `hang`; POLLER is mg_evidence_poll, through which fidelity-run starts every product call.
#include "cli.h"
#include "fidelity.h"
#include "files.h"
#include "proc.h"

#include "../../support/mg_temp_dir.h"

#include "midigenesis/mgl/chart.h"

#include <algorithm>
#include <chrono>
#include <cstdint>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <string>
#include <thread>
#include <vector>

using namespace mgevidence;
using mg::Json;
namespace fid = mgevidence::fidelity;

namespace {

int failures = 0;
std::string selfPath;
std::string fixtureChart;  // argv[2]: tests/fixtures/ai_verbs/funk-small.mgchart

void check(bool good, const std::string& what) {
    if (good) return;
    ++failures;
    std::cout << "FAIL: " << what << "\n";
}

// ---- a small SMF byte writer, so encodings can be planted exactly ----
struct Ev {
    std::int64_t tick;
    std::vector<std::uint8_t> bytes;  // status byte first (meta: FF type len data)
};
struct Track { std::vector<Ev> events; };
struct Song {
    int format = 1, ppq = 480;
    std::vector<Track> tracks;
};
struct Enc {
    bool runningStatus = false, offAsVel0 = false, paddedDelta = false;
    std::int64_t eotExtra = 0;
};

void vlq(std::string& out, std::uint64_t v, bool padded) {
    std::uint8_t b[10];
    int n = 0;
    do { b[n++] = static_cast<std::uint8_t>(v & 0x7F); v >>= 7; } while (v);
    if (padded) b[n++] = 0;  // a leading 0x80 group: same value, longer encoding
    for (int i = n - 1; i >= 0; --i) out += static_cast<char>(b[i] | (i ? 0x80 : 0));
}

std::string write(const Song& s, const Enc& e = {}) {
    std::string out = "MThd";
    auto be = [&](std::uint32_t v, int bytes) { for (int i = bytes - 1; i >= 0; --i) out += static_cast<char>((v >> (8 * i)) & 0xFF); };
    be(6, 4); be(static_cast<std::uint32_t>(s.format), 2); be(static_cast<std::uint32_t>(s.tracks.size()), 2); be(static_cast<std::uint32_t>(s.ppq), 2);
    for (const auto& t : s.tracks) {
        std::string body;
        std::int64_t last = 0;
        int status = -1;
        for (auto ev : t.events) {
            auto& b = ev.bytes;
            if (e.offAsVel0 && (b[0] & 0xF0) == 0x80) { b[0] = static_cast<std::uint8_t>(0x90 | (b[0] & 0x0F)); b[2] = 0; }
            vlq(body, static_cast<std::uint64_t>(ev.tick - last), e.paddedDelta);
            last = ev.tick;
            const bool channel = b[0] < 0xF0;
            std::size_t from = 0;
            if (channel && e.runningStatus && b[0] == status) from = 1;
            status = channel ? b[0] : -1;
            body.append(b.begin() + static_cast<std::ptrdiff_t>(from), b.end());
        }
        vlq(body, static_cast<std::uint64_t>(e.eotExtra), false);
        body += "\xFF\x2F";
        body += '\0';
        out += "MTrk";
        be(static_cast<std::uint32_t>(body.size()), 4);
        out += body;
    }
    return out;
}

Ev meta(std::int64_t t, std::uint8_t type, std::vector<std::uint8_t> d) {
    std::vector<std::uint8_t> b{0xFF, type, static_cast<std::uint8_t>(d.size())};
    b.insert(b.end(), d.begin(), d.end());
    return {t, b};
}
Ev on(std::int64_t t, int ch, int p, int v) { return {t, {static_cast<std::uint8_t>(0x90 | ch), static_cast<std::uint8_t>(p), static_cast<std::uint8_t>(v)}}; }
Ev off(std::int64_t t, int ch, int p) { return {t, {static_cast<std::uint8_t>(0x80 | ch), static_cast<std::uint8_t>(p), 64}}; }
Ev cc(std::int64_t t, int ch, int n, int v) { return {t, {static_cast<std::uint8_t>(0xB0 | ch), static_cast<std::uint8_t>(n), static_cast<std::uint8_t>(v)}}; }
Ev prog(std::int64_t t, int ch, int p) { return {t, {static_cast<std::uint8_t>(0xC0 | ch), static_cast<std::uint8_t>(p)}}; }

struct NoteSpec { std::int64_t onset, dur; int pitch, vel, ch; };

// The base song: conductor (tempo, 4/4, C major, a marker), a piano part on channel 0 with a controller, drums.
struct Base {
    std::int64_t tempo = 500000;
    int tsNum = 4, keySf = 0;
    bool marker = true, controller = true, sysex = false;
    std::vector<NoteSpec> notes{{0, 480, 60, 100, 0}, {480, 480, 62, 90, 0}, {960, 240, 64, 80, 0}, {0, 120, 36, 110, 9}};
};

Song song(const Base& b, int scale = 1) {
    Song s;
    s.ppq = 480 * scale;
    Track c;
    c.events.push_back(meta(0, 0x51, {static_cast<std::uint8_t>(b.tempo >> 16), static_cast<std::uint8_t>(b.tempo >> 8), static_cast<std::uint8_t>(b.tempo)}));
    c.events.push_back(meta(0, 0x58, {static_cast<std::uint8_t>(b.tsNum), 2, 24, 8}));
    c.events.push_back(meta(0, 0x59, {static_cast<std::uint8_t>(b.keySf), 0}));
    if (b.sysex) c.events.push_back({0, {0xF0, 3, 0x7E, 0x7F, 0xF7}});
    if (b.marker) c.events.push_back(meta(960 * scale, 0x06, {'A'}));  // last: conductor events stay in tick order
    s.tracks.push_back(c);
    for (int ch : {0, 1, 9}) {
        Track t;
        std::vector<Ev> evs;
        if (ch == 0) {
            evs.push_back(prog(0, 0, 0));
            if (b.controller) evs.push_back(cc(0, 0, 7, 100));
        }
        for (const auto& n : b.notes) {
            if (n.ch != ch) continue;
            evs.push_back(on(n.onset * scale, ch, n.pitch, n.vel));
            evs.push_back(off((n.onset + n.dur) * scale, ch, n.pitch));
        }
        if (evs.empty()) continue;
        std::stable_sort(evs.begin(), evs.end(), [](const Ev& x, const Ev& y) { return x.tick < y.tick; });
        t.events = evs;
        s.tracks.push_back(t);
    }
    return s;
}

std::string countsText(const fid::Diff& d) {
    std::string s;
    for (int c = 1; c <= fid::kCategories; ++c)
        if (d.count[c]) s += " c" + std::to_string(c) + "=" + std::to_string(d.count[c]);
    return s.empty() ? " none" : s;
}

void expectOnly(const std::string& what, const std::string& a, const std::string& b, int category) {
    const fid::Diff d = fid::compareSmf(a, b);
    bool good = d.count[category] > 0;
    for (int c = 1; c <= fid::kCategories; ++c)
        if (c != category && d.count[c]) good = false;
    check(good, what + ": expected only category " + std::to_string(category) + ", got" + countsText(d));
    check(d.lossless() == (category >= 13), what + ": lossless verdict");
}

void expectLossless(const std::string& what, const std::string& a, const std::string& b) {
    const fid::Diff d = fid::compareSmf(a, b);
    check(d.lossless() && countsText(d) == " none", what + ": expected no difference, got" + countsText(d));
}

void compareCase() {
    const Base base;
    const std::string src = write(song(base));
    expectLossless("identical", src, src);
    // Amendment 1: the seven normalisations.
    expectLossless("running status", src, write(song(base), Enc{true, false, false, 0}));
    expectLossless("note-off as velocity 0", src, write(song(base), Enc{false, true, false, 0}));
    {
        Song s = song(base);
        for (auto& t : s.tracks) {  // reverse the events within every tick
            std::stable_sort(t.events.begin(), t.events.end(), [](const Ev& x, const Ev& y) { return x.tick < y.tick; });
            for (std::size_t i = 0; i < t.events.size();) {
                std::size_t j = i;
                while (j < t.events.size() && t.events[j].tick == t.events[i].tick) ++j;
                std::reverse(t.events.begin() + static_cast<std::ptrdiff_t>(i), t.events.begin() + static_cast<std::ptrdiff_t>(j));
                i = j;
            }
        }
        expectLossless("event order within a tick", src, write(s));
    }
    {
        Song s = song(base), f0;
        f0.format = 0;
        Track all;
        for (const auto& t : s.tracks) all.events.insert(all.events.end(), t.events.begin(), t.events.end());
        std::stable_sort(all.events.begin(), all.events.end(), [](const Ev& x, const Ev& y) { return x.tick < y.tick; });
        f0.tracks.push_back(all);
        expectLossless("SMF format 0", src, write(f0));
        Song r = song(base);
        std::reverse(r.tracks.begin(), r.tracks.end());
        expectLossless("track chunk order", src, write(r));
    }
    expectLossless("end-of-track position", src, write(song(base), Enc{false, false, false, 5000}));
    expectLossless("delta encoding", src, write(song(base), Enc{false, false, true, 0}));
    expectLossless("PPQ 480 to 960, exact", src, write(song(base, 2)));
    {
        Song s = song(base, 2);  // one onset one tick off the 480 grid
        for (auto& t : s.tracks)
            for (auto& e : t.events)
                if (e.tick == 1920 && (e.bytes[0] & 0xF0) == 0x90 && e.bytes[1] == 64) e.tick = 1921;
        const fid::Diff d = fid::compareSmf(src, write(s));
        check(!d.lossless(), "an off-grid PPQ change is a loss," + countsText(d));
    }
    // One planted change per category.
    check(fid::compareSmf(src, "not a midi file").count[fid::kParse] == 1, "category 1: parse failure");
    auto with = [&](auto change) { Base b; change(b); return write(song(b)); };
    expectOnly("dropped", src, with([](Base& b) { b.notes.erase(b.notes.begin() + 2); }), fid::kNoteDropped);
    expectOnly("added", src, with([](Base& b) { b.notes.push_back({1440, 240, 67, 70, 0}); }), fid::kNoteAdded);
    expectOnly("split", src, with([](Base& b) { b.notes[0].dur = 240; b.notes.push_back({240, 240, 60, 100, 0}); }), fid::kMergedSplit);
    expectOnly("pitch", src, with([](Base& b) { b.notes[1].pitch = 63; }), fid::kPitch);
    expectOnly("onset", src, with([](Base& b) { b.notes[2].onset = 1000; }), fid::kOnset);
    expectOnly("duration", src, with([](Base& b) { b.notes[0].dur = 400; }), fid::kDuration);
    expectOnly("velocity", src, with([](Base& b) { b.notes[1].vel = 91; }), fid::kVelocity);
    expectOnly("part reassigned", src, with([](Base& b) { for (int i = 0; i < 3; ++i) b.notes[static_cast<std::size_t>(i)].ch = 1; }), fid::kPart);
    expectOnly("tempo", src, with([](Base& b) { b.tempo = 600000; }), fid::kTempo);
    expectOnly("time signature", src, with([](Base& b) { b.tsNum = 3; }), fid::kTimeSig);
    expectOnly("key signature", src, with([](Base& b) { b.keySf = 1; }), fid::kKeySig);
    expectOnly("controller", src, with([](Base& b) { b.controller = false; }), fid::kPerformance);
    expectOnly("marker", src, with([](Base& b) { b.marker = false; }), fid::kText);
    expectOnly("sysex", src, with([](Base& b) { b.sysex = true; }), fid::kOther);
    // Wilson bound and draw key.
    check(fid::fixed6(fid::wilsonLower(95, 100)) == "0.888250", "Wilson lower bound of 95/100 is 0.888250, got " + fid::fixed6(fid::wilsonLower(95, 100)));
    check(fid::fixed6(fid::wilsonLower(0, 0)) == "0.000000", "Wilson bound of 0/0 is 0");
    check(fid::drawKey("ABC") == sha256("fidelity-v1:abc"), "the draw key lowercases the file sha256");
}

// ---- CLI cases ----
struct Run { int exit = 0; std::string out, err; };
Run cli(std::vector<std::string> words) {
    Run r;
    r.exit = runCli(words, r.out, r.err);
    return r;
}
std::string read(const fs::path& p) { return readBytes(p).value_or(""); }
void put(const fs::path& p, const std::string& s) {
    std::error_code ec;
    fs::create_directories(p.parent_path(), ec);
    check(atomicWrite(p, s), "write " + pathToUtf8(p));
}

const std::string kDefinition = "# synthetic fidelity definition for tests\n";

// Two set A sources (`funk` round-trips; `refuse` is refused by the stub's export) and a corpus with two fold-0
// files per source plus fold-1 rows that are never drawn.
void prepare(const fs::path& tmp) {
    put(tmp / "def.md", kDefinition);
    put(tmp / "a1.mgchart", read(fs::path(fixtureChart)));  // a synthetic funk chart from tests/fixtures
    Base other;
    other.notes[0].pitch = 65;
    put(tmp / "a2.mgchart", write(song(other)));
    put(tmp / "factory.tsv", "# id\tmgchart_path\tdialect\nsong1\ta1.mgchart\tfunk\nsong2\ta2.mgchart\trefuse\n");
    std::string corpus = "# path\tmd5\ttrack\tscore\tfold\tartist_key\tsource\tgenre\n";
    for (int i = 0; i < 6; ++i) {
        Base b;
        b.notes[1].pitch = 50 + i;
        const std::string name = "c" + std::to_string(i) + ".mid";
        put(tmp / name, write(song(b)));
        corpus += name + "\tm\tt\t1\t" + (i < 4 ? "0" : "1") + "\tk\t" + (i % 2 ? "giga" : "lakh") + "\t" + (i < 2 ? "funk" : "rock") + "\n";
    }
    put(tmp / "corpus.tsv", corpus);
}

std::vector<std::string> membersArgs(const fs::path& tmp, const fs::path& out) {
    return {"fidelity-members", "--definition", pathToUtf8(tmp / "def.md"), "--definition-sha256", sha256(kDefinition),
            "--set-a", pathToUtf8(tmp / "factory.tsv"), "--set-a-size", "2", "--set-b-corpus", pathToUtf8(tmp / "corpus.tsv"),
            "--per-source", "1", "--out-dir", pathToUtf8(out)};
}

void membersCase(const fs::path& tmp) {
    prepare(tmp);
    const Run pinned = cli({"fidelity-members", "--definition", pathToUtf8(tmp / "def.md"), "--out-dir", pathToUtf8(tmp / "x")});
    check(pinned.exit == 5, "a definition that is not the pinned research-fidelity.md is refused (exit 5)");
    const Run ok = cli(membersArgs(tmp, tmp / "m"));
    check(ok.exit == 0, "fidelity-members writes the lists: " + ok.err);
    const std::string tsv = read(tmp / "m" / "members.tsv");
    check(tsv.rfind("# definition " + sha256(kDefinition) + " test\n", 0) == 0, "members.tsv names its definition and says test");
    // fold 0 per source: lakh has c0, c2; giga has c1, c3. One per source, lowest drawKey first.
    auto lowest = [&](int x, int y) {
        const auto sx = fileSha256(tmp / ("c" + std::to_string(x) + ".mid")).value_or("");
        const auto sy = fileSha256(tmp / ("c" + std::to_string(y) + ".mid")).value_or("");
        return fid::drawKey(sx) < fid::drawKey(sy) ? x : y;
    };
    check(tsv.find("c" + std::to_string(lowest(0, 2)) + ".mid") != std::string::npos, "lakh draw takes the lowest fidelity-v1 key");
    check(tsv.find("c" + std::to_string(lowest(1, 3)) + ".mid") != std::string::npos, "giga draw takes the lowest fidelity-v1 key");
    check(tsv.find("c4.mid") == std::string::npos && tsv.find("c5.mid") == std::string::npos, "fold-1 rows are never drawn");
    const auto json = Json::parse(read(tmp / "m" / "members.json"));
    check(json && json.value()["members_sha256"].asString() == sha256(tsv) && !json.value()["definition_pinned"].asBool() &&
              !json.value()["definition_sizes"].asBool(),
          "members.json hashes the list and records the test pin and sizes");
    auto args = membersArgs(tmp, tmp / "short");
    args[12] = "3";  // --per-source 3: each source has only 2 fold-0 files
    check(cli(args).exit == 5, "a source with too few fold-0 files is refused");
    args = membersArgs(tmp, tmp / "size");
    args[8] = "3";  // --set-a-size 3 with 2 rows
    check(cli(args).exit == 5, "a set A list of the wrong size is refused");
    check(cli(membersArgs(tmp, tmp / "m")).exit == 7, "existing lists are not overwritten without --overwrite");
}

void runCase(const fs::path& tmp) {
    prepare(tmp);
    check(cli(membersArgs(tmp, tmp / "m")).exit == 0, "members");
    const std::string tsv = pathToUtf8(tmp / "m" / "members.tsv");
    const std::string sha = sha256(read(tmp / "m" / "members.tsv"));
    auto run = [&](const std::string& dir, const std::string& jobs, bool importer) {
        std::vector<std::string> w{"fidelity-run", "--members", tsv, "--members-sha256", sha, "--midigenesis", selfPath,
                                   "--out-dir", pathToUtf8(tmp / dir), "--jobs", jobs, "--set-b-dialect", "funk"};
        if (importer) { w.push_back("--import-command"); w.push_back("stub-import"); }
        return cli(w);
    };
    {
        std::vector<std::string> w{"fidelity-run", "--members", tsv, "--members-sha256", std::string(64, '0'), "--midigenesis", selfPath,
                                   "--out-dir", pathToUtf8(tmp / "wrongsha")};
        check(cli(w).exit == 5, "a members sha256 that differs is refused");
    }
    // Without an importer every member stops at the import stage (category 2), except the export refusal.
    const Run none = run("noimp", "1", false);
    check(none.exit == 0, "run without an importer: " + none.err);
    const std::string noimp = read(tmp / "noimp" / "rows.tsv");
    check(noimp.find("\tsong1\timport\t0\t") != std::string::npos && noimp.find("no_midi_to_mgchart_importer") != std::string::npos,
          "without an importer set A stops at import with category 2");
    check(noimp.find("\tsong2\texport\t0\t") != std::string::npos && noimp.find("range gate") != std::string::npos,
          "an export refusal is category 2 with the product's reason");
    // With the importer stub the round trips complete.
    const Run j1 = run("j1", "1", true), j3 = run("j3", "3", true);
    check(j1.exit == 0 && j3.exit == 0, "runs with the importer");
    const std::string rows = read(tmp / "j1" / "rows.tsv");
    check(rows == read(tmp / "j3" / "rows.tsv"), "rows are byte-identical at --jobs 1 and 3");
    check(rows.find("\tsong1\tcompare\t1\t") != std::string::npos, "set A song1 is lossless through the stub");
    check(rows.find("B\tb-lakh-0001\tcompare\t1\t") != std::string::npos && rows.find("B\tb-giga-0001\tcompare\t1\t") != std::string::npos,
          "set B members are lossless through the stub");
    const auto runJson = Json::parse(read(tmp / "j1" / "run.json"));
    check(runJson && runJson.value()["binary_sha256"].asString() == fileSha256(fs::path(selfPath)).value_or("x") &&
              runJson.value()["members_sha256"].asString() == sha,
          "run.json records the binary and the member list");
    const Run rep = cli({"fidelity-report", "--rows", pathToUtf8(tmp / "j1" / "rows.tsv"), "--run", pathToUtf8(tmp / "j1" / "run.json"),
                         "--members", tsv, "--out", pathToUtf8(tmp / "report.json")});
    check(rep.exit == 0, "report: " + rep.err);
    const std::string report = read(tmp / "report.json");
    const auto r = Json::parse(report);
    check(r && r.value()["sets"]["A"]["n"].asInt() == 2 && r.value()["sets"]["A"]["lossless"].asInt() == 1 &&
              r.value()["sets"]["A"]["end_to_end_share"].asString() == "0.500000" && r.value()["sets"]["A"]["verdict"].asString() == "fail",
          "set A: 1 of 2 lossless end to end, below 95%");
    check(r && r.value()["sets"]["B"]["conditional_share"].asString() == "1.000000" && r.value()["sets"]["B"]["verdict"].asString() == "pass",
          "set B: 2 of 2 conditional, pass at 90%");
    check(r && r.value()["sets"]["B"]["descriptive_breakdown"]["source"]["lakh"]["n"].asInt() == 1, "set B breakdown by source");
    // Hygiene: no path, folder or file name in the report.
    const std::string tmpText = pathToUtf8(tmp);
    check(report.find(tmpText) == std::string::npos && report.find(".mid") == std::string::npos && report.find(".mgchart") == std::string::npos &&
              report.find('\\') == std::string::npos,
          "the report carries no path or file name");
    // MG-3720 FR-009: --members members.json gives the same report; a members.json that does not match is refused.
    const Run viaJson = cli({"fidelity-report", "--rows", pathToUtf8(tmp / "j1" / "rows.tsv"), "--run", pathToUtf8(tmp / "j1" / "run.json"),
                             "--members", pathToUtf8(tmp / "m" / "members.json"), "--out", pathToUtf8(tmp / "report2.json")});
    check(viaJson.exit == 0 && read(tmp / "report2.json") == report, "fidelity-report --members members.json gives the same report: " + viaJson.err);
    put(tmp / "badjson" / "members.tsv", read(tmp / "m" / "members.tsv") + "\n");
    put(tmp / "badjson" / "members.json", read(tmp / "m" / "members.json"));
    const Run bad = cli({"fidelity-report", "--rows", pathToUtf8(tmp / "j1" / "rows.tsv"), "--run", pathToUtf8(tmp / "j1" / "run.json"),
                         "--members", pathToUtf8(tmp / "badjson" / "members.json"), "--out", pathToUtf8(tmp / "report3.json")});
    check(bad.exit == 5 && bad.err.find("does not hash to the members_sha256") != std::string::npos && !fs::exists(tmp / "report3.json"),
          "a members.json whose members.tsv does not match is a runner fault");
    const Run runJ = cli({"fidelity-run", "--members", pathToUtf8(tmp / "m" / "members.json"), "--members-sha256", sha, "--midigenesis",
                          selfPath, "--out-dir", pathToUtf8(tmp / "viajson"), "--set-b-dialect", "funk", "--import-command", "stub-import"});
    check(runJ.exit == 0 && read(tmp / "viajson" / "rows.tsv") == rows, "fidelity-run --members members.json runs the same rows");
    // Set B without a dialect and no --set-b-dialect: refused before anything is written.
    const Run noB = cli({"fidelity-run", "--members", tsv, "--members-sha256", sha, "--midigenesis", selfPath, "--out-dir",
                         pathToUtf8(tmp / "nob"), "--import-command", "stub-import"});
    check(noB.exit == 5 && noB.err.find("--set-b-dialect") != std::string::npos && !fs::exists(tmp / "nob" / "run.json") &&
              !fs::exists(tmp / "nob" / "rows.tsv"),
          "dialect-less set B without --set-b-dialect is a runner fault before run.json");
    const Run jazz = cli({"fidelity-run", "--members", tsv, "--members-sha256", sha, "--midigenesis", selfPath, "--out-dir",
                          pathToUtf8(tmp / "jazz"), "--set-b-dialect", "jazz"});
    check(jazz.exit == 2, "--set-b-dialect jazz is a usage error");
    const Run zero = cli({"fidelity-run", "--members", tsv, "--members-sha256", sha, "--midigenesis", selfPath, "--out-dir",
                          pathToUtf8(tmp / "zero"), "--set-b-dialect", "funk", "--stage-timeout", "0"});
    check(zero.exit == 2, "--stage-timeout 0 is a usage error");
}

// MG-3720: a hand-written member list (set B rows) and a run over it.
struct Listed { std::string id, path, sha, dialect; };
std::string memberList(const std::vector<Listed>& v) {
    std::string t = "# definition " + sha256(kDefinition) + " test\n# set\tid\tpath\tsha256\tsource\tdialect\tgenre\n";
    for (const auto& m : v) t += "B\t" + m.id + "\t" + m.path + "\t" + m.sha + "\tlakh\t" + m.dialect + "\t\n";
    return t;
}
Run runList(const fs::path& dir, const std::string& list, std::vector<std::string> extra) {
    put(dir / "members.tsv", list);
    std::vector<std::string> w{"fidelity-run", "--members", pathToUtf8(dir / "members.tsv"), "--members-sha256", sha256(list),
                               "--midigenesis", selfPath, "--out-dir", pathToUtf8(dir / "out"), "--import-command", "stub-import"};
    w.insert(w.end(), extra.begin(), extra.end());
    return cli(w);
}

void setEnv(const char* name, const std::string& value) {
#ifdef _WIN32
    _putenv_s(name, value.c_str());
#else
    setenv(name, value.c_str(), 1);
#endif
}

void runnerCase(const fs::path& tmp) {
    Base b;
    const std::string bytes = write(song(b));
    // US1/US3: a member under a folder holding '%', a space and an apostrophe (and '"' where file names allow it);
    // both stages get the set B dialect and the path byte for byte.
#ifdef _WIN32
    const fs::path odd = tmp / pathFromUtf8("a%20b c'd");
#else
    const fs::path odd = tmp / pathFromUtf8("a%20b c'd \"q\"");
#endif
    put(odd / "x.mid", bytes);
    const std::string memberPath = pathToUtf8(odd / "x.mid");
    const fs::path log = tmp / "stub.log";
    setEnv("MG_FIDELITY_STUB_LOG", pathToUtf8(log));
    const Run r = runList(odd / "list", memberList({{"x1", memberPath, sha256(bytes), ""}}), {"--set-b-dialect", "industrial"});
    setEnv("MG_FIDELITY_STUB_LOG", "");
    const std::string rows = read(odd / "list" / "out" / "rows.tsv");
    check(r.exit == 0 && rows.find("B\tx1\tcompare\t1\t") != std::string::npos, "a '%' and apostrophe path round-trips: " + r.err + rows);
    const std::string calls = read(log);
    check(calls.find("stub-import\t" + memberPath + "\t--dialect\tindustrial\t--out\t") != std::string::npos,
          "the import stage gets the member path byte for byte and --dialect industrial");
    check(calls.find("midi-export\t") != std::string::npos && calls.find("\t--dialect\tfunk") == std::string::npos,
          "the export stage gets the same dialect (no funk anywhere)");
    const auto runJson = Json::parse(read(odd / "list" / "out" / "run.json"));
    check(runJson && runJson.value()["set_b_dialect"].asString() == "industrial" && runJson.value()["stage_timeout_s"].asInt() == 600,
          "run.json records --set-b-dialect and the stage timeout");
    // US4: a product that refuses its command line (exit 2) stops the run at the probe, before run.json and rows.
    const Run usage = runList(tmp / "usage", memberList({{"u1", memberPath, sha256(bytes), "usage"}}), {});
    check(usage.exit == 5 && usage.err.find("probe") != std::string::npos && !fs::exists(tmp / "usage" / "out" / "run.json") &&
              !fs::exists(tmp / "usage" / "out" / "rows.tsv"),
          "a usage-refusing product is a runner fault before any row: " + usage.err);
    const std::string list = memberList({{"x1", memberPath, sha256(bytes), "funk"}});
    put(tmp / "missing" / "members.tsv", list);
    const Run missing = cli({"fidelity-run", "--members", pathToUtf8(tmp / "missing" / "members.tsv"), "--members-sha256", sha256(list),
                             "--midigenesis", pathToUtf8(tmp / "no-such-product.exe"), "--out-dir", pathToUtf8(tmp / "missing" / "out")});
    check(missing.exit == 5 && !fs::exists(tmp / "missing" / "out" / "run.json"), "a missing product is a runner fault before any row");
    // US4: a hang becomes a category-2 timeout row; the other row runs.
    put(tmp / "h" / "hang.mid", bytes);
    const Run hang = runList(tmp / "slowrun",
                             memberList({{"h1", pathToUtf8(tmp / "h" / "hang.mid"), sha256(bytes), "funk"}, {"x1", memberPath, sha256(bytes), "funk"}}),
                             {"--stage-timeout", "2"});
    const std::string hrows = read(tmp / "slowrun" / "out" / "rows.tsv");
    check(hang.exit == 0 && hrows.find("B\th1\timport\t0\t") != std::string::npos && hrows.find("import:timeout") != std::string::npos &&
              hrows.find("B\tx1\tcompare\t1\t") != std::string::npos,
          "a hanging stage is a timeout row (category 2) and the run goes on: " + hang.err + hrows);
    // US5: bytes that do not hash to the list's sha256 are category 1 input_sha_mismatch, with no stage run.
    const Run mism = runList(tmp / "mism", memberList({{"x1", memberPath, std::string(64, 'a'), "funk"}}), {});
    const std::string mrows = read(tmp / "mism" / "out" / "rows.tsv");
    check(mism.exit == 0 && mrows.find("B\tx1\tinput\t0\t") != std::string::npos &&
              mrows.find("input_sha_mismatch") != std::string::npos,
          "changed bytes are category 1 input_sha_mismatch: " + mrows);
}

// The stubbed product: midi-export and stub-import copy IN to OUT; dialect `refuse` refuses; dialect `bump` adds 1
// to the first note-on velocity on the way back.
int stub(int argc, char** argv) {
    if (const char* logPath = std::getenv("MG_FIDELITY_STUB_LOG"); logPath && *logPath) {
        std::string line;
        for (int i = 1; i < argc; ++i) line += (i > 1 ? "\t" : "") + std::string(argv[i]);
        std::ofstream(pathFromUtf8(logPath), std::ios::binary | std::ios::app) << line << "\n";
    }
    std::string in, outPath, dialect;
    for (int i = 2; i < argc; ++i) {
        const std::string a = argv[i];
        if (a == "--out" && i + 1 < argc) outPath = argv[++i];
        else if (a == "--dialect" && i + 1 < argc) dialect = argv[++i];
        else in = a;
    }
    if (dialect == "usage") {
        std::cerr << "error: unknown option\n";
        return 2;
    }
    if (in.find("hang") != std::string::npos) std::this_thread::sleep_for(std::chrono::seconds(60));
    if (dialect == "refuse") {
        std::cerr << "range gate: note out of range\n";
        return 5;
    }
    auto bytes = readBytes(pathFromUtf8(in));
    if (!bytes) return 3;
    if (std::string(argv[1]) == "midi-export" && bytes->rfind("MThd", 0) != 0) {
        // A chart compiles to its MIDI (and the chart text is kept beside it for the import stub); a MIDI file
        // standing in for a set B chart is copied.
        const auto compiled = mg::chart::compileChart(*bytes, mg::chart::Dialect::Funk);
        if (compiled) {
            const auto& smf = compiled.value().smf;
            return atomicWrite(pathFromUtf8(outPath), std::string(smf.begin(), smf.end())) &&
                           atomicWrite(pathFromUtf8(outPath + ".chart"), *bytes) ? 0 : 3;
        }
    } else if (auto side = readBytes(pathFromUtf8(in + ".chart"))) {
        return atomicWrite(pathFromUtf8(outPath), *side) ? 0 : 3;  // stub-import: the chart this MIDI came from
    }
    return atomicWrite(pathFromUtf8(outPath), *bytes) ? 0 : 3;
}

}  // namespace

int main(int argc, char** argv) {
    if (argc >= 2 && (std::string(argv[1]) == "midi-export" || std::string(argv[1]) == "stub-import")) return stub(argc, argv);
    if (argc < 2 || argc > 4) return 2;
    if (argc >= 3) fixtureChart = argv[2];
    if (argc == 4) setProgramPath(argv[3]);  // MG-3720: mg_evidence_poll's folder
    selfPath = argv[0];
    {
        std::error_code ec;
        const fs::path p = fs::absolute(pathFromUtf8(selfPath), ec);
        selfPath = pathToUtf8(p);
        if (!fs::exists(p, ec) && fs::exists(fs::path(pathToUtf8(p) + ".exe"), ec)) selfPath += ".exe";
    }
    const std::string name = argv[1];
    if (name == "compare") {
        compareCase();
    } else {
        mgtest::ScopedTempDir tmp("mg_fidelity_" + name + "_");
        if (tmp.path().empty()) return 2;
        if (name == "members") membersCase(tmp.path());
        else if (name == "run") {
            runCase(tmp.path());
            runnerCase(tmp.path());
        }
        else return 2;
    }
    if (failures == 0) std::cout << "fidelity " << name << ": OK\n";
    return failures == 0 ? 0 : 1;
}
