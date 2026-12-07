// MG-736 (R6-177) core.r6_key_modes (spec US3): profiles, worked examples, D7 key, options and refusals, undefined
// input, the structure-adherence guard and the one-estimator source scan.
//   (a) the 48 profile values equal section 12.1 of the frozen theory definitions
//       (docs/lab/engineering/rounds/round6/contracts/theory-definitions.md, copied below) and both profiles report
//       status agreed_implementations;
//   (b) worked examples 12a-12d (bass_weight 1.0, notes_only, duration), to 4 decimals;
//   (c) augmented triad C, E, G# (kk): key C major tied with E and Ab major, legacy key Ab major;
//   (d) every result's JSON carries all FR-009 fields;
//   (e) the .mid/.mgl pair of every development passage whose .mgl declares a Bass-role track: same key and scores
//       within 1e-12 at bass_weight 1.0; the number that differ at 2.0 is printed;
//   (f) refusals: key.invalid_option (NaN, inf, 0, -1) and key.unknown_option (unknown name, profile as, match
//       euclidean);
//   (g) empty and flat inputs: key null with reason, both profiles and inputs;
//   (h) structure adherence: a flat section against a requested C major fails with "flat pitch-class distribution";
//   (i) source scan of src/ and include/: the profile vectors and the 24-key rotation occur only in
//       src/analysis/key_estimate.cpp (the product estimator) and src/theory/fixtures_v1.cpp (MG-926: the frozen
//       theory-definitions section 12 procedure of the independent fixture generator, which must not use the product
//       estimator, research review I1; it only recomputes the definitions' printed worked-example values); a planted
//       copy in a temporary directory is detected.
// Qt-free, offline; every preset.
#include "mg_test_main.h"
#include "mg_temp_dir.h"

#include <cctype>
#include <cmath>
#include <cstdio>
#include <limits>
#include <set>
#include <string>
#include <vector>

#include "key_test_inputs.h"
#include "midigenesis/analysis/key_estimate.h"
#include "midigenesis/analysis/structure_adherence.h"

