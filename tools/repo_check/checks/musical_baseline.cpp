// mg_repo_check musical-baseline (MG-1010, Round 8 F06-b, R8F06-AC04).
//
// musical-baseline --cases FILE --dumps DIR [--identity FILE] --out DIR
//   Reads the case table (mg.musical_cases/1: case, preset, requested tempo, requested key NOTE:mode) and, per case,
//   the event dump DIR/<case>.json written by the independent SMF reader (mg_oracle_smf --dump, MG-861). From the dump
//   only: the tempo in effect at tick 0 (meta 0x51; none at tick 0 means the MIDI default 120 BPM, marked
//   `default (no tempo event)`), the number of further tempo events, pitched note-ons (velocity above 0, channel index
//   other than 9) and drum note-ons (channel index 9). Pitched notes are measured against the requested key for the
//   whole file: in-scale fraction and out-of-scale pitch classes with counts. Key-signature and text events (the
//   generator's own description of the music) are never read, nor is any project file or plan. The record
//   (mg.musical_baseline/1, musical_baseline.tsv) has no score, rank or grade and states that nothing was auditioned.
//   The baseline records and does not judge: a measured case exits 0 whatever its deviation; a failed case (dump
//   missing or unreadable) exits 1; input errors exit 2.
#include <array>
#include <cmath>
#include <cstdio>
#include <iostream>
#include <map>
#include <set>

#include "repo_check.h"

