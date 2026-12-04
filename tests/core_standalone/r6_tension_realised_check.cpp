// MG-673 (R6-013): section TENSION is realised as a curve in density, register and dynamics, or flagged as declared
// but not realised. Planted TENSION values on the frozen R6-004 songs (tests/fixtures/r6/main/songs), seeds 1-3:
// Spearman(declared, realised section tension index) >= 0.7 per song and seed and every component > 0 (spec FR-003,
// SC-001). Also: a monotone 0.9 vs 0.1 pair with register and duplicate checks, byte identity of songs without TENSION
// (hashes from the pre-feature build of main 7ab065e2) and of TENSION 0.5, drums dynamics-only, the ne_* engines read
// the position-in-form cue, and the declared-not-realised warnings. Qt-free; every preset incl. core-only.
// Usage: r6_tension_realised_check <tests/fixtures> [--print-hashes]; prints "r6_tension_realised_check: OK".
#include "mg_test_main.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <map>
#include <numeric>
#include <optional>
#include <set>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/core/project.h"
#include "midigenesis/generators/math.h"
#include "midigenesis/midi/smf.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/directives.h"
#include "midigenesis/mgl/parser.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)
#define CHECK_MSG(x, msg) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s [%s] (%s:%d)\n", #x, std::string(msg).c_str(), __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::mgl;
namespace fs = std::filesystem;

namespace {

// sha256 of the seed-1 MIDI of every R6-004 song, captured from the pre-feature build of main 7ab065e2 (none of these
// songs declares TENSION or CADENCE, so the feature must not move them: spec US1-4, FR-007).
const std::map<std::string, std::string> kPreFeature = {
    // filled from `r6_tension_realised_check <fixtures> --print-hashes` on the pre-feature build
};

CompileResult run(const std::string& text, std::uint64_t seed = 1) {
    auto r = parseAny(text);
    if (!r.ok()) {
        for (const auto& d : r.diagnostics) std::fprintf(stderr, "%s\n", formatDiagnostic(d).c_str());
        return {};
    }
    CompileOptions o;
    o.seed = seed;
    auto c = compile(*r.document, o);
    if (!c.ok())
        for (const auto& x : c.diagnostics) std::fprintf(stderr, "%s\n", formatDiagnostic(x).c_str());
    return c;
}

std::string scoreSha(const Composition& c) { return sha256Hex(midi::writeSmf(midi::compositionToSmf(c))); }

std::string readFile(const fs::path& p) {
    std::ifstream f(p, std::ios::binary);
    std::stringstream ss;
    ss << f.rdbuf();
    return ss.str();
}

std::size_t countAt(const std::vector<mgl::Diagnostic>& ds, const std::string& path, const std::string& words = "") {
    return static_cast<std::size_t>(std::count_if(ds.begin(), ds.end(), [&](const mgl::Diagnostic& d) {
        return d.code == kNoEffectCode && d.path == path && (words.empty() || d.message.find(words) != std::string::npos);
    }));
}

bool pitched(TrackRole r) { return r != TrackRole::Drums && r != TrackRole::Percussion; }

// Adds `TENSION v` to every SECTION statement (one per line in the fixtures), in order.
std::string plant(const std::string& text, const std::vector<double>& values) {
    std::istringstream in(text);
    std::string line, out;
    std::size_t k = 0;
    char buf[32];
    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.rfind("SECTION ", 0) == 0 && k < values.size()) {
            std::snprintf(buf, sizeof buf, "TENSION %.4g", values[k++]);
            const auto close = line.rfind('}');
            if (close != std::string::npos) line = line.substr(0, close) + "; " + buf + " " + line.substr(close);
            else line += std::string(" { ") + buf + " }";
        }
        out += line + "\n";
    }
    return out;
}

// Planted curve (plan.md "Planted fixtures"): n evenly spaced values 0.1..0.9, scrambled by a fixed permutation.
std::vector<double> plantedValues(int n, int song) {
    std::vector<double> v(static_cast<std::size_t>(n));
    const int k = song % n;
    for (int i = 0; i < n; ++i) {
        const int p = std::gcd(3, n) == 1 ? (i * 3 + k) % n : (n - 1 - i + k) % n;
        v[static_cast<std::size_t>(i)] = 0.1 + 0.8 * double(p) / double(n - 1);
    }
    return v;
}

