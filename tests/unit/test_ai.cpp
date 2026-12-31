// MG-061, MG-064..MG-067, MG-069, MG-076 (core AI contracts). All providers here are mocks: they test
// protocol handling only, never musical quality or real inference.
#include "mg_test_main.h"
#include <QtTest>

#include "midigenesis/core/owned_bars.h"
#include "midigenesis/ai/ai.h"
#include "midigenesis/core/validate.h"

using namespace mg;
using namespace mg::ai;

namespace {
const char* kGoodPlan = R"({"title":"Night Drive","genre":"synthwave","tempo":100,"key":{"tonic":4,"scale":"minor"},
 "meter":[4,4],"mood":"nostalgic","themes":["rising arpeggio"],
 "sections":[{"label":"intro","type":"intro","bars":8,"energy":0.3},{"label":"verse1","type":"verse","bars":16,"energy":0.5},
             {"label":"chorus1","type":"chorus","bars":16,"energy":0.85},{"label":"outro","type":"outro","bars":8,"energy":0.25}],
 "tracks":[{"role":"drums","engine":"drums_rock"},{"role":"bass","engine":"bass_octave"},{"role":"lead","engine":"contour_wave"}]})";
}

class TestAi : public QObject {
    Q_OBJECT
private slots:
    // MG-061
    void planSchemaAndRetries() {
        auto p = planFromText(std::string("Sure! Here is the plan:\n```json\n") + kGoodPlan + "\n```");
        QVERIFY2(p.ok(), p.ok() ? "" : p.error().message.c_str());
        QCOMPARE(p.value().totalBars(), 48);
        QCOMPARE(p.value().key.tonic, 4);
        auto round = planFromJson(planToJson(p.value()));
        QVERIFY(round.ok());
        QCOMPARE(planToJson(round.value()).dump(), planToJson(p.value()).dump());
        for (const char* bad : {"not json", R"({"genre":"synthwave"})", R"({"title":"x","genre":"nope","tempo":100,"key":{"tonic":0,"scale":"major"},"sections":[{"label":"a","type":"a","bars":4,"energy":0.5}],"tracks":[{"role":"lead","engine":"contour_arch"}]})",
                                R"({"title":"x","genre":"ambient","tempo":900,"key":{"tonic":0,"scale":"major"},"sections":[{"label":"a","type":"a","bars":4,"energy":0.5}],"tracks":[{"role":"lead","engine":"contour_arch"}]})",
                                R"({"title":"x","genre":"ambient","tempo":70,"key":{"tonic":0,"scale":"major"},"sections":[{"label":"a","type":"a","bars":0,"energy":0.5}],"tracks":[{"role":"lead","engine":"contour_arch"}]})",
                                R"({"title":"x","genre":"ambient","tempo":70,"key":{"tonic":0,"scale":"major"},"sections":[{"label":"a","type":"a","bars":4,"energy":0.5}],"tracks":[{"role":"kazoo","engine":"contour_arch"}]})",
                                R"({"title":"x","genre":"ambient","tempo":70,"key":{"tonic":0,"scale":"major"},"sections":[{"label":"a","type":"a","bars":4,"energy":0.5}],"tracks":[{"role":"lead","engine":"rm -rf"}]})"}) {
            QVERIFY2(!planFromText(bad).ok(), bad);
        }
        MockProvider flaky({"garbage", R"({"title":1})", kGoodPlan});
        RetryReport rep;
        auto r = requestPlan(flaky, "make a synthwave song", 3, &rep);
        QVERIFY(r.ok());
        QCOMPARE(rep.attempts, 3);
        QCOMPARE(rep.failures.size(), std::size_t(2));
        QVERIFY(r.value().provenance.rfind("mock", 0) == 0);  // mock provenance is explicit
        MockProvider broken({"garbage"});
        RetryReport rep2;
        QVERIFY(!requestPlan(broken, "x", 2, &rep2).ok());
        QCOMPARE(broken.calls(), 2);                           // bounded retries
        QVERIFY(planSystemPrompt().find("JSON") != std::string::npos);
    }
    // MG-064
    void promptCompiler() {
        auto c = compilePrompt("Create a dark progressive trance track at 132 BPM in D minor, about 5 minutes, with piano, strings and arpeggios");
        QCOMPARE(*c.genre, std::string("progressive_trance"));
        QCOMPARE(*c.tempo, 132.0);
        QCOMPARE(c.key->tonic, 2);
        QCOMPARE(c.key->scale, std::string("minor"));
        QVERIFY(std::abs(*c.durationSeconds - 300.0) < 1e-9);
        QVERIFY(std::find(c.instruments.begin(), c.instruments.end(), TrackRole::Piano) != c.instruments.end());
        QVERIFY(std::find(c.instruments.begin(), c.instruments.end(), TrackRole::Strings) != c.instruments.end());
        QVERIFY(std::find(c.instruments.begin(), c.instruments.end(), TrackRole::Arpeggio) != c.instruments.end());
        QCOMPARE(*c.mood, std::string("dark"));
        QVERIFY(c.conflicts.empty());
        auto conflict = compilePrompt("calm ambient piece at 180 bpm, in C major and A minor");
        QVERIFY(conflict.conflicts.size() >= 2);  // tempo vs genre, two keys
        // SC-001: exactly these three warnings, and what the person wrote is kept.
        const auto warned = [&conflict](const char* text) {
            return std::count(conflict.conflicts.begin(), conflict.conflicts.end(), std::string(text)) == 1;
        };
        QCOMPARE(conflict.conflicts.size(), std::size_t(3));
        QVERIFY(warned("several keys requested; using the first (C major)"));
        QVERIFY(warned("tempo 180 BPM is unusual for ambient (60-80); explicit choice kept"));
        QVERIFY(warned("calm mood requested with a fast tempo"));
        QCOMPARE(*conflict.genre, std::string("ambient"));
        QCOMPARE(*conflict.tempo, 180.0);
        QCOMPARE(conflict.key->tonic, 0);
        QCOMPARE(conflict.key->scale, std::string("major"));
        auto meter = compilePrompt("jazz waltz in 3/4, very experimental and complex, 90 seconds");
        QCOMPARE(meter.meter->first, 3);
        QCOMPARE(meter.meter->second, 4);
        QCOMPARE(*meter.genre, std::string("jazz_waltz"));  // a preset of its own; the longest name wins (MG-634)
        QVERIFY(!meter.tempo && !meter.key);  // not stated, so not invented
        QVERIFY(meter.creativity > 0.7);
        QVERIFY(meter.complexity > 0.7);
        QVERIFY(std::abs(*meter.durationSeconds - 90.0) < 1e-9);
        auto none = compilePrompt("");
        QVERIFY(!none.genre && !none.tempo);
    }
    // MG-065
    void hierarchicalPlanFiveMinutes() {
        auto c = compilePrompt("progressive trance, 128 bpm, D minor, 5 minutes");
        auto p = planFromConstraints(c, 7);
        QVERIFY(p.ok());
        double secs = p.value().totalBars() * 4 * 60.0 / p.value().tempo;
        QVERIFY2(std::abs(secs - 300.0) <= 4 * 60.0 / 128.0 + 1e-9, std::to_string(secs).c_str());  // within one measure
        QVERIFY(!p.value().themes.empty());
        QCOMPARE(p.value().provenance, std::string("algorithmic"));
        auto req = requestFromPlan(p.value(), 7);
        auto song = gen::composeSong(req);
        QVERIFY2(song.ok(), song.ok() ? "" : song.error().message.c_str());
        QCOMPARE(song.value().totalBars(), p.value().totalBars());
        auto phrases = phraseRequests(p.value());
        QVERIFY(!phrases.empty());
        for (auto& pr : phrases) QVERIFY(pr.bars > 0 && pr.startBar >= 0);
        auto shortPiece = planFromConstraints(compilePrompt("ambient, 60 bpm, 45 seconds"), 1).value();
        QVERIFY(std::abs(shortPiece.totalBars() * 4 * 60.0 / 60.0 - 45.0) <= 4.0 + 1e-9);
        // explicit choices preserved
        QCOMPARE(planFromConstraints(compilePrompt("jazz at 150 bpm in F major"), 1).value().tempo, 150.0);
    }
    // MG-066
    void phraseJsonValidationAndLocks() {
        TimeMap tm(480);
        PhraseRequest req{0, 0, 2, 1, TrackRole::Lead, "melody"};
        auto ok = parsePhraseJson(R"({"notes":[{"start":0,"duration":240,"pitch":62,"velocity":90},{"start":240,"duration":240,"pitch":200,"velocity":90},{"start":5000,"duration":240,"pitch":64,"velocity":90}]})", req, tm, 48, 84);
        QVERIFY(ok.ok());
        QCOMPARE(ok.value().notes.size(), std::size_t(1));
        QCOMPARE(ok.value().notes[0].start, Tick(3840));  // relative start offset by phrase bar 2
        QCOMPARE(ok.value().rejected.size(), std::size_t(2));
        QVERIFY(!parsePhraseJson("{notes:", req, tm, 48, 84).ok());
        gen::ComposeRequest base; base.preset = "synthwave"; base.seed = 3;
        auto c = gen::composeSong(base).value();
        Track* lead = nullptr; for (auto& t : c.tracks) if (t.role == TrackRole::Lead) lead = &t;
        auto before = lead->notes;
        MockProvider junk({"nonsense", "{}"});
        PhraseRequest pr{0, 1, 8, 4, TrackRole::Lead, "lead phrase"};
        auto out = generatePhraseWithModel(junk, c, lead->id, pr, "contour_wave", 2);
        QVERIFY(out.ok());
        QVERIFY(!out.value().usedModel);
        QCOMPARE(out.value().engine, std::string("contour_wave"));   // deterministic fallback
        lead->locked = true;
        MockProvider good({R"({"notes":[{"start":0,"duration":480,"pitch":64,"velocity":90}]})"});
        auto lockedBefore = lead->notes;
        auto refused = generatePhraseWithModel(good, c, lead->id, pr, "contour_wave", 1);
        QVERIFY(!refused.ok());
        QCOMPARE(lead->notes, lockedBefore);                         // locked track untouched
        lead->locked = false;
        auto used = generatePhraseWithModel(good, c, lead->id, pr, "contour_wave", 1);
        QVERIFY(used.ok() && used.value().usedModel);
        QCOMPARE(used.value().engine, std::string("mock"));
        Tick a = c.timeMap.barToTick(8), b = c.timeMap.barToTick(12);
        const OwnedBars own = ownedBars(c, a, b);  // MG-5404: the early first note of bar 9 is replaced, that of bar 13 stays
        for (auto& n : lead->notes) if (own.contains(n)) QCOMPARE(n.pitch, 64);
        for (auto& n : before) if (!own.contains(n))
            QVERIFY(std::any_of(lead->notes.begin(), lead->notes.end(), [&](const Note& x) { return x.start == n.start && x.pitch == n.pitch; }));
    }
    // MG-067
    void criticValidated() {
        gen::ComposeRequest base; base.preset = "ambient"; base.seed = 1;
        auto c = gen::composeSong(base).value();
        auto rep = parseCriticJson(R"({"issues":[{"section":"drift","startBar":16,"bars":4,"category":"melody","severity":0.6,"explanation":"static contour","proposal":"add a rising sequence"},
                                               {"section":"nowhere","startBar":999,"bars":4,"category":"melody","severity":0.5,"explanation":"x","proposal":"y"}]})", c, "mock");
        QVERIFY(rep.ok());
        QCOMPARE(rep.value().issues.size(), std::size_t(1));  // out-of-song issue dropped
        QVERIFY(rep.value().isOpinion);
        QCOMPARE(rep.value().source, std::string("mock"));
        QVERIFY(!parseCriticJson("[]", c, "mock").ok());
        QVERIFY(!parseCriticJson(R"({"issues":[{"section":"drift","startBar":16,"bars":4,"category":"melody","severity":7,"explanation":"x","proposal":"y"}]})", c, "mock").ok());
        auto summary = summarizeForCritic(c);
        QVERIFY(summary.find("sections") != std::string::npos);
        QVERIFY(summary.size() < 20000);
    }
    // MG-138: the round-1 tokenizer (MG-069) was removed with the specialized neural-model scope.
    // Legacy requests naming neural engines still compose through their deterministic fallback.
    void legacyNeuralRoutesToFallback() {
        OfflineAvailability offline;
        std::vector<EngineChoice> choices = {{TrackRole::Bass, EngineKind::Neural, "neural:anticipation", "bass_walking"}};
        auto routes = routeEngines(choices, offline);
        QVERIFY(routes.ok());
        QCOMPARE(routes.value()[0].actual, std::string("bass_walking"));
        QVERIFY(routes.value()[0].fellBack);
        QCOMPARE(routes.value()[0].reason, std::string("legacy neural engine removed (round 2)"));
        gen::ComposeRequest base; base.preset = "jazz"; base.seed = 9;
        std::vector<RouteDecision> dec;
        auto song = composeRouted(base, choices, offline, &dec);
        QVERIFY(song.ok());
        for (auto& t : song.value().tracks) if (t.role == TrackRole::Bass) QCOMPARE(t.engine, std::string("bass_walking"));
        QCOMPARE(song.value().metadata.at("route.bass"), std::string("neural:anticipation -> bass_walking (fallback: legacy neural engine removed (round 2))"));
        auto none = routeEngines({{TrackRole::Lead, EngineKind::Neural, "neural:legacy_infill", ""}}, offline);
        QVERIFY(!none.ok());
        QCOMPARE(none.error().code, std::string("router.no_fallback"));
        QVERIFY(none.error().message.find("lead") != std::string::npos);
    }
    // MG-076
    void hybridRouterFallsBackOffline() {
        std::vector<EngineChoice> choices = {{TrackRole::Lead, EngineKind::LLM, "llm:qwen-local", "contour_arch"},
                                             {TrackRole::Bass, EngineKind::Neural, "neural:anticipation", "bass_walking"},
                                             {TrackRole::Drums, EngineKind::Procedural, "drums_rock", ""}};
        OfflineAvailability offline;
        auto routes = routeEngines(choices, offline);
        QVERIFY(routes.ok());
        QCOMPARE(routes.value()[0].actual, std::string("contour_arch"));
        QVERIFY(routes.value()[0].fellBack);
        QCOMPARE(routes.value()[2].actual, std::string("drums_rock"));
        QVERIFY(!routes.value()[2].fellBack);
        gen::ComposeRequest base; base.preset = "jazz"; base.seed = 2;
        std::vector<RouteDecision> dec;
        auto song = composeRouted(base, {{TrackRole::Lead, EngineKind::LLM, "llm:qwen-local", "contour_arch"}}, offline, &dec);
        QVERIFY(song.ok());
        QVERIFY(!hasErrors(validateComposition(song.value())));
        bool recorded = false;
        for (auto& t : song.value().tracks) if (t.role == TrackRole::Lead) { QCOMPARE(t.engine, std::string("contour_arch")); recorded = true; }
        QVERIFY(recorded);
        QCOMPARE(song.value().metadata.at("route.lead"), std::string("llm:qwen-local -> contour_arch (fallback: engine unavailable offline)"));
        QVERIFY(!routeEngines({{TrackRole::Lead, EngineKind::LLM, "llm:x", "missing_fallback"}}, offline).ok());
    }
    // MG-061 FR-001: a plan with a key or a metre that the program can't play is refused, by the rule that names it.
    void planKeyAndMeterRefusals() {
        const auto good = Json::parse(kGoodPlan);
        QVERIFY(good.ok());
        const auto refusal = [&good](const char* field, const char* value) {
            Json plan = good.value();
            plan[field] = Json::parse(value).value();
            const auto p = planFromJson(plan);
            return p.ok() ? std::string("accepted") : p.error().code;
        };
        QCOMPARE(refusal("key", R"({"tonic":11,"scale":"major"})"), std::string("accepted"));
        for (const char* key : {R"({"tonic":12,"scale":"major"})", R"({"tonic":-1,"scale":"major"})", R"({"tonic":"E","scale":"minor"})",
                                R"({"scale":"minor"})", R"({"tonic":4})", R"({"tonic":4,"scale":"no_such_scale"})", R"("E minor")"})
            QVERIFY2(refusal("key", key) == "plan.key", (std::string(key) + " -> " + refusal("key", key)).c_str());
        QCOMPARE(refusal("meter", "[7,8]"), std::string("accepted"));
        QCOMPARE(refusal("meter", "[16,2]"), std::string("accepted"));
        for (const char* meter : {"[0,4]", "[17,4]", "[4,3]", "[4,1]", "[4,0]", "[4]", "[4,4,4]", R"(["4","4"])", R"("4/4")"})
            QVERIFY2(refusal("meter", meter) == "plan.meter", (std::string(meter) + " -> " + refusal("meter", meter)).c_str());
    }
};

MG_QTEST_GUILESS_MAIN(test_ai, TestAi)
#include "test_ai.moc"
