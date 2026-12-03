// MG-256 Qt-free generator browser check (written before the implementation): strategy query semantics against an
// independent brute-force filter, preview = MG-254 one-stage pipeline = direct strategy run, deterministic export,
// disabled strategies, pins format and its typed errors. Links only mg_core; runs in every preset incl. core-only.
#include "mg_test_main.h"
#include <algorithm>
#include <cctype>
#include <cstdio>
#include <fstream>
#include <set>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/generators/strategy_browser.h"
#include "midigenesis/midi/smf.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)
#define CHECK_CODE(res, expected) do { auto&& r_ = (res); if (r_.ok() || r_.error().code != (expected)) { std::fprintf(stderr, "expected %s got %s (%s:%d)\n", expected, r_.ok() ? "ok" : r_.error().code.c_str(), __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::gen;

namespace {
std::string lower(std::string s) { for (auto& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c))); return s; }
std::string readFile(const std::string& p) { std::ifstream f(p, std::ios::binary); std::stringstream ss; ss << f.rdbuf(); return ss.str(); }

// Independent oracle for the query rule.
std::vector<std::string> bruteForce(const GeneratorRegistry& reg, const std::string& text, const std::string& category, std::optional<TrackRole> role,
                                    std::optional<SeedPolicy> policy, bool includeDisabled) {
    std::vector<std::string> words;
    std::istringstream ss(lower(text));
    for (std::string w; ss >> w;) words.push_back(w);
    std::vector<std::string> out;
    for (const auto& s : reg.list(true)) {
        if (!includeDisabled && !reg.enabled(s.id)) continue;
        if (!category.empty() && s.category != category) continue;
        if (role && std::find(s.roles.begin(), s.roles.end(), *role) == s.roles.end()) continue;
        if (policy && s.seedPolicy != *policy) continue;
        const std::string hay = lower(s.id + "\n" + s.name + "\n" + s.category + "\n" + s.description + "\n" + s.provenance);
        bool all = true;
        for (const auto& w : words) all = all && hay.find(w) != std::string::npos;
        if (all) out.push_back(s.id);
    }
    std::sort(out.begin(), out.end());
    return out;
}
std::vector<std::string> ids(const std::vector<StrategyInfo>& v) { std::vector<std::string> o; for (const auto& s : v) o.push_back(s.id); return o; }

Composition base() {
    Composition c;
    const Context fx = catalogFixtureContext();
    c.timeMap = fx.timeMap;
    c.key = fx.key;
    c.chords = fx.chords;
    c.sections = {{"a", "verse", 0, 8, 0.5, 0.5, false}};
    return c;
}

int queries() {
    const auto& reg = GeneratorRegistry::builtin();
    struct Q { std::string text, category; std::optional<TrackRole> role; std::optional<SeedPolicy> policy; };
    const std::vector<Q> qs = {{"euclid", "", TrackRole::Drums, std::nullopt}, {"", "bass", std::nullopt, std::nullopt}, {"contour ARCH", "", std::nullopt, std::nullopt},
                               {"", "", std::nullopt, SeedPolicy::Independent}, {"  sequence   walk ", "", TrackRole::Lead, std::nullopt}, {"zzzz_no_match", "", std::nullopt, std::nullopt}};
    for (const auto& q : qs) {
        StrategyQuery sq;
        sq.text = q.text; sq.category = q.category; sq.role = q.role; sq.seedPolicy = q.policy;
        CHECK(ids(findStrategies(reg, sq)) == bruteForce(reg, q.text, q.category, q.role, q.policy, false));
    }
    CHECK(findStrategies(reg, StrategyQuery{}).size() == reg.list(false).size());
    StrategyQuery none;
    none.text = "zzzz_no_match";
    CHECK(findStrategies(reg, none).empty());
    auto cats = strategyCategories(reg);
    std::set<std::string> expect;
    for (const auto& s : reg.list(true)) expect.insert(s.category);
    CHECK(std::vector<std::string>(expect.begin(), expect.end()) == cats);
    CHECK(parseSeedPolicy("open").value() == SeedPolicy::Open && parseSeedPolicy("limited").value() == SeedPolicy::Limited &&
          parseSeedPolicy("independent").value() == SeedPolicy::Independent);
    CHECK_CODE(parseSeedPolicy("sometimes"), "browser.bad_seed_policy");
    std::printf("queries: %zu strategies, %zu categories\n", reg.size(), cats.size());
    return 0;
}