std::vector<double> ranks(const std::vector<double>& x) {
    std::vector<std::size_t> idx(x.size());
    std::iota(idx.begin(), idx.end(), 0);
    std::sort(idx.begin(), idx.end(), [&](std::size_t a, std::size_t b) { return x[a] < x[b]; });
    std::vector<double> r(x.size());
    for (std::size_t i = 0; i < idx.size();) {
        std::size_t j = i;
        while (j + 1 < idx.size() && x[idx[j + 1]] == x[idx[i]]) ++j;
        for (std::size_t m = i; m <= j; ++m) r[idx[m]] = (double(i) + double(j)) / 2.0 + 1.0;
        i = j + 1;
    }
    return r;
}

double pearson(const std::vector<double>& a, const std::vector<double>& b) {
    const double n = double(a.size());
    const double ma = std::accumulate(a.begin(), a.end(), 0.0) / n, mb = std::accumulate(b.begin(), b.end(), 0.0) / n;
    double sab = 0, saa = 0, sbb = 0;
    for (std::size_t i = 0; i < a.size(); ++i) { sab += (a[i] - ma) * (b[i] - mb); saa += (a[i] - ma) * (a[i] - ma); sbb += (b[i] - mb) * (b[i] - mb); }
    return saa > 0 && sbb > 0 ? sab / std::sqrt(saa * sbb) : 0.0;
}

double spearman(const std::vector<double>& a, const std::vector<double>& b) { return pearson(ranks(a), ranks(b)); }

// Does the track play ENGINE material in the section (IN-block ENGINE, else the track ENGINE unless an IN-block THEME)?
bool engineIn(const TrackStmt& t, const std::string& section) {
    for (const auto& o : t.overrides)
        if (o.section == section) {
            if (o.engine) return true;
            if (o.theme) return false;
        }
    return t.engine.has_value();
}

struct Realised {
    std::vector<std::size_t> sections;  // sections with sounding pitched ENGINE tracks
    std::vector<double> d, r, v, index;
};

// The realised section tension index (spec FR-003).
Realised realisedIndex(const Document& doc, const Composition& c) {
    struct Cell { double d, r, v; };
    std::map<std::string, std::map<std::size_t, Cell>> perTrack;
    int bar = 0;
    std::vector<std::pair<Tick, Tick>> span;
    std::vector<int> bars;
    for (const auto& s : doc.sections) {
        span.push_back({c.timeMap.barToTick(bar), c.timeMap.barToTick(bar + s.bars)});
        bars.push_back(s.bars);
        bar += s.bars;
    }
    for (const auto& ts : doc.tracks) {
        const Track* tr = nullptr;
        for (const auto& t : c.tracks)
            if (t.name == ts.name) tr = &t;
        if (!tr || !pitched(tr->role)) continue;
        for (std::size_t s = 0; s < doc.sections.size(); ++s) {
            if (!engineIn(ts, doc.sections[s].name)) continue;
            std::set<Tick> onsets;
            double p = 0, v = 0;
            std::size_t n = 0;
            for (const auto& x : tr->notes)
                if (x.start >= span[s].first && x.start < span[s].second) { onsets.insert(x.start); p += x.pitch; v += x.velocity; ++n; }
            if (n == 0) continue;
            perTrack[ts.name][s] = {double(onsets.size()) / bars[s], p / double(n), v / double(n)};
        }
    }
    std::map<std::size_t, std::vector<Cell>> perSection;
    for (const auto& [name, cells] : perTrack) {
        double md = 0, mr = 0, mv = 0;
        for (const auto& [s, x] : cells) { md += x.d; mr += x.r; mv += x.v; }
        const double k = double(cells.size());
        md /= k; mr /= k; mv /= k;
        for (const auto& [s, x] : cells) perSection[s].push_back({x.d / md, x.r - mr, x.v / mv});
    }
    Realised out;
    for (const auto& [s, xs] : perSection) {
        double d = 0, r = 0, v = 0;
        for (const auto& x : xs) { d += x.d; r += x.r; v += x.v; }
        const double k = double(xs.size());
        out.sections.push_back(s);
        out.d.push_back(d / k);
        out.r.push_back(r / k);
        out.v.push_back(v / k);
    }
    const auto rd = ranks(out.d), rr = ranks(out.r), rv = ranks(out.v);
    for (std::size_t i = 0; i < out.sections.size(); ++i) out.index.push_back((rd[i] + rr[i] + rv[i]) / 3.0);
    return out;
}