namespace mg::repo_check {
namespace {

constexpr const char* kScope = "not auditioned (no listening in this baseline)";
constexpr std::array<const char*, 12> kPcNames = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};

std::string fmt3(double v) {
    char buf[64];
    std::snprintf(buf, sizeof buf, "%.3f", v);
    std::string s = buf;
    if (s == "-0.000") s = "0.000";
    return s;
}

int pitchClass(const std::string& name) {
    static const std::map<std::string, int, std::less<>> m = {
        {"C", 0},  {"C#", 1}, {"Db", 1}, {"D", 2},  {"D#", 3}, {"Eb", 3}, {"E", 4},   {"F", 5},  {"F#", 6},
        {"Gb", 6}, {"G", 7},  {"G#", 8}, {"Ab", 8}, {"A", 9},  {"A#", 10}, {"Bb", 10}, {"B", 11}};
    const auto it = m.find(name);
    return it == m.end() ? -1 : it->second;
}

const std::vector<int>* modeIntervals(const std::string& mode) {
    static const std::map<std::string, std::vector<int>, std::less<>> m = {
        {"major", {0, 2, 4, 5, 7, 9, 11}},      {"minor", {0, 2, 3, 5, 7, 8, 10}},
        {"dorian", {0, 2, 3, 5, 7, 9, 10}},     {"phrygian", {0, 1, 3, 5, 7, 8, 10}},
        {"lydian", {0, 2, 4, 6, 7, 9, 11}},     {"mixolydian", {0, 2, 4, 5, 7, 9, 10}},
        {"locrian", {0, 1, 3, 5, 6, 8, 10}},    {"harmonic_minor", {0, 2, 3, 5, 7, 8, 11}}};
    const auto it = m.find(mode);
    return it == m.end() ? nullptr : &it->second;
}

struct Case {
    std::string name, preset, tempoText, key;
    double tempo = 0;
    std::array<bool, 12> inScale{};
};

// Parses the case table; returns false (input error) with a message.
bool readCases(const fs::path& file, std::vector<Case>* out, std::string* err) {
    const auto text = readText(file);
    if (!text) {
        *err = "cannot read the case table";
        return false;
    }
    std::set<std::string> seen;
    bool schema = false, header = false;
    for (const auto& raw : splitLines(*text)) {
        const std::string line = trim(raw);
        if (line.empty()) continue;
        if (line[0] == '#') {
            if (line == "# schema mg.musical_cases/1") schema = true;
            continue;
        }
        std::vector<std::string> f;
        std::size_t start = 0;
        for (;;) {
            const auto tab = line.find('\t', start);
            f.push_back(trim(line.substr(start, tab == std::string::npos ? std::string::npos : tab - start)));
            if (tab == std::string::npos) break;
            start = tab + 1;
        }
        if (!header) {
            if (f.size() != 4 || f[0] != "case" || f[1] != "preset" || f[2] != "tempo" || f[3] != "key") {
                *err = "case table header must be case, preset, tempo, key";
                return false;
            }
            header = true;
            continue;
        }
        if (f.size() != 4 || f[0].empty() || f[1].empty()) {
            *err = "case table row needs four fields: " + line;
            return false;
        }
        Case c{f[0], f[1], f[2], f[3]};
        char* end = nullptr;
        c.tempo = std::strtod(c.tempoText.c_str(), &end);
        if (end == c.tempoText.c_str() || *end != '\0' || !(c.tempo > 0)) {
            *err = "case " + c.name + ": tempo must be a positive number";
            return false;
        }
        const auto colon = c.key.find(':');
        const int tonic = colon == std::string::npos ? -1 : pitchClass(c.key.substr(0, colon));
        const auto* iv = colon == std::string::npos ? nullptr : modeIntervals(c.key.substr(colon + 1));
        if (tonic < 0 || !iv) {
            *err = "case " + c.name + ": unsupported key " + c.key;
            return false;
        }
        for (int i : *iv) c.inScale[static_cast<std::size_t>((tonic + i) % 12)] = true;
        if (!seen.insert(c.name).second) {
            *err = "duplicate case " + c.name;
            return false;
        }
        out->push_back(std::move(c));
    }
    if (!schema || !header) {
        *err = "case table needs the schema line mg.musical_cases/1 and a header";
        return false;
    }
    if (out->empty()) {
        *err = "case table has no cases";
        return false;
    }
    return true;
}

struct Measure {
    bool ok = false;
    std::string why;
    bool tempoDefault = true;
    double bpm = 120.0;
    long tempoChanges = 0;
    long pitched = 0, drums = 0, inScale = 0;
    std::array<long, 12> pcCount{};
};

Measure measure(const fs::path& dump, const Case& c) {
    Measure m;
    std::error_code ec;
    if (!fs::exists(dump, ec)) {
        m.why = "no dump: generation or reading failed";
        return m;
    }
    std::string err;
    const auto j = readJson(dump, &err);
    if (!j || !j->isObject() || !(*j)["tracks"].isArray()) {
        m.why = "unreadable dump";
        return m;
    }
    long tempoEvents = 0;
    for (const auto& track : (*j)["tracks"].asArray()) {
        if (!track.isArray()) {
            m.why = "unreadable dump";
            return m;
        }
        for (const auto& ev : track.asArray()) {
            const std::string kind = ev["kind"].asString();
            if (kind == "meta" && ev["type"].asInt(-1) == 81) {
                const std::string hex = ev["data"].asString();
                if (hex.size() != 6) {
                    m.why = "malformed tempo event";
                    return m;
                }
                const long us = std::strtol(hex.c_str(), nullptr, 16);
                if (us <= 0) {
                    m.why = "malformed tempo event";
                    return m;
                }
                ++tempoEvents;
                if (ev["tick"].asInt(-1) == 0 && m.tempoDefault) {
                    m.tempoDefault = false;
                    m.bpm = 60'000'000.0 / static_cast<double>(us);
                }
            } else if (kind == "note_on" && ev["vel"].asInt(0) > 0) {
                if (ev["ch"].asInt(-1) == 9) {
                    ++m.drums;
                } else {
                    const auto pc = static_cast<std::size_t>(((ev["key"].asInt(0) % 12) + 12) % 12);
                    ++m.pitched;
                    ++m.pcCount[pc];
                    if (c.inScale[pc]) ++m.inScale;
                }
            }
        }
    }
    m.tempoChanges = tempoEvents - (m.tempoDefault ? 0 : 1);
    m.ok = true;
    return m;
}

int runMusicalBaseline(const Context& ctx) {
    const std::string casesArg = optionValue(ctx, "--cases"), dumpsArg = optionValue(ctx, "--dumps"),
                      idArg = optionValue(ctx, "--identity"), outArg = optionValue(ctx, "--out");
    if (casesArg.empty() || dumpsArg.empty() || outArg.empty()) {
        std::cout << "musical-baseline: usage: --cases FILE --dumps DIR [--identity FILE] --out DIR\n";
        return kExitError;
    }
    std::vector<Case> cases;
    std::string err;
    if (!readCases(pathFromUtf8(casesArg), &cases, &err)) {
        std::cout << "musical-baseline: " << err << "\n";
        return kExitError;
    }
    std::string build = "unknown", binary = "unknown";
    if (!idArg.empty()) {
        const auto t = readText(pathFromUtf8(idArg));
        if (!t) {
            std::cout << "musical-baseline: cannot read the identity file\n";
            return kExitError;
        }
        const auto lines = splitLines(*t);
        if (!lines.empty() && !trim(lines[0]).empty()) build = trim(lines[0]);
        if (lines.size() > 1 && !trim(lines[1]).empty()) binary = trim(lines[1]);
    }
    std::string rec = "# schema mg.musical_baseline/1\n# build " + build + "\n# binary_sha256 " + binary +
                      "\n# listener_scope " + kScope +
                      "\ncase\tpreset\trequested_tempo\trequested_key\tmeasured_tempo\ttempo_changes\t"
                      "tempo_deviation_pct\tpitched_notes\tdrum_notes\tin_scale_fraction\tout_of_scale\tstatus\n";
    std::vector<std::string> defects;
    std::size_t measured = 0;
    for (const auto& c : cases) {
        const Measure m = measure(pathFromUtf8(dumpsArg) / (c.name + ".json"), c);
        if (!m.ok) {
            rec += c.name + "\t" + c.preset + "\t" + c.tempoText + "\t" + c.key + "\t\t\t\t\t\t\t\tfailed (" + m.why +
                   ")\n";
            defects.push_back("DEFECT " + c.name + " " + m.why);
            continue;
        }
        ++measured;
        std::string oos;
        for (std::size_t pc = 0; pc < 12; ++pc) {
            if (m.pcCount[pc] == 0 || c.inScale[pc]) continue;
            if (!oos.empty()) oos += ";";
            oos += std::string(kPcNames[pc]) + ":" + std::to_string(m.pcCount[pc]);
        }
        if (oos.empty()) oos = "-";
        const double dev = (m.bpm - c.tempo) / c.tempo * 100.0;
        rec += c.name + "\t" + c.preset + "\t" + c.tempoText + "\t" + c.key + "\t" +
               (m.tempoDefault ? std::string("default (no tempo event)") : fmt3(m.bpm)) + "\t" +
               std::to_string(m.tempoChanges) + "\t" + fmt3(dev) + "\t" + std::to_string(m.pitched) + "\t" +
               std::to_string(m.drums) + "\t" +
               (m.pitched == 0 ? std::string("n/a")
                               : fmt3(static_cast<double>(m.inScale) / static_cast<double>(m.pitched))) +
               "\t" + oos + "\tmeasured\n";
    }
    std::error_code ec;
    const fs::path out = pathFromUtf8(outArg);
    fs::create_directories(out, ec);
    if (!writeText(out / "musical_baseline.tsv", rec)) {
        std::cout << "musical-baseline: cannot write into the output folder\n";
        return kExitError;
    }
    if (!defects.empty()) {
        std::cout << "musical baseline: DEFECTS " << defects.size() << "\n";
        for (const auto& d : defects) std::cout << d << "\n";
        return kExitDefects;
    }
    std::cout << "musical baseline: OK cases=" << cases.size() << " measured=" << measured << "\n";
    return kExitOk;
}

// --- self-test: planted dumps ---------------------------------------------------------------------------------

std::string note(long tick, int ch, int key, int vel) {
    return "{\"tick\": " + std::to_string(tick) + ", \"kind\": \"note_on\", \"ch\": " + std::to_string(ch) +
           ", \"key\": " + std::to_string(key) + ", \"vel\": " + std::to_string(vel) + "}";
}
std::string tempo(long tick, const char* hex) {
    return std::string("{\"tick\": ") + std::to_string(tick) + ", \"kind\": \"meta\", \"type\": 81, \"data\": \"" +
           hex + "\"}";
}
std::string dumpOf(const std::vector<std::string>& events) {
    std::string s = "{\"format\": 1, \"division\": 480, \"tracks\": [[";
    for (std::size_t i = 0; i < events.size(); ++i) s += (i ? ", " : "") + events[i];
    return s + "]]}";
}

std::string joined(const Outcome& o) {
    std::string s;
    for (const auto& l : o.lines) s += l + '\n';
    return s;
}

void musicalSelfTest(Cases& c, const Context&) {
    TempTree t("musical_baseline");
    auto p = [&](const std::string& rel) { return utf8(t.root() / rel); };
    // planted: 100 BPM (0x0927c0), 10 pitched notes in C major request of 120 BPM, 2 off-scale (C#, F#), 3 drums,
    // one velocity-0 note-on, a key-signature meta (must be ignored).
    std::vector<std::string> ev = {tempo(0, "0927c0"),
                                   "{\"tick\": 0, \"kind\": \"meta\", \"type\": 89, \"data\": \"0201\"}"};
    for (int k : {60, 62, 64, 65, 67, 69, 71, 72}) ev.push_back(note(0, 0, k, 90));
    ev.push_back(note(10, 1, 61, 80));
    ev.push_back(note(20, 1, 66, 80));
    ev.push_back(note(30, 1, 63, 0));
    for (int i = 0; i < 3; ++i) ev.push_back(note(i, 9, 36, 100));
    t.write("d/planted.json", dumpOf(ev));
    t.write("d/notempo.json", dumpOf({note(0, 0, 57, 90), note(0, 0, 60, 90)}));
    t.write("d/drumsonly.json", dumpOf({tempo(0, "07a120"), note(0, 9, 36, 100), note(5, 9, 38, 100)}));
    t.write("d/twotempo.json", dumpOf({tempo(0, "07a120"), tempo(960, "0927c0"), note(0, 0, 62, 90)}));
    t.write("d/latetempo.json", dumpOf({tempo(480, "0927c0"), note(0, 0, 61, 90)}));
    t.write("d/broken.json", "{\"tracks\": [");
    const std::string head = "# schema mg.musical_cases/1\ncase\tpreset\ttempo\tkey\n";
    t.write("ok.tsv", head + "planted\tpop\t120\tC:major\nnotempo\trnb\t90\tA:minor\ndrumsonly\ttrap\t140\tF#:minor\n"
                             "twotempo\trock\t120\tD:dorian\nlatetempo\tpop\t100\tBb:major\n");
    t.write("id.txt", "{\"engineVersion\":\"planted\"}\nabc123\n");
    Context k;
    k.root = t.root();
    k.args = {"--cases", p("ok.tsv"), "--dumps", p("d"), "--identity", p("id.txt"), "--out", p("o1")};
    const Outcome r1 = runCaptured(&runMusicalBaseline, k);
    const std::string rec = readText(t.root() / "o1" / "musical_baseline.tsv").value_or("");
    c.expect("ok-summary", r1.exit == kExitOk && r1.contains("musical baseline: OK cases=5 measured=5"), joined(r1));
    c.expect("planted-row",
             rec.find("planted\tpop\t120\tC:major\t100.000\t0\t-16.667\t10\t3\t0.800\tC#:1;F#:1\tmeasured\n") !=
                 std::string::npos,
             rec);
    c.expect("no-tempo-default",
             rec.find("notempo\trnb\t90\tA:minor\tdefault (no tempo event)\t0\t33.333\t2\t0\t1.000\t-\tmeasured") !=
                 std::string::npos,
             rec);
    c.expect("drums-only-na",
             rec.find("drumsonly\ttrap\t140\tF#:minor\t120.000\t0\t-14.286\t0\t2\tn/a\t-\tmeasured") !=
                 std::string::npos,
             rec);
    c.expect("tempo-changes", rec.find("twotempo\trock\t120\tD:dorian\t120.000\t1\t0.000\t1\t0\t1.000") !=
                                  std::string::npos,
             rec);
    c.expect("tempo-after-tick0",
             rec.find("latetempo\tpop\t100\tBb:major\tdefault (no tempo event)\t1\t20.000\t1\t0\t0.000\tC#:1\tmeasured") !=
                 std::string::npos,
             rec);
    c.expect("header-lines", rec.find("# build {\"engineVersion\":\"planted\"}\n# binary_sha256 abc123\n"
                                      "# listener_scope not auditioned (no listening in this baseline)\n") !=
                                 std::string::npos,
             rec);
    c.expect("no-score", rec.find("score") == std::string::npos && rec.find("rank") == std::string::npos &&
                             rec.find("grade") == std::string::npos,
             rec);
    c.expect("no-path", rec.find(utf8(t.root())) == std::string::npos, rec);
    k.args.back() = p("o2");
    runCaptured(&runMusicalBaseline, k);
    c.expect("byte-identical", readText(t.root() / "o2" / "musical_baseline.tsv").value_or("x") == rec);

    auto runCases = [&](const std::string& file, const std::string& body) {
        t.write(file, body);
        Context q;
        q.root = t.root();
        q.args = {"--cases", p(file), "--dumps", p("d"), "--out", p("o-" + file)};
        return runCaptured(&runMusicalBaseline, q);
    };
    const Outcome bad = runCases("broken.tsv", head + "broken\tpop\t120\tC:major\nmissing\tpop\t120\tC:major\n");
    const std::string badRec = readText(t.root() / "o-broken.tsv" / "musical_baseline.tsv").value_or("");
    c.expect("failed-exit1", bad.exit == kExitDefects && bad.contains("DEFECT broken unreadable dump") &&
                                 bad.contains("DEFECT missing no dump: generation or reading failed"),
             joined(bad));
    c.expect("failed-row", badRec.find("broken\tpop\t120\tC:major\t\t\t\t\t\t\t\tfailed (unreadable dump)") !=
                               std::string::npos,
             badRec);
    c.expect("missing-row", badRec.find("missing\tpop\t120\tC:major\t\t\t\t\t\t\t\tfailed (no dump: generation or "
                                        "reading failed)") != std::string::npos,
             badRec);
    c.expect("unknown-identity", badRec.find("# build unknown\n# binary_sha256 unknown\n") != std::string::npos);
    c.expect("bad-mode-exit2", runCases("mode.tsv", head + "planted\tpop\t120\tC:blues\n").exit == kExitError);
    c.expect("bad-note-exit2", runCases("note.tsv", head + "planted\tpop\t120\tH:major\n").exit == kExitError);
    c.expect("dup-exit2",
             runCases("dup.tsv", head + "planted\tpop\t120\tC:major\nplanted\tpop\t120\tC:major\n").exit == kExitError);
    c.expect("bad-tempo-exit2", runCases("tempo.tsv", head + "planted\tpop\t0\tC:major\n").exit == kExitError);
    c.expect("no-schema-exit2", runCases("noschema.tsv", "case\tpreset\ttempo\tkey\nplanted\tpop\t120\tC:major\n")
                                        .exit == kExitError);
    c.expect("empty-exit2", runCases("empty.tsv", head).exit == kExitError);
    Context u;
    u.root = t.root();
    c.expect("usage-exit2", runCaptured(&runMusicalBaseline, u).exit == kExitError);
}

}  // namespace

MG_REPO_CHECK(musical_baseline, "musical-baseline",
              "MG-1010: musical baseline on development input (requested tempo and key vs the file read by the "
              "independent SMF reader; objective deviations, no quality score, not auditioned)",
              runMusicalBaseline, musicalSelfTest);
}  // namespace mg::repo_check
