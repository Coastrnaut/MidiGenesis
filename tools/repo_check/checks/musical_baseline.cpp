// mg_repo_check musical-baseline (MG-1010, F06-b, R8F06-AC04).
//
// musical-baseline --cases FILE --dumps DIR [--identity FILE] --out DIR
//   Reads the case table (mg.musical_cases/1: case, preset, requested tempo, requested key NOTE:mode; /2 adds the
//   requested meter N/D and form label:bars,... with '-' for not requested) and, per case,
//   the event dump DIR/<case>.json written by the independent SMF reader (mg_oracle_smf --dump, MG-861). From the dump
//   only: the tempo in effect at tick 0 (meta 0x51; none at tick 0 means the MIDI default 120 BPM, marked
//   `default (no tempo event)`), the number of further tempo events, pitched note-ons (velocity above 0, channel index
//   other than 9) and drum note-ons (channel index 9). Pitched notes are measured against the requested key for the
//   whole file: in-scale fraction and out-of-scale pitch classes with counts. Key-signature and text events (the
//   generator's own description of the music) are never read, nor is any project file or plan. 2026-12-20 (AC04
//   residual): time signatures (meta 0x58) give bar positions (a time signature starts a new bar; none at tick 0 means
//   4/4); markers (0x06) and track names (0x03) are read only as labels: each marker starts a measured section whose
//   length in bars comes from ticks and whose content is the pitched note-ons inside it; roles are the names of the
//   tracks that hold note events. The record (mg.musical_baseline/2, musical_baseline.tsv) has no score, rank or grade
//   and states that nothing was auditioned.
//   The baseline records and does not judge: a measured case exits 0 whatever its deviation; a failed case (dump
//   missing or unreadable) exits 1; input errors exit 2.
#include <algorithm>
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
    std::string meterText = "-", formText = "-";
    std::vector<std::pair<std::string, long>> form;  // requested sections (label, bars); empty when not requested
};

// "N/D" with N 1..64 and D a power of two 1..64.
bool validMeter(const std::string& m) {
    const auto slash = m.find('/');
    if (slash == std::string::npos || slash == 0 || slash + 1 >= m.size()) return false;
    for (std::size_t i = 0; i < m.size(); ++i) {
        if (i != slash && (m[i] < '0' || m[i] > '9')) return false;
    }
    const long n = std::strtol(m.substr(0, slash).c_str(), nullptr, 10);
    const long d = std::strtol(m.substr(slash + 1).c_str(), nullptr, 10);
    return n >= 1 && n <= 64 && d >= 1 && d <= 64 && (d & (d - 1)) == 0;
}

// Inline "label:bars,..." (label without ':', ',', ';' or tab; bars 1..2048).
bool parseFormText(const std::string& text, std::vector<std::pair<std::string, long>>* out) {
    std::size_t start = 0;
    for (;;) {
        const auto comma = text.find(',', start);
        const std::string item = text.substr(start, comma == std::string::npos ? std::string::npos : comma - start);
        const auto colon = item.find(':');
        if (colon == std::string::npos || colon == 0 || colon + 1 >= item.size()) return false;
        const std::string label = item.substr(0, colon), bars = item.substr(colon + 1);
        if (label.find_first_of(";\t") != std::string::npos) return false;
        for (char ch : bars) {
            if (ch < '0' || ch > '9') return false;
        }
        const long b = std::strtol(bars.c_str(), nullptr, 10);
        if (bars.size() > 4 || b < 1 || b > 2048) return false;
        out->emplace_back(label, b);
        if (comma == std::string::npos) break;
        start = comma + 1;
    }
    return !out->empty();
}