int previews() {
    const auto& reg = GeneratorRegistry::builtin();
    const Composition b = base();
    const std::string before = toJson(b).dump();
    PreviewRequest r;
    r.strategy = "contour_arch";
    r.seed = 3;
    r.params = {{"density", 2}};
    auto p = previewStrategy(r, contextFromComposition(b));
    CHECK(p.ok());
    CHECK(toJson(b).dump() == before);
    CHECK(p.value().role == TrackRole::Lead && p.value().type == LayerType::Pitched && !p.value().notes.empty());
    CHECK(p.value().fingerprint == catalogFingerprint(p.value().notes));
    // Same as the one-stage pipeline...
    auto pp = previewPipeline(r);
    CHECK(pp.ok() && pp.value().stages.size() == 1 && pp.value().stages[0].id == kPreviewStage && pp.value().outputs.size() == 1);
    auto run = runPipeline(pp.value(), contextFromComposition(b));
    CHECK(run.ok() && run.value().layer(kPreviewStage)->notes == p.value().notes);
    // ...and the same as running the strategy directly on the documented stream.
    auto info = reg.info("contour_arch").value();
    StrategyInput in = catalogFixtureInput(info);
    in.ctx = contextFromComposition(b); in.startBar = 0; in.bars = 8; in.params = r.params;
    auto direct = reg.run("contour_arch", in, RandomStream(3).substream(std::string("pipeline:") + kPreviewStage));
    CHECK(direct.ok());
    std::vector<Note> d = direct.value();
    for (auto& n : d) { n.id = 0; n.locked = false; }
    CHECK(d == p.value().notes);
    // A different seed changes an open-policy strategy; the same seed is deterministic.
    PreviewRequest r2 = r;
    r2.seed = 4;
    CHECK(previewStrategy(r2, contextFromComposition(b)).value().fingerprint != p.value().fingerprint);
    CHECK(previewStrategy(r, contextFromComposition(b)).value().fingerprint == p.value().fingerprint);
    // Region: start bar 2, 3 bars.
    PreviewRequest r3 = r;
    r3.startBar = 2; r3.bars = 3;
    auto p3 = previewStrategy(r3, contextFromComposition(b));
    CHECK(p3.ok());
    for (const auto& n : p3.value().notes) CHECK(n.start >= b.timeMap.barToTick(2) && n.start < b.timeMap.barToTick(5));
    // Export composition: context of the base, one track of the role, deterministic MIDI bytes.
    Composition e = previewComposition(p.value(), b);
    CHECK(e.tracks.size() == 1 && e.tracks[0].role == TrackRole::Lead && e.tracks[0].notes.size() == p.value().notes.size());
    CHECK(e.chords == b.chords && e.key == b.key && e.timeMap.ppq() == b.timeMap.ppq());
    auto bytes1 = midi::writeSmf(midi::compositionToSmf(e));
    auto bytes2 = midi::writeSmf(midi::compositionToSmf(previewComposition(previewStrategy(r, contextFromComposition(b)).value(), b)));
    CHECK(bytes1 == bytes2);
    // Typed refusals from the pipeline validation.
    PreviewRequest bad = r;
    bad.params = {{"no_such_param", 1}};
    CHECK_CODE(previewStrategy(bad, contextFromComposition(b)), "pipeline.bad_param");
    bad = r;
    bad.role = TrackRole::Drums;
    CHECK_CODE(previewStrategy(bad, contextFromComposition(b)), "pipeline.role_mismatch");
    bad = r;
    bad.strategy = "no_such_strategy";
    CHECK_CODE(previewStrategy(bad, contextFromComposition(b)), "pipeline.unknown_strategy");
    bad = r;
    bad.bars = 65;
    CHECK_CODE(previewStrategy(bad, contextFromComposition(b)), "pipeline.bad_region");
    // Disabled strategies: listed only with includeDisabled, never previewed.
    GeneratorRegistry custom;
    registerBuiltinStrategies(custom);
    CHECK(custom.setEnabled("contour_arch", false).ok());
    StrategyQuery q;
    q.text = "contour_arch";
    CHECK(findStrategies(custom, q).empty());
    q.includeDisabled = true;
    CHECK(ids(findStrategies(custom, q)) == std::vector<std::string>{"contour_arch"});
    CHECK_CODE(previewStrategy(r, contextFromComposition(b), custom), "pipeline.disabled_strategy");
    std::printf("previews: %zu notes, fingerprint %s\n", p.value().notes.size(), p.value().fingerprint.c_str());
    return 0;
}

int pins() {
    auto ok = parsePinsText(readFile(std::string(MG_FIXTURE_DIR) + "/pipeline/pins.json"));
    CHECK(ok.ok() && ok.value().size() == 2 && ok.value().at("contour_arch") == 42 && ok.value().at("drums_rock") == 7);
    auto round = parsePins(pinsJson(ok.value()));
    CHECK(round.ok() && round.value() == ok.value());
    CHECK_CODE(parsePinsText(readFile(std::string(MG_FIXTURE_DIR) + "/pipeline/pins_bad.json")), "pins.unknown_strategy");
    CHECK_CODE(parsePinsText("{oops"), "pins.bad_json");
    CHECK_CODE(parsePinsText(R"({"schema":"other","version":1,"pins":{}})"), "pins.bad_schema");
    CHECK_CODE(parsePinsText(R"({"schema":"midigenesis.pins","version":2,"pins":{}})"), "pins.bad_version");
    CHECK_CODE(parsePinsText(R"({"schema":"midigenesis.pins","version":1,"pins":{},"extra":1})"), "pins.unknown_key");
    CHECK_CODE(parsePinsText(R"({"schema":"midigenesis.pins","version":1,"pins":{"contour_arch":-1}})"), "pins.bad_seed");
    CHECK_CODE(parsePinsText(R"({"schema":"midigenesis.pins","version":1,"pins":{"contour_arch":1.5}})"), "pins.bad_seed");
    CHECK(parsePinsText(R"({"schema":"midigenesis.pins","version":1,"pins":{}})").value().empty());
    std::printf("pins: ok\n");
    return 0;
}
}  // namespace

MG_TEST_MAIN(strategy_browser_check) {
    try {
        if (queries()) return 1;
        if (previews()) return 1;
        if (pins()) return 1;
    } catch (const std::exception& e) {
        std::fprintf(stderr, "exception: %s\n", e.what());
        return 1;
    }
    std::printf("strategy_browser_check: OK\n");
    return 0;
}