const Track* track(const Composition& c, const std::string& name) {
    for (const auto& t : c.tracks)
        if (t.name == name) return &t;
    return nullptr;
}

struct Surface { double onsetsPerBar = 0, meanPitch = 0, meanVelocity = 0; };
Surface surface(const Composition& c, int bars) {
    Surface s;
    double p = 0, v = 0;
    std::size_t n = 0, onsets = 0;
    for (const auto& t : c.tracks) {
        if (!pitched(t.role)) continue;
        std::set<Tick> o;
        for (const auto& x : t.notes) { o.insert(x.start); p += x.pitch; v += x.velocity; ++n; }
        onsets += o.size();
    }
    s.onsetsPerBar = double(onsets) / bars;
    s.meanPitch = n ? p / double(n) : 0;
    s.meanVelocity = n ? v / double(n) : 0;
    return s;
}

const std::string kHead = "MGL 1\nKEY C_MAJOR\nTEMPO 100\n";
const std::string kTracks =
    "TRACK BASS { ENGINE bass_root_fifth; ROLE BASS; REGISTER G1..G3 }\n"
    "TRACK KEYS { ENGINE comp_broken; ROLE PIANO; REGISTER C3..C6 }\n"
    "TRACK LEAD { ENGINE contour_arch; ROLE LEAD; REGISTER G3..C6 }\n"
    "TRACK PAD { ENGINE pad_voice_led; ROLE PAD; REGISTER C3..C6 }\n";

}  // namespace

