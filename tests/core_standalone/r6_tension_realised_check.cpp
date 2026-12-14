// MG-673: section TENSION is realised as a curve in density, register and dynamics, or flagged as declared
// but not realised. Planted TENSION values on the frozen R6-004 songs (tests/fixtures/r6/main/songs), seeds 1-3:
// Spearman(declared, realised section tension index) >= 0.7 per song and seed and every component > 0 (spec FR-003,
// SC-001). Also: a monotone 0.9 vs 0.1 pair with register and duplicate checks, byte identity of songs without TENSION
// (hashes from the pre-feature behaviour (main 7ab065e2 plus the MG-673 red-phase stubs, which change no output)) and of TENSION 0.5, drums dynamics-only, the ne_* engines read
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

// sha256 of the seed-1 MIDI of every plan item 004 song, captured from the pre-feature behaviour (main 7ab065e2 plus the MG-673 red-phase stubs, which change no output) (none of these
// songs declares TENSION or CADENCE, so the feature must not move them: spec US1-4, FR-007).
const std::map<std::string, std::string> kPreFeature = {
    {"main-01.mgl", "53572fdcf6f80a19f10b2f714ef113f1f5ad19e5741fc54f5fa6c6a48a79f758"},
    {"main-02.mgl", "a7809f0a3c3d79a78737e49e42078b2dc71d7d8dae3998410929826d1c111c5d"},
    {"main-03.mgl", "55e37e894348c048b854667c177e7fe44013a57e77e846779e8eaee78bee6072"},
    {"main-04.mgl", "e1462b66b8fc09a5bd08258077fe1875d0dc34c2ee5b25434158ba79db1c6e33"},
    {"main-05.mgl", "876974b9839d334b0bc444d982bec425a31b6ea71e4cc019c7ea70e8ad988ca9"},
    {"main-06.mgl", "29ab418f0766e86d7f6db537f16539d45558bce82147b860b98ce8c19b7086ea"},
    {"main-07.mgl", "39ad5964494c3678151e5c44e76abcfc506612a87754b71a0595bd4ffb9474cc"},
    {"main-08.mgl", "881c8a1767840571a318269aa2837e849d074afc159b40d39a5f6ef697024905"},
    {"main-09.mgl", "4f21a334e7a3ed8889bbc66369746bbedb16f643b826772db0bdf3f57b878f63"},
    {"main-10.mgl", "467522000e72c2ca2a3f29e6b6e1e8a7fccdd72cd6eaca42e9e81b1ec415e17c"},
    {"main-11.mgl", "60bd86d8784efc58058964f4ebd20e57bf500a3d315bb34905abd57ea2f13cca"},
    {"main-12.mgl", "ca5c7dc34eea24fe6c3447e982986a9076b01f7e89c04bac1736b3a6ed09bce2"},
    {"main-13.mgl", "77d9ab46b9d42c41da520dfcd6a203c4292d84e485f0781554b5d44b135b3293"},
    {"main-14.mgl", "e8741899fff26600aef3e60b73f8254710dac9d62f1b1e1a66b8f4dfd54742fe"},
    {"main-15.mgl", "b458e0d9bdaaaf4a166c32583cce66be2b9864f800edf4308aa76f501aee72bd"},
    {"main-16.mgl", "27e83b9568d3e908857689e946d9887f447f092abbbee875178a807e51cbfd9d"},
    {"main-17.mgl", "26512841508d2b04236d3fa9e32ac76ee8eeb6897279b20674af31e017990290"},
    {"main-18.mgl", "c7ea8ab1125703bcc5d7d86249abc3f43511a6ea05407bd229c474908a9bce8e"},
    {"main-19.mgl", "5e950be58c7e9150873c6b892fc669fc1b9ec17a66e79d68e51cb7484cf50d15"},
    {"main-20.mgl", "58ff417d3bc6f8c2b893c7dfdf7a8931835bc89de174c9de102501256a6761d2"},
    {"main-21.mgl", "3becbc472ff609e6a05f56426a1ff3804471a1d0f3ae35a5eff1fb99b7bc7ea6"},
    {"main-22.mgl", "673358f1d8964a84d602c6e4c8af566ec39f66f00e37bd5b0c726973aaff9b8e"},
    {"main-23.mgl", "06e4f950b85d53c862ee46335015ef50938a6bedb4c7d3af134761f05805ca2e"},
    {"main-24.mgl", "9df1498fd1d9a4a6f32233521bc0ca3ff5474879e0a41b3216d17714e8b793f5"},
};