namespace {
using namespace mg;
using namespace mg::analysis;
namespace fs = std::filesystem;

int failures = 0;
void fail(const std::string& what) {
    if (failures < 60) std::printf("FAIL %s\n", what.c_str());
    ++failures;
}

// Section 12.1 of the frozen definitions (index 0 = tonic).
const double kKkMajor[12] = {6.35, 2.23, 3.48, 2.33, 4.38, 4.09, 2.52, 5.19, 2.39, 3.66, 2.29, 2.88};
const double kKkMinor[12] = {6.33, 2.68, 3.52, 5.38, 2.60, 3.53, 2.54, 4.75, 3.98, 2.69, 3.34, 3.17};
const double kTMajor[12] = {5.0, 2.0, 3.5, 2.0, 4.5, 4.0, 2.0, 4.5, 2.0, 3.5, 1.5, 4.0};
const double kTMinor[12] = {5.0, 2.0, 3.5, 4.5, 2.0, 4.0, 2.0, 4.5, 3.5, 2.0, 1.5, 4.0};

KeySignature K(int tonic, const char* mode) { return KeySignature{tonic, mode}; }

Composition melody(const std::vector<std::pair<int, Tick>>& notes, TrackRole role = TrackRole::Lead) {
    Composition c;
    Track t;
    t.name = "m";
    t.role = role;
    Tick at = 0;
    StableId id = 1;
    for (const auto& [p, d] : notes) {
        t.notes.push_back(Note{id++, at, d, p, 90});
        at += d;
    }
    c.tracks.push_back(t);
    return c;
}

KeyEstimateResult plain(const Composition& c, KeyProfile p) {
    KeyOptions o;
    o.mode = KeyMode::NotesOnly;
    o.profile = p;
    o.bassWeight = 1.0;
    auto r = estimateKeyWith(c, o);
    if (!r.ok()) {
        fail("plain estimate refused: " + r.error().code);
        return {};
    }
    return r.value();
}

bool near4(double v, double want) { return std::fabs(std::round(v * 1e4) / 1e4 - want) < 1e-9; }

std::string keyText(const KeySignature& k) { return std::to_string(k.tonic) + " " + k.scale; }

void expectKey(const std::string& what, const KeyEstimateResult& r, const KeySignature& key, double score,
               const KeySignature& runner, double runnerScore) {
    if (!r.key || !(*r.key == key)) fail(what + ": key " + (r.key ? keyText(*r.key) : "null") + ", want " + keyText(key));
    if (!r.score || !near4(*r.score, score)) fail(what + ": score " + (r.score ? std::to_string(*r.score) : "null"));
    if (!r.runnerUp || !(r.runnerUp->key == runner)) fail(what + ": runner-up " + (r.runnerUp ? keyText(r.runnerUp->key) : "null") + ", want " + keyText(runner));
    else if (!near4(r.runnerUp->score, runnerScore)) fail(what + ": runner-up score " + std::to_string(r.runnerUp->score));
}

// (i) Normalised text: whitespace removed, numbers without trailing zeros ("5.0" -> "5", "2.60" -> "2.6").
std::string normalise(const std::string& text) {
    std::string out;
    for (std::size_t i = 0; i < text.size();) {
        const unsigned char ch = static_cast<unsigned char>(text[i]);
        if (std::isspace(ch)) { ++i; continue; }
        const bool startsNumber = std::isdigit(ch) && (i == 0 || !(std::isalnum(static_cast<unsigned char>(text[i - 1])) || text[i - 1] == '_'));
        if (!startsNumber) { out += text[i++]; continue; }
        std::string num;
        while (i < text.size() && std::isdigit(static_cast<unsigned char>(text[i]))) num += text[i++];
        if (i + 1 < text.size() && text[i] == '.' && std::isdigit(static_cast<unsigned char>(text[i + 1]))) {
            std::string frac;
            ++i;
            while (i < text.size() && std::isdigit(static_cast<unsigned char>(text[i]))) frac += text[i++];
            while (!frac.empty() && frac.back() == '0') frac.pop_back();
            if (!frac.empty()) num += "." + frac;
        }
        out += num;
    }
    return out;
}

std::string firstFive(const double* v) {
    std::string s;
    char buf[32];
    for (int i = 0; i < 5; ++i) {
        std::snprintf(buf, sizeof buf, "%.2f", v[i]);
        s += (i ? "," : "") + normalise(buf);
    }
    return s;
}

// Files under `dir` (recursively, .h/.hpp/.cpp/.cc) whose normalised text holds one of the needles.
std::set<std::string> scan(const fs::path& base, const std::vector<std::string>& dirs, const std::vector<std::string>& needles) {
    std::set<std::string> hits;
    for (const auto& d : dirs) {
        if (!fs::is_directory(base / d)) continue;
        for (const auto& e : fs::recursive_directory_iterator(base / d)) {
            if (!e.is_regular_file()) continue;
            const std::string ext = e.path().extension().string();
            if (ext != ".h" && ext != ".hpp" && ext != ".cpp" && ext != ".cc") continue;
            const std::string n = normalise(keytest::readText(e.path()));
            for (const auto& needle : needles)
                if (n.find(needle) != std::string::npos) hits.insert(fs::relative(e.path(), base).generic_string());
        }
    }
    return hits;
}

}  // namespace