MG_TEST_MAIN_ARGS(r6_tension_realised_check, int argc, char** argv) {
    if (argc < 2) { std::fprintf(stderr, "usage: r6_tension_realised_check <tests/fixtures> [--print-hashes]\n"); return 2; }
    const fs::path songsDir = fs::path(argv[1]) / "r6" / "main" / "songs";
    std::vector<fs::path> songs;
    for (const auto& e : fs::directory_iterator(songsDir))
        if (e.path().extension() == ".mgl") songs.push_back(e.path());
    std::sort(songs.begin(), songs.end());
    CHECK(songs.size() == 24);

    if (argc >= 3 && std::string(argv[2]) == "--print-hashes") {
        for (const auto& p : songs) {
            auto r = run(readFile(p), 1);
            CHECK(r.ok());
            std::printf("    {\"%s\", \"%s\"},\n", p.filename().string().c_str(), scoreSha(*r.composition).c_str());
        }
        return 0;
    }

    // ---- US1-4: songs without TENSION keep their bytes ----
    CHECK(kPreFeature.size() == songs.size());
    for (const auto& p : songs) {
        const std::string text = readFile(p);
        CHECK(text.find("TENSION") == std::string::npos && text.find("CADENCE") == std::string::npos);
        auto r = run(text, 1);
        CHECK(r.ok());
        CHECK_MSG(scoreSha(*r.composition) == kPreFeature.at(p.filename().string()), p.filename().string());
    }

    // ---- US1-1, US1-2: planted curves on the R6-004 songs, seeds 1-3 ----
    int used = 0;
    double minRho = 2.0;
    for (const auto& p : songs) {
        const std::string text = readFile(p);
        const auto parsed = parseAny(text);
        CHECK(parsed.ok());
        const Document& doc = *parsed.document;
        const int n = static_cast<int>(doc.sections.size());
        if (n < 4) continue;
        const int songNo = std::stoi(p.stem().string().substr(5));
        const auto values = plantedValues(n, songNo);
        const std::string planted = plant(text, values);
        const auto plantedDoc = parseAny(planted);
        CHECK(plantedDoc.ok());
        for (int i = 0; i < n; ++i) CHECK(plantedDoc.document->sections[static_cast<std::size_t>(i)].tension.has_value());
        bool eligible = true;
        for (std::uint64_t seed = 1; seed <= 3 && eligible; ++seed) {
            auto r = run(planted, seed);
            CHECK_MSG(r.ok(), p.filename().string());
            const Realised x = realisedIndex(doc, *r.composition);
            if (x.sections.size() < 4) { eligible = false; break; }
            std::vector<double> declared;
            for (std::size_t s : x.sections) declared.push_back(values[s]);
            const double rho = spearman(declared, x.index), rd = spearman(declared, x.d), rr = spearman(declared, x.r), rv = spearman(declared, x.v);
            std::printf("%s seed %llu: sections %zu rho %.3f (density %.3f register %.3f dynamics %.3f)\n", p.filename().string().c_str(),
                        static_cast<unsigned long long>(seed), x.sections.size(), rho, rd, rr, rv);
            CHECK_MSG(rho >= 0.7, p.filename().string() + " seed " + std::to_string(seed));
            CHECK_MSG(rd > 0 && rr > 0 && rv > 0, p.filename().string() + " seed " + std::to_string(seed));
            minRho = std::min(minRho, rho);
            // a realised TENSION is never flagged
            for (int i = 0; i < n; ++i) {
                const std::string path = "/sections/" + std::to_string(i) + "/tension";
                bool plays = false;
                for (const auto& ts : doc.tracks) plays = plays || engineIn(ts, doc.sections[static_cast<std::size_t>(i)].name);
                if (plays) CHECK_MSG(countAt(r.diagnostics, path, "declared but not realised") == 0, p.filename().string() + path);
            }
        }
        if (eligible) ++used;
    }
    std::printf("planted songs used: %d of 24, minimum rho %.3f\n", used, minRho);
    CHECK(used >= 12);

    // ---- US1-5: TENSION 0.5 is neutral ----
    {
        const std::string text = readFile(songs.front());
        const auto doc = parseAny(text);
        CHECK(doc.ok());
        const std::string neutral = plant(text, std::vector<double>(doc.document->sections.size(), 0.5));
        auto a = run(text, 2), b = run(neutral, 2);
        CHECK(a.ok() && b.ok() && scoreSha(*a.composition) == scoreSha(*b.composition));
    }

    // ---- US1-3: monotone pair, register and duplicates ----
    {
        const std::map<std::string, std::pair<int, int>> reg = {{"BASS", {31, 55}}, {"KEYS", {48, 84}}, {"LEAD", {55, 84}}, {"PAD", {48, 84}}};
        for (std::uint64_t seed = 1; seed <= 5; ++seed) {
            const std::string harm = "HARMONY { I | vi | IV | V | I | IV | V | I }\n";
            auto hi = run(kHead + "SECTION A 8 BARS { TENSION 0.9 }\n" + harm + kTracks, seed);
            auto lo = run(kHead + "SECTION A 8 BARS { TENSION 0.1 }\n" + harm + kTracks, seed);
            CHECK(hi.ok() && lo.ok());
            const Surface h = surface(*hi.composition, 8), l = surface(*lo.composition, 8);
            std::printf("pair seed %llu: onsets/bar %.2f vs %.2f, mean pitch %.2f vs %.2f, mean velocity %.2f vs %.2f\n",
                        static_cast<unsigned long long>(seed), h.onsetsPerBar, l.onsetsPerBar, h.meanPitch, l.meanPitch, h.meanVelocity, l.meanVelocity);
            CHECK(h.onsetsPerBar >= l.onsetsPerBar && h.meanPitch >= l.meanPitch && h.meanVelocity > l.meanVelocity);
            for (const auto* c : {&*hi.composition, &*lo.composition})
                for (const auto& t : c->tracks) {
                    const auto rg = reg.at(t.name);
                    std::set<std::pair<Tick, int>> seen;
                    for (const auto& x : t.notes) {
                        CHECK_MSG(x.pitch >= rg.first && x.pitch <= rg.second, t.name + " pitch " + std::to_string(x.pitch));
                        CHECK_MSG(seen.insert({x.start, x.pitch}).second, t.name + " duplicate at " + std::to_string(x.start));
                        CHECK(x.duration > 0);
                    }
                }
        }
    }

    // ---- US1-6: drums are shaped in dynamics only ----
    {
        const std::string drums = "TRACK DR { ENGINE drums_four_on_floor; ROLE DRUMS }\nTRACK KEYS { ENGINE comp_broken; ROLE PIANO }\n";
        auto hi = run(kHead + "SECTION A 4 BARS { TENSION 0.9 }\nHARMONY { I | IV | V | I }\n" + drums, 4);
        auto lo = run(kHead + "SECTION A 4 BARS { TENSION 0.1 }\nHARMONY { I | IV | V | I }\n" + drums, 4);
        CHECK(hi.ok() && lo.ok());
        const Track* a = track(*hi.composition, "DR");
        const Track* b = track(*lo.composition, "DR");
        CHECK(a && b && a->notes.size() == b->notes.size() && !a->notes.empty());
        double va = 0, vb = 0;
        for (std::size_t i = 0; i < a->notes.size(); ++i) {
            CHECK(a->notes[i].start == b->notes[i].start && a->notes[i].pitch == b->notes[i].pitch);
            va += a->notes[i].velocity;
            vb += b->notes[i].velocity;
        }
        CHECK(va > vb);
    }

    // ---- US1-7: the narrative-energy engines read the position-in-form cue ----
    {
        const auto& reg = gen::GeneratorRegistry::builtin();
        gen::StrategyInput in;
        in.role = TrackRole::Lead;
        in.startBar = 0;
        in.bars = 8;
        in.low = 55;
        in.high = 84;
        const auto plain = reg.run("ne_piecewise_target", in, RandomStream(9));
        CHECK(plain.ok());
        gen::StrategyInput withPos = in;
        withPos.form.sectionIndex = 1;
        withPos.form.sectionCount = 3;
        const auto pos = reg.run("ne_piecewise_target", withPos, RandomStream(9));
        CHECK(pos.ok() && pos.value() == plain.value());  // a cue without tension changes nothing
        gen::StrategyInput hiIn = in, loIn = in;
        hiIn.form.tension = 0.9;
        loIn.form.tension = 0.1;
        const auto h = reg.run("ne_piecewise_target", hiIn, RandomStream(9));
        const auto l = reg.run("ne_piecewise_target", loIn, RandomStream(9));
        CHECK(h.ok() && l.ok());
        const auto stats = [](const std::vector<Note>& v) {
            double p = 0, vel = 0;
            for (const auto& x : v) { p += x.pitch; vel += x.velocity; }
            return std::make_tuple(v.size(), p / double(v.size()), vel / double(v.size()));
        };
        const auto [nh, ph, vh] = stats(h.value());
        const auto [nl, pl, vl] = stats(l.value());
        std::printf("ne_piecewise_target cue 0.9 vs 0.1: notes %zu vs %zu, pitch %.2f vs %.2f, velocity %.2f vs %.2f\n", nh, nl, ph, pl, vh, vl);
        CHECK(nh > nl && ph > pl && vh > vl);
    }

    // ---- US3-1, US3-2, US3-4: declared-not-realised warnings ----
    {
        const std::string themeOnly = kHead + "SECTION A 2 BARS { TENSION 0.8 }\nSECTION B 2 BARS { TENSION 0.2 }\nTHEME M { MOTIF C5 D5 E5 G5 }\n"
                                              "TRACK L { ROLE LEAD; THEME M }\nTRACK K { ENGINE comp_broken; ROLE PIANO; SECTIONS B }\n";
        auto r = run(themeOnly);
        CHECK(r.ok());
        CHECK(countAt(r.diagnostics, "/sections/0/tension", "declared but not realised") == 1);
        CHECK(countAt(r.diagnostics, "/sections/1/tension") == 0);
        for (const auto& d : r.diagnostics)
            if (d.path == "/sections/0/tension") CHECK(d.severity == Severity::Warning && d.message.find("TENSION") != std::string::npos);
        const std::string drumsOnly = kHead + "SECTION A 2 BARS { TENSION 0.8 }\nTRACK DR { ENGINE drums_four_on_floor; ROLE DRUMS }\n";
        auto d = run(drumsOnly);
        CHECK(d.ok());
        CHECK(countAt(d.diagnostics, "/sections/0/tension", "realised as dynamics only") == 1);
        const std::string muted = kHead + "SECTION A 2 BARS { TENSION 0.3 }\nSECTION B 2 BARS\nTRACK K { ENGINE comp_broken; ROLE PIANO; IN A { MUTE } }\n";
        auto m = run(muted);
        CHECK(m.ok() && countAt(m.diagnostics, "/sections/0/tension", "declared but not realised") == 1);
        const std::string neutral = kHead + "SECTION A 2 BARS { TENSION 0.5 }\nTHEME M { MOTIF C5 D5 }\nTRACK L { ROLE LEAD; THEME M }\n";
        auto z = run(neutral);
        CHECK(z.ok() && countAt(z.diagnostics, "/sections/0/tension") == 0);
        auto ok = run(kHead + "SECTION A 4 BARS { TENSION 0.9 }\nHARMONY { I | IV | V | I }\n" + kTracks);
        CHECK(ok.ok() && countAt(ok.diagnostics, "/sections/0/tension") == 0);
    }

    std::puts("r6_tension_realised_check: OK");
    return 0;
}