// Version 2 (MG-894): the 24 songs declare section ENERGY other than 0.5, so the section ENERGY velocity factor changed
// their velocities (onsets, pitches and durations unchanged). Taken with --print-hashes after MG-894; version 1 above is
// kept (a determinism pin is never changed in place). The test checks version 2 and that version 1 no longer matches.
const std::map<std::string, std::string> kPreFeatureMg894 = {
    {"main-01.mgl", "5d6dcfb7ea700fb60d6af3f7424bc150e4146a53a5b9454b4d08d44f27739341"},
    {"main-02.mgl", "295bb1d30f56ae6c4037a3aa2dd3e092d89641b0d8037688ab745c72fe55accd"},
    {"main-03.mgl", "52491f24ccb1fec0d58c4ff84eadb9cd9a021be196d57a11be50c5afe9acba97"},
    {"main-04.mgl", "5095f03612df58e95a0aa0a42a78dfef94919a46f8ca2a1c39b0ba80d925d350"},
    {"main-05.mgl", "16e459b3b54e39a9f04b267012f84cf427ff4e15df5ba762872008f0b50d5bfd"},
    {"main-06.mgl", "d1e3fb20e09711b4f63fdadefba9315529b59fc78c4bdd5e9c7fb22e5e610958"},
    {"main-07.mgl", "c6ff16f974c7abbda1d6c9480a8093acbe60678471518c8bd78d277970e2a7e0"},
    {"main-08.mgl", "20bd0d1542d81ca51edf99b29fcdf09b9c5779f72a91741ff3dc840cbb15b6db"},
    {"main-09.mgl", "363fc213f2c92ab9ab3af008c627c94a9e751575650e9eeb51946f8a32baa876"},
    {"main-10.mgl", "8b1b4a300ddea253ab031aac73849884cb02b6c05f14e529216f90f70f5b7120"},
    {"main-11.mgl", "e187188f17a848dd328d0474beeced133f78c517291a829e1c25461445d28b43"},
    {"main-12.mgl", "25031e9633026688045c60304fbe256ab81be6290d7bb0a1ec1411be9397d1d2"},
    {"main-13.mgl", "a712c6e3716990a791c482dab1e69039d9d155131779af2b2bb36468b7982d44"},
    {"main-14.mgl", "1e2b6a9e14280eb016fed9bf3b95e4f62e1cf3df8c60ea9a4a39f60f31c916da"},
    {"main-15.mgl", "11e8f37d4cff58c8485a658b1cba0c13a6d9e8804f700970c2fc45fc4a7e34e7"},
    {"main-16.mgl", "8379dcc33ebc7f0d909e72ccb813348004d0c9a3e93dcc5de9f2db71c09f7db3"},
    {"main-17.mgl", "7206eb765d0a1b24da6a4b0c30e74cc07f002601c56ad9d62ae923894f3fd8f2"},
    {"main-18.mgl", "81497c1c7a4879cff96f1dfea370716af869930812f0cc4ab06e4a11f0ef1067"},
    {"main-19.mgl", "e5b0bc9d14c0320a62a1b6f39d5ca4432c9a0c63c00a2360b1cd55d4557f1b8b"},
    {"main-20.mgl", "e58079e86c7c3549531a90fc58b08e44b5eb39819d7d7f4e5ee1d228f489cd49"},
    {"main-21.mgl", "9564d38165bf0236cd70acb7b7634ab29ae269e78acf4e2db473e63dc10c4d9c"},
    {"main-22.mgl", "59a4731baa97f83198babb9275992ee787f5d78469d3caa0cb16f6532277cb1c"},
    {"main-23.mgl", "578bfd1975ba1ef420e82df587a5a5df111a348b5f6ea69d1046d00153930cd4"},
    {"main-24.mgl", "ca7b05fb446e03ba3b1e8617c21d951a12bb6d5dfd3c251c4b9ffcde87c1bc1d"},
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

// The kPreFeature pins are SMF export version 2 hashes (taken before chore RP-178 made version 3 the default). This
// check guards the musical output of MG-673, not the export format, so it hashes version 2 bytes explicitly (as
// tests/unit/test_mgl_corpus.cpp does): version 3 changes the key signature of modal songs (main-06 A mixolydian)
// without any change to the composition. Version 3 bytes are covered by core.smf_modal_key_signature and core.smf_declared_meta.
std::string scoreSha(const Composition& c) { return sha256Hex(midi::writeSmf(midi::compositionToSmf(c, midi::SmfExportVersion::V2))); }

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
    CHECK(kPreFeatureMg894.size() == songs.size());
    for (const auto& p : songs) {
        const std::string text = readFile(p);
        CHECK(text.find("TENSION") == std::string::npos && text.find("CADENCE") == std::string::npos);
        auto r = run(text, 1);
        CHECK(r.ok());
        CHECK_MSG(scoreSha(*r.composition) == kPreFeatureMg894.at(p.filename().string()), p.filename().string());
        CHECK_MSG(scoreSha(*r.composition) != kPreFeature.at(p.filename().string()), p.filename().string());  // version 1
    }

    // ---- US1-1, US1-2: planted curves on the plan item 004 songs, seeds 1-3 ----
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
            // a realised TENSION is never flagged; a section no pitched ENGINE track plays is flagged exactly once (US3-1,
            // US3-2, US3-4)
            for (int i = 0; i < n; ++i) {
                const std::string path = "/sections/" + std::to_string(i) + "/tension";
                const std::string& name = doc.sections[static_cast<std::size_t>(i)].name;
                bool plays = false;
                for (const auto& ts : doc.tracks) {
                    const bool listed = ts.sections.empty() || std::find(ts.sections.begin(), ts.sections.end(), name) != ts.sections.end();
                    const bool muted = std::any_of(ts.overrides.begin(), ts.overrides.end(), [&](const SectionOverride& o) { return o.section == name && o.mute; });
                    const Track* ct = track(*r.composition, ts.name);
                    plays = plays || (listed && !muted && engineIn(ts, name) && ct && pitched(ct->role));
                }
                CHECK_MSG(countAt(r.diagnostics, path) == (plays ? 0u : 1u), p.filename().string() + path);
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