MG_TEST_MAIN_ARGS(r6_key_modes_check, int argc, char** argv) {
    if (argc < 2) {
        std::fprintf(stderr, "usage: r6_key_modes_check <repo root>\n");
        return 2;
    }
    const fs::path root = argv[1];

    // (a) profiles.
    for (int i = 0; i < 12; ++i) {
        if (keyProfileValues(KeyProfile::Kk, false)[static_cast<std::size_t>(i)] != kKkMajor[i]) fail("kk major value " + std::to_string(i));
        if (keyProfileValues(KeyProfile::Kk, true)[static_cast<std::size_t>(i)] != kKkMinor[i]) fail("kk minor value " + std::to_string(i));
        if (keyProfileValues(KeyProfile::Temperley, false)[static_cast<std::size_t>(i)] != kTMajor[i]) fail("temperley major value " + std::to_string(i));
        if (keyProfileValues(KeyProfile::Temperley, true)[static_cast<std::size_t>(i)] != kTMinor[i]) fail("temperley minor value " + std::to_string(i));
    }
    for (KeyProfile p : {KeyProfile::Kk, KeyProfile::Temperley}) {
        const auto info = keyProfileInfo(p);
        if (info.status != "agreed_implementations" || info.doi.empty() || info.citation.empty() || info.provenance.empty())
            fail("profile info of " + keyProfileName(p));
    }

    // (b) worked examples 12a-12d.
    const Composition ex12a = melody({{60, 480}, {62, 480}, {64, 480}, {65, 480}, {67, 480}, {69, 480}, {71, 480}, {72, 960}});
    expectKey("12a kk", plain(ex12a, KeyProfile::Kk), K(0, "major"), 0.9061, K(9, "minor"), 0.7142);
    {
        auto r = plain(ex12a, KeyProfile::Kk);
        if (!r.margin || !near4(*r.margin, 0.1919)) fail("12a kk margin");
    }
    expectKey("12a temperley", plain(ex12a, KeyProfile::Temperley), K(0, "major"), 0.8618, K(5, "major"), 0.6065);
    const Composition ex12b = melody({{57, 480}, {59, 480}, {60, 480}, {62, 480}, {64, 480}, {65, 480}, {67, 480}, {69, 960}});
    expectKey("12b temperley", plain(ex12b, KeyProfile::Temperley), K(9, "minor"), 0.6490, K(0, "major"), 0.6065);
    {
        auto r = plain(melody({{60, 1920}}), KeyProfile::Temperley);
        expectKey("12c temperley", r, K(0, "major"), 0.4575, K(0, "minor"), 0.4575);
        if (!r.tied || r.tiedKeys != std::vector<KeySignature>{K(0, "major"), K(0, "minor")} || !r.margin || *r.margin != 0.0)
            fail("12c: tied [C major, C minor] with margin 0");
    }
    const Composition ex12d = melody({{67, 480}, {69, 480}, {71, 480}, {72, 480}, {74, 480}, {76, 480}, {78, 480}, {79, 960}});
    expectKey("12d kk", plain(ex12d, KeyProfile::Kk), K(7, "major"), 0.9061, K(4, "minor"), 0.7142);

    // (c) augmented triad.
    {
        auto r = plain(melody({{60, 480}, {64, 480}, {68, 480}}), KeyProfile::Kk);
        if (!r.key || !(*r.key == K(0, "major"))) fail("augmented triad: key is not C major");
        if (r.tiedKeys != std::vector<KeySignature>{K(0, "major"), K(4, "major"), K(8, "major")}) fail("augmented triad: tied keys");
        if (!(r.legacyKey == K(8, "major"))) fail("augmented triad: legacy key " + keyText(r.legacyKey) + ", want Ab major");
    }

    // (d) FR-009 fields.
    const std::vector<std::string> fields = {"bass_weight", "defined", "final_root_boost", "final_root_boost_applied", "input",
                                             "key", "legacy_key", "legacy_score", "margin", "match", "mode", "profile",
                                             "profile_status", "reason", "runner_up", "score", "tied", "tied_keys"};
    for (KeyMode m : {KeyMode::Shipped, KeyMode::NotesOnly})
        for (const Composition* c : {&ex12a, &ex12b}) {
            KeyOptions o;
            o.mode = m;
            const Json j = toJson(estimateKeyWith(*c, o).value());
            for (const auto& f : fields)
                if (!j.contains(f)) fail("JSON field missing: " + f);
            if (j.asObject().size() != fields.size()) fail("JSON has unexpected fields");
        }

    // (e) .mid / .mgl pairs with a Bass-role track in the .mgl.
    std::size_t pairs = 0, differAt2 = 0;
    {
        const fs::path dev = root / "tests/r6/theory/fixtures/dev";
        for (const auto& mglPath : keytest::sortedFiles(dev, ".mgl")) {
            Composition fromMgl;
            if (!keytest::compileMgl(mglPath, fromMgl)) { fail("dev mgl does not compile: " + mglPath.filename().string()); continue; }
            bool hasBass = false;
            for (const auto& t : fromMgl.tracks) hasBass |= t.role == TrackRole::Bass;
            if (!hasBass) continue;
            const fs::path midPath = dev / (keytest::stem(mglPath, ".mgl") + ".mid");
            auto bytes = midi::readFileBytes(midPath.string());
            if (!bytes.ok()) { fail("dev mid unreadable: " + midPath.filename().string()); continue; }
            auto smf = midi::readSmf(bytes.value());
            midi::ImportReport rep;
            auto fromMid = smf.ok() ? midi::smfToComposition(smf.value(), rep) : Result<Composition>::fail("x", "x");
            if (!fromMid.ok()) { fail("dev mid does not import: " + midPath.filename().string()); continue; }
            ++pairs;
            for (KeyProfile p : {KeyProfile::Kk, KeyProfile::Temperley}) {
                const auto a = plain(fromMgl, p), b = plain(fromMid.value(), p);
                const bool same = a.key == b.key && a.score && b.score && std::fabs(*a.score - *b.score) <= 1e-12 &&
                                  a.tiedKeys == b.tiedKeys;
                if (!same) fail("mid/mgl pair differs at bass_weight 1.0: " + mglPath.filename().string());
            }
            KeyOptions o2;
            o2.mode = KeyMode::NotesOnly;
            const auto a2 = estimateKeyWith(fromMgl, o2).value(), b2 = estimateKeyWith(fromMid.value(), o2).value();
            if (!(a2.key == b2.key) || !a2.score || !b2.score || std::fabs(*a2.score - *b2.score) > 1e-12) ++differAt2;
        }
        if (pairs == 0) fail("no .mid/.mgl pair with a Bass-role track found");
    }

    // (f) refusals.
    const double bad[] = {std::numeric_limits<double>::quiet_NaN(), std::numeric_limits<double>::infinity(), 0.0, -1.0};
    for (double v : bad) {
        KeyOptions o;
        o.bassWeight = v;
        auto r = estimateKeyWith(ex12a, o);
        if (r.ok() || r.error().code != "key.invalid_option" || r.error().message.find("bass_weight") == std::string::npos)
            fail("bass_weight " + std::to_string(v) + " not refused with key.invalid_option");
        KeyOptions o2;
        o2.finalRootBoost = v;
        auto r2 = estimateKeyWith(ex12a, o2);
        if (r2.ok() || r2.error().code != "key.invalid_option" || r2.error().message.find("final_root_boost") == std::string::npos)
            fail("final_root_boost " + std::to_string(v) + " not refused with key.invalid_option");
    }
    for (const char* text : {R"({"colour":"red"})", R"({"profile":"as"})", R"({"match":"euclidean"})"}) {
        auto j = Json::parse(text).value();
        auto r = keyOptionsFromJson(j);
        if (r.ok() || r.error().code != "key.unknown_option") fail(std::string("not refused as key.unknown_option: ") + text);
    }
    {
        auto r = keyOptionsFromJson(Json::parse(R"({"mode":"notes_only","profile":"temperley","input":"count","match":"pearson","bass_weight":1,"final_root_boost":1.5})").value());
        if (!r.ok() || r.value().mode != KeyMode::NotesOnly || r.value().profile != KeyProfile::Temperley ||
            r.value().input != KeyInput::Count || r.value().bassWeight != 1.0 || r.value().finalRootBoost != 1.5)
            fail("keyOptionsFromJson does not read a valid option set");
        auto bad2 = keyOptionsFromJson(Json::parse(R"({"bass_weight":0})").value());
        if (bad2.ok() || bad2.error().code != "key.invalid_option") fail("keyOptionsFromJson bass_weight 0 not refused");
    }

    // (g) undefined input.
    {
        Composition empty;
        Composition zeroDur = melody({{60, 0}, {64, 0}});
        Composition flat;
        {
            Track t;
            t.role = TrackRole::Lead;
            for (int p = 0; p < 12; ++p) t.notes.push_back(Note{static_cast<StableId>(p + 1), static_cast<Tick>(p) * 480, 480, 60 + p, 90});
            flat.tracks.push_back(t);
        }
        Composition flatByBass;  // flat only with the default bass weight 2.0
        {
            Track lead, bass;
            lead.role = TrackRole::Lead;
            bass.role = TrackRole::Bass;
            for (int p = 0; p < 6; ++p) lead.notes.push_back(Note{static_cast<StableId>(p + 1), static_cast<Tick>(p) * 480, 480, 60 + p, 90});
            for (int p = 6; p < 12; ++p) bass.notes.push_back(Note{static_cast<StableId>(p + 1), static_cast<Tick>(p) * 240, 240, 36 + p, 90});
            flatByBass.tracks = {lead, bass};
        }
        struct Case { const char* name; const Composition* c; const char* reason; bool countToo; };
        const Case cases[] = {{"empty", &empty, "empty", true},
                              {"zero-duration", &zeroDur, "empty", false},
                              {"flat", &flat, "flat_distribution", true}};
        for (const auto& cs : cases)
            for (KeyProfile p : {KeyProfile::Kk, KeyProfile::Temperley})
                for (KeyInput in : {KeyInput::Duration, KeyInput::Count})
                    for (KeyMode m : {KeyMode::Shipped, KeyMode::NotesOnly}) {
                        if (in == KeyInput::Count && !cs.countToo) continue;
                        KeyOptions o;
                        o.profile = p;
                        o.input = in;
                        o.mode = m;
                        auto r = estimateKeyWith(*cs.c, o).value();
                        if (r.key || r.score || r.runnerUp || r.margin || !r.tiedKeys.empty() || r.defined || r.reason != cs.reason ||
                            !(r.legacyKey == K(0, "major")) || r.legacyScore != 0.0)
                            fail(std::string("undefined input ") + cs.name);
                        const Json j = toJson(r);
                        if (!j["key"].isNull() || !j["score"].isNull() || !j["runner_up"].isNull() || !j["margin"].isNull())
                            fail(std::string("undefined input JSON ") + cs.name);
                    }
        KeyOptions o;
        o.mode = KeyMode::NotesOnly;
        auto r = estimateKeyWith(flatByBass, o).value();
        if (r.key || r.reason != "flat_distribution") fail("flat after bass weight not undefined");
        o.bassWeight = 1.0;
        if (!estimateKeyWith(flatByBass, o).value().key) fail("flatByBass at bass_weight 1.0 should be defined");
    }

    // (h) structure adherence guard (FR-019).
    {
        Composition c;
        c.key = {0, "major"};
        c.timeMap.setTempo(0, 120);
        c.sections = {{"a", "verse", 0, 4, 0.5, 0.5, false}};
        Track t;
        t.name = "lead";
        t.role = TrackRole::Lead;
        for (int p = 0; p < 12; ++p) t.notes.push_back(Note{static_cast<StableId>(p + 1), static_cast<Tick>(p) * 480, 480, 60 + p, 90});
        c.tracks.push_back(t);
        StructureRequest q;
        SectionRequest s;
        s.key = KeySignature{0, "major"};
        q.sections = {s};
        auto rep = evaluateStructureAdherence(q, c);
        bool found = false;
        if (rep.ok())
            for (const auto& i : rep.value().items)
                if (i.constraint == "section.key_estimate") {
                    found = true;
                    if (i.satisfied || i.actual.find("flat pitch-class distribution") == std::string::npos)
                        fail("flat section key estimate: " + i.actual);
                }
        if (!found) fail("flat section: no section.key_estimate item");
    }

    // (i) one product estimator: profile vectors and the rotation only in src/analysis/key_estimate.cpp, plus the
    // independent fixture generator's frozen reference copy (MG-926, I1).
    const std::vector<std::string> needles = {firstFive(kKkMajor), firstFive(kKkMinor), firstFive(kTMajor), firstFive(kTMinor),
                                              "(i-k+12)%12"};
    {
        const auto hits = scan(root, {"src", "include"}, needles);
        if (hits != std::set<std::string>{"src/analysis/key_estimate.cpp", "src/theory/fixtures_v1.cpp"}) {
            std::string list;
            for (const auto& h : hits) list += " " + h;
            fail("profile tables or the 24-key rotation found in:" + list);
        }
        const fs::path tmp = fs::temp_directory_path() / "mg736_scan_selftest";
        const mgtest::TempGuard tempGuard(tmp);  // chore C49: removed on every exit, MG_KEEP_TEMP=1 keeps it
        std::error_code ec;
        fs::remove_all(tmp, ec);
        fs::create_directories(tmp / "src", ec);
        {
            std::ofstream f(tmp / "src" / "planted.cpp", std::ios::binary);
            f << "static const double t[12] = {6.35,  2.23,\n 3.48, 2.33, 4.38, 4.09};\n";
        }
        if (scan(tmp, {"src"}, needles).size() != 1) fail("source scan self-test: planted copy not detected");
        fs::remove_all(tmp, ec);
    }

    if (failures) {
        std::printf("r6_key_modes_check: %d failure(s)\n", failures);
        return 1;
    }
    std::printf("r6_key_modes_check: OK (48 profile values, worked examples 12a-12d, augmented triad, %zu mid/mgl Bass "
                "pairs equal at bass_weight 1.0, %zu differ at 2.0, refusals, undefined input, adherence guard, scan)\n",
                pairs, differAt2);
    return 0;
}