// Parses the case table; returns false (input error) with a message.
bool readCases(const fs::path& file, std::vector<Case>* out, std::string* err) {
    const auto text = readText(file);
    if (!text) {
        *err = "cannot read the case table";
        return false;
    }
    std::set<std::string> seen;
    int schema = 0;  // 1 or 2
    bool header = false;
    for (const auto& raw : splitLines(*text)) {
        const std::string line = trim(raw);
        if (line.empty()) continue;
        if (line[0] == '#') {
            if (line == "# schema mg.musical_cases/1") schema = 1;
            if (line == "# schema mg.musical_cases/2") schema = 2;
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
        const std::size_t cols = schema == 2 ? 6 : 4;
        if (!header) {
            if (schema == 0) {
                *err = "case table needs the schema line mg.musical_cases/1 or /2 before the header";
                return false;
            }
            if (f.size() != cols || f[0] != "case" || f[1] != "preset" || f[2] != "tempo" || f[3] != "key" ||
                (cols == 6 && (f[4] != "meter" || f[5] != "form"))) {
                *err = cols == 6 ? "case table header must be case, preset, tempo, key, meter, form"
                                 : "case table header must be case, preset, tempo, key";
                return false;
            }
            header = true;
            continue;
        }
        if (f.size() != cols || f[0].empty() || f[1].empty()) {
            *err = "case table row needs " + std::to_string(cols) + " fields: " + line;
            return false;
        }
        Case c{f[0], f[1], f[2], f[3]};
        if (cols == 6) {
            c.meterText = f[4].empty() ? "-" : f[4];
            c.formText = f[5].empty() ? "-" : f[5];
            if (c.meterText != "-" && !validMeter(c.meterText)) {
                *err = "case " + c.name + ": meter must be N/D (N 1..64, D a power of two up to 64) or -";
                return false;
            }
            if (c.formText != "-" && !parseFormText(c.formText, &c.form)) {
                *err = "case " + c.name + ": form must be an inline label:bars,... list (bars 1..2048) or -";
                return false;
            }
        }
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
        *err = "case table needs the schema line mg.musical_cases/1 or /2 and a header";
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
    std::string meter = "default 4/4 (no time signature)";
    long meterChanges = 0;
    long bars = 0;
    std::string sections = "-", match = "-", roles = "-";
};

// Text of a meta event's hex data; tab, newline, carriage return and ';' become '_'.
std::string labelOf(const std::string& hex) {
    std::string s;
    for (std::size_t i = 0; i + 1 < hex.size(); i += 2) {
        char ch = static_cast<char>(std::strtol(hex.substr(i, 2).c_str(), nullptr, 16));
        if (ch == '\t' || ch == '\n' || ch == '\r' || ch == ';') ch = '_';
        s += ch;
    }
    return s;
}

// Bars as an integer when whole, else three decimals.
std::string fmtBars(double v) {
    const double r = std::round(v);
    if (std::fabs(v - r) < 1e-9) return std::to_string(static_cast<long long>(r));
    return fmt3(v);
}

struct Meter {
    long tick;
    long num, den;
};
struct Segment {
    long tick;
    double ticksPerBar;
    double startBar;
};

// Bar position of a tick: each time signature starts a new bar (a partial bar before it counts as one).
double barAt(const std::vector<Segment>& segs, long tick) {
    std::size_t i = 0;
    while (i + 1 < segs.size() && segs[i + 1].tick <= tick) ++i;
    return segs[i].startBar + static_cast<double>(tick - segs[i].tick) / segs[i].ticksPerBar;
}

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
    long division = static_cast<long>((*j)["division"].asInt(480));
    if (division <= 0) division = 480;
    std::vector<Meter> meters;
    std::vector<std::pair<long, std::string>> markers;
    std::vector<long> pitchedTicks;
    std::vector<std::string> roleNames;
    std::vector<std::pair<long, bool>> noteEvents;  // tick, true when the event ends a note
    for (const auto& track : (*j)["tracks"].asArray()) {
        if (!track.isArray()) {
            m.why = "unreadable dump";
            return m;
        }
        bool hasNotes = false, named = false;
        std::string trackName;
        for (const auto& ev : track.asArray()) {
            const std::string kind = ev["kind"].asString();
            const long tick = static_cast<long>(ev["tick"].asInt(0));
            if (kind == "note_on" || kind == "note_off") {
                hasNotes = true;
                noteEvents.emplace_back(tick, kind == "note_off" || ev["vel"].asInt(0) == 0);
            }
            if (kind == "meta" && ev["type"].asInt(-1) == 88) {
                const std::string hex = ev["data"].asString();
                const long num = hex.size() >= 4 ? std::strtol(hex.substr(0, 2).c_str(), nullptr, 16) : 0;
                const long pow2 = hex.size() >= 4 ? std::strtol(hex.substr(2, 2).c_str(), nullptr, 16) : -1;
                if (num <= 0 || pow2 < 0 || pow2 > 6) {
                    m.why = "malformed time signature";
                    return m;
                }
                meters.push_back({tick, num, 1L << pow2});
            } else if (kind == "meta" && ev["type"].asInt(-1) == 6) {
                markers.emplace_back(tick, labelOf(ev["data"].asString()));
            } else if (kind == "meta" && ev["type"].asInt(-1) == 3 && !named) {
                named = true;
                trackName = labelOf(ev["data"].asString());
            } else if (kind == "meta" && ev["type"].asInt(-1) == 81) {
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
                    pitchedTicks.push_back(tick);
                }
            }
        }
        if (hasNotes) roleNames.push_back(trackName.empty() ? std::string("(unnamed)") : trackName);
    }
    m.tempoChanges = tempoEvents - (m.tempoDefault ? 0 : 1);

    // Meter and bar positions.
    std::stable_sort(meters.begin(), meters.end(), [](const Meter& a, const Meter& b) { return a.tick < b.tick; });
    std::vector<Segment> segs;
    std::size_t first = 0;
    if (!meters.empty() && meters[0].tick == 0) {
        m.meter = std::to_string(meters[0].num) + "/" + std::to_string(meters[0].den);
        segs.push_back({0, static_cast<double>(division) * 4.0 * static_cast<double>(meters[0].num) /
                               static_cast<double>(meters[0].den),
                        0.0});
        first = 1;
    } else {
        segs.push_back({0, static_cast<double>(division) * 4.0, 0.0});
    }
    m.meterChanges = static_cast<long>(meters.size() - first);
    for (std::size_t i = first; i < meters.size(); ++i) {
        const auto& prev = segs.back();
        const double start = std::ceil(barAt(segs, meters[i].tick) - 1e-9);
        if (meters[i].tick == prev.tick) segs.pop_back();  // a later meter at the same tick replaces it
        segs.push_back({meters[i].tick,
                        static_cast<double>(division) * 4.0 * static_cast<double>(meters[i].num) /
                            static_cast<double>(meters[i].den),
                        start});
    }
    for (const auto& [tick, ends] : noteEvents) {
        const double pos = barAt(segs, tick);
        const long need = ends ? static_cast<long>(std::ceil(pos - 1e-9)) : static_cast<long>(std::floor(pos + 1e-9)) + 1;
        m.bars = std::max(m.bars, need);
    }

    // Sections from markers: lengths from ticks, content from pitched note-ons.
    std::stable_sort(markers.begin(), markers.end(),
                     [](const auto& a, const auto& b) { return a.first < b.first; });
    std::vector<std::pair<std::string, std::string>> measured;  // label, bars text
    std::string sec;
    for (std::size_t i = 0; i < markers.size(); ++i) {
        const double start = barAt(segs, markers[i].first);
        const bool last = i + 1 == markers.size();
        const double end = last ? static_cast<double>(m.bars) : barAt(segs, markers[i + 1].first);
        long notes = 0;
        for (long t : pitchedTicks) {
            if (t >= markers[i].first && (last || t < markers[i + 1].first)) ++notes;
        }
        const std::string len = fmtBars(end - start);
        measured.emplace_back(markers[i].second, len);
        if (!sec.empty()) sec += ";";
        sec += markers[i].second + ":" + len + ":" + std::to_string(notes);
    }
    if (!sec.empty()) m.sections = sec;
    if (!c.form.empty()) {
        bool same = measured.size() == c.form.size();
        for (std::size_t i = 0; same && i < measured.size(); ++i) {
            same = measured[i].first == c.form[i].first && measured[i].second == std::to_string(c.form[i].second);
        }
        m.match = same ? "yes" : "no";
    }
    std::string roles;
    for (const auto& r : roleNames) roles += (roles.empty() ? "" : ";") + r;
    if (!roles.empty()) m.roles = roles;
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
    std::string rec = "# schema mg.musical_baseline/2\n# build " + build + "\n# binary_sha256 " + binary +
                      "\n# listener_scope " + kScope +
                      "\ncase\tpreset\trequested_tempo\trequested_key\tmeasured_tempo\ttempo_changes\t"
                      "tempo_deviation_pct\tpitched_notes\tdrum_notes\tin_scale_fraction\tout_of_scale\trequested_meter\t"
                      "measured_meter\tmeter_changes\tmeasured_bars\trequested_sections\tmeasured_sections\t"
                      "sections_match\troles\tstatus\n";
    std::vector<std::string> defects;
    std::size_t measured = 0;
    for (const auto& c : cases) {
        const Measure m = measure(pathFromUtf8(dumpsArg) / (c.name + ".json"), c);
        if (!m.ok) {
            // measured columns stay empty; the requested meter and sections are kept for traceability
            rec += c.name + "\t" + c.preset + "\t" + c.tempoText + "\t" + c.key + "\t\t\t\t\t\t\t\t" + c.meterText +
                   "\t\t\t\t" + c.formText + "\t\t\t\tfailed (" + m.why + ")\n";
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
               "\t" + oos + "\t" + c.meterText + "\t" + m.meter + "\t" + std::to_string(m.meterChanges) + "\t" +
               std::to_string(m.bars) + "\t" + c.formText + "\t" + m.sections + "\t" + m.match + "\t" + m.roles +
               "\tmeasured\n";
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
std::string noteOff(long tick, int ch, int key) {
    return "{\"tick\": " + std::to_string(tick) + ", \"kind\": \"note_off\", \"ch\": " + std::to_string(ch) +
           ", \"key\": " + std::to_string(key) + ", \"vel\": 0}";
}
std::string meta(long tick, int type, const char* hex) {
    return std::string("{\"tick\": ") + std::to_string(tick) + ", \"kind\": \"meta\", \"type\": " +
           std::to_string(type) + ", \"data\": \"" + hex + "\"}";
}
std::string tracksOf(const std::vector<std::vector<std::string>>& tracks) {
    std::string s = "{\"format\": 1, \"division\": 480, \"tracks\": [";
    for (std::size_t t = 0; t < tracks.size(); ++t) {
        s += t ? ", [" : "[";
        for (std::size_t i = 0; i < tracks[t].size(); ++i) s += (i ? ", " : "") + tracks[t][i];
        s += "]";
    }
    return s + "]}";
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
             rec.find("planted\tpop\t120\tC:major\t100.000\t0\t-16.667\t10\t3\t0.800\tC#:1;F#:1\t-\tdefault 4/4 (no time signature)\t0\t1\t-\t-\t-\t(unnamed)\tmeasured\n") !=
                 std::string::npos,
             rec);
    c.expect("no-tempo-default",
             rec.find("notempo\trnb\t90\tA:minor\tdefault (no tempo event)\t0\t33.333\t2\t0\t1.000\t-\t-\tdefault 4/4 (no time signature)\t0\t1\t-\t-\t-\t(unnamed)\tmeasured") !=
                 std::string::npos,
             rec);
    c.expect("drums-only-na",
             rec.find("drumsonly\ttrap\t140\tF#:minor\t120.000\t0\t-14.286\t0\t2\tn/a\t-\t-\tdefault 4/4 (no time signature)\t0\t1\t-\t-\t-\t(unnamed)\tmeasured") !=
                 std::string::npos,
             rec);
    c.expect("tempo-changes", rec.find("twotempo\trock\t120\tD:dorian\t120.000\t1\t0.000\t1\t0\t1.000") !=
                                  std::string::npos,
             rec);
    c.expect("tempo-after-tick0",
             rec.find("latetempo\tpop\t100\tBb:major\tdefault (no tempo event)\t1\t20.000\t1\t0\t0.000\tC#:1\t-\tdefault 4/4 (no time signature)\t0\t1\t-\t-\t-\t(unnamed)\tmeasured") !=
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
    c.expect("failed-row", badRec.find("broken\tpop\t120\tC:major\t\t\t\t\t\t\t\t-\t\t\t\t-\t\t\t\tfailed (unreadable dump)") !=
                               std::string::npos,
             badRec);
    c.expect("missing-row", badRec.find("missing\tpop\t120\tC:major\t\t\t\t\t\t\t\t-\t\t\t\t-\t\t\t\tfailed (no dump: generation or "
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

    // 2026-12-20 (AC04 residual): meter, bars, sections and roles from a /2 table.
    // 3/4 (1440 ticks per bar): markers a at bar 0 and b at bar 2; track "keys" C4 0-1440, E4 1440-2880, G4
    // 2880-5760 (ends at bar 4); track "pad" has no notes (not a role); an unnamed drum track at 3000.
    const std::string m34 = tracksOf({{meta(0, 88, "03021808"), meta(0, 6, "61"), meta(2880, 6, "62")},
                                      {meta(0, 3, "6b657973"), note(0, 0, 60, 90), noteOff(1440, 0, 60),
                                       note(1440, 0, 64, 90), noteOff(2880, 0, 64), note(2880, 0, 67, 90),
                                       noteOff(5760, 0, 67)},
                                      {meta(0, 3, "706164")},
                                      {note(3000, 9, 36, 100), noteOff(3100, 9, 36)}});
    t.write("d/m34yes.json", m34);
    t.write("d/m34no.json", m34);
    // 4/4 then 3/4 at tick 2880 (bar position 1.5, so 3/4 starts at bar 2); markers x at 0 and y at 960 (bar 0.5);
    // one note 2880-4320 ends at bar 3.
    t.write("d/mchange.json", tracksOf({{meta(0, 88, "04021808"), meta(2880, 88, "03021808"), meta(0, 6, "78"),
                                          meta(960, 6, "79"), note(2880, 0, 60, 90), noteOff(4320, 0, 60)}}));
    t.write("d/badts.json", tracksOf({{meta(0, 88, "07"), note(0, 0, 60, 90)}}));
    const std::string head2 = "# schema mg.musical_cases/2\ncase\tpreset\ttempo\tkey\tmeter\tform\n";
    const Outcome v2 = runCases("v2.tsv", head2 + "m34yes\tpop\t120\tC:major\t3/4\ta:2,b:2\n"
                                                 "m34no\tpop\t120\tC:major\t3/4\ta:2,b:3\n"
                                                 "mchange\tpop\t120\tC:major\t-\tx:1,y:2\n");
    const std::string v2Rec = readText(t.root() / "o-v2.tsv" / "musical_baseline.tsv").value_or("");
    c.expect("v2-summary", v2.exit == kExitOk && v2.contains("musical baseline: OK cases=3 measured=3"), joined(v2));
    c.expect("v2-schema", v2Rec.find("# schema mg.musical_baseline/2\n") != std::string::npos, v2Rec);
    c.expect("meter-sections-match",
             v2Rec.find("m34yes\tpop\t120\tC:major\tdefault (no tempo event)\t0\t0.000\t3\t1\t1.000\t-\t3/4\t3/4\t0\t4\t"
                        "a:2,b:2\ta:2:2;b:2:1\tyes\tkeys;(unnamed)\tmeasured\n") != std::string::npos,
             v2Rec);
    c.expect("sections-differ", v2Rec.find("\ta:2,b:3\ta:2:2;b:2:1\tno\tkeys;(unnamed)\tmeasured\n") !=
                                    std::string::npos,
             v2Rec);
    c.expect("meter-change-fractional",
             v2Rec.find("mchange\tpop\t120\tC:major\tdefault (no tempo event)\t0\t0.000\t1\t0\t1.000\t-\t-\t4/4\t1\t3\t"
                        "x:1,y:2\tx:0.500:0;y:2.500:1\tno\t(unnamed)\tmeasured\n") != std::string::npos,
             v2Rec);
    // T017/T018: a requested form against a file without markers; a track name with ';' and a tab.
    t.write("d/nomark.json", tracksOf({{meta(0, 3, "613b620963"), note(0, 0, 60, 90), noteOff(480, 0, 60)}}));
    const Outcome nm = runCases("nomark.tsv", head2 + "nomark\tpop\t120\tC:major\t-\tx:1\n");
    c.expect("form-without-markers",
             nm.exit == kExitOk && readText(t.root() / "o-nomark.tsv" / "musical_baseline.tsv")
                                           .value_or("")
                                           .find("\t-\tdefault 4/4 (no time signature)\t0\t1\tx:1\t-\tno\ta_b_c\tmeasured\n") !=
                                       std::string::npos,
             joined(nm));
    const Outcome ts = runCases("badts.tsv", head2 + "badts\tpop\t120\tC:major\t7/8\t-\n");
    c.expect("malformed-time-signature", ts.exit == kExitDefects && ts.contains("DEFECT badts malformed time signature"),
             joined(ts));
    c.expect("failed-row-keeps-request",
             readText(t.root() / "o-badts.tsv" / "musical_baseline.tsv")
                     .value_or("")
                     .find("badts\tpop\t120\tC:major\t\t\t\t\t\t\t\t7/8\t\t\t\t-\t\t\t\tfailed (malformed time signature)") !=
                 std::string::npos);
    for (const char* m : {"7/6", "0/4", "65/4", "7/128", "7-8", "/8"}) {
        c.expect(std::string("bad-meter-exit2 ") + m,
                 runCases("meter.tsv", head2 + "m34yes\tpop\t120\tC:major\t" + m + "\t-\n").exit == kExitError);
    }
    for (const char* f : {"intro", "intro:0", ":4", "intro:4,", "a;b:4", "intro:2049", "intro:x"}) {
        c.expect(std::string("bad-form-exit2 ") + f,
                 runCases("form.tsv", head2 + "m34yes\tpop\t120\tC:major\t-\t" + f + "\n").exit == kExitError);
    }
    c.expect("v2-header-on-v1-schema-exit2",
             runCases("mixed.tsv", head + "x\tpop\t120\tC:major\t-\t-\n").exit == kExitError);
    c.expect("v1-header-on-v2-schema-exit2",
             runCases("mixed2.tsv", "# schema mg.musical_cases/2\ncase\tpreset\ttempo\tkey\nx\tpop\t120\tC:major\n")
                     .exit == kExitError);
}

}  // namespace

MG_REPO_CHECK(musical_baseline, "musical-baseline",
              "MG-1010: musical baseline on development input (requested tempo and key vs the file read by the "
              "independent SMF reader; objective deviations, no quality score, not auditioned)",
              runMusicalBaseline, musicalSelfTest);
}  // namespace mg::repo_check
