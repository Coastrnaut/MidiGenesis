// MG-281 critic-guided evolution (written before the implementation). Reference fixture: an 8-bar piece whose
// lead is stepwise except for wide leaps in bars 4-5; the test fitness penalizes lead leaps larger than a fourth,
// so by construction only edits in bars 4-5 of the lead can raise it. A critique pointing at those bars must let
// the guided arm improve more than uniform random mutation on the same proposal budget. Every arm keeps locked
// material unchanged; reports are deterministic; real-provider results stay in their own section.
#include "mg_test_main.h"
#include <QtTest>

#include <cmath>

#include "midigenesis/core/validate.h"
#include "midigenesis/evolution/critic_guided.h"

using namespace mg;
using namespace mg::evo;

namespace {
constexpr Tick kBar = 1920;

Note mk(Composition& c, Tick s, Tick d, int p, int v) { Note n; n.id = c.allocateId(); n.start = s; n.duration = d; n.pitch = p; n.velocity = v; return n; }

Composition fixture() {
    Composition c;
    c.key.tonic = 0; c.key.scale = "major";
    c.sections = {{"a", "verse", 0, 4, 0.5, 0.5, false}, {"b", "chorus", 4, 4, 0.5, 0.5, false}};
    Track lead; lead.id = c.allocateId(); lead.name = "Lead"; lead.role = TrackRole::Lead; lead.channel = 0; lead.program = 81;
    const int calm[] = {60, 62, 64, 65, 67, 65, 64, 62};
    const int leaps[] = {60, 79, 57, 81, 55, 76, 59, 84};
    for (int b = 0; b < 8; ++b)
        for (int i = 0; i < 4; ++i) {
            const int p = (b == 4 || b == 5) ? leaps[(b - 4) * 4 + i] : calm[(b * 4 + i) % 8];
            lead.notes.push_back(mk(c, b * kBar + i * 480, 440, p, 80));
        }
    lead.notes[17].locked = true;  // one locked note inside the criticised bars
    c.tracks.push_back(lead);
    Track bass; bass.id = c.allocateId(); bass.name = "Bass"; bass.role = TrackRole::Bass; bass.channel = 1; bass.locked = true;
    for (int b = 0; b < 8; ++b) bass.notes.push_back(mk(c, b * kBar, kBar, 36 + (b % 4) * 2, 90));
    c.tracks.push_back(bass);
    Track drums; drums.id = c.allocateId(); drums.name = "Drums"; drums.role = TrackRole::Drums; drums.channel = kPercussionChannel;
    for (int b = 0; b < 8; ++b) for (int i = 0; i < 4; ++i) drums.notes.push_back(mk(c, b * kBar + i * 480, 120, i % 2 ? 38 : 36, 100));
    c.tracks.push_back(drums);
    for (int b = 0; b < 8; ++b) {
        ChordEvent ch; ch.start = b * kBar; ch.duration = kBar; ch.symbol = (b % 2) ? "G" : "C"; ch.root = (b % 2) ? 7 : 0;
        ch.pitchClasses = (b % 2) ? std::vector<int>{7, 11, 2} : std::vector<int>{0, 4, 7};
        c.chords.push_back(ch);
    }
    for (auto& t : c.tracks) t.sortEvents();
    return c;
}

double leapFitness(const Composition& c) {
    double s = 0;
    const auto& n = c.tracks[0].notes;
    for (std::size_t i = 1; i < n.size(); ++i) s -= std::max(0, std::abs(n[i].pitch - n[i - 1].pitch) - 5);
    return s;
}

Json findingJson(const std::string& id, const std::string& area, int track, int start, int bars, double sev) {
    Json f = Json::object();
    f["id"] = id; f["area"] = area; f["track"] = track; f["startBar"] = start; f["bars"] = bars; f["severity"] = sev;
    f["text"] = "wide leaps in bars " + std::to_string(start) + "-" + std::to_string(start + bars - 1);
    return f;
}
Json critiqueJson(const std::string& source, std::vector<Json> findings) {
    Json j = Json::object();
    j["schema"] = kCritiqueSchema; j["version"] = kCritiqueVersion; j["source"] = source;
    j["provider"] = source == "offline" ? "" : "p"; j["model"] = source == "model" ? "m" : "";
    Json arr = Json::array(); for (auto& f : findings) arr.push(f); j["findings"] = arr;
    return j;
}
Critique leapCritique(const std::string& source = "offline") {
    return critiqueFromJson(critiqueJson(source, {findingJson("f1", "melody", 0, 4, 2, 0.9)})).value();
}
std::vector<Note> lockedNotes(const Composition& c) {
    std::vector<Note> v;
    for (auto& t : c.tracks) for (auto& n : t.notes) if (n.locked || t.locked) v.push_back(n);
    return v;
}
CriticSearchConfig cfgFor(int budget, int seeds) {
    CriticSearchConfig cfg; cfg.budget = budget; cfg.seeds.clear();
    for (int s = 1; s <= seeds; ++s) cfg.seeds.push_back(static_cast<std::uint64_t>(s * 7919));
    cfg.fitnessLabel = "test: negative excess lead leap size";
    return cfg;
}
}  // namespace

class TestCriticGuided : public QObject {
    Q_OBJECT
private slots:
    void parsesValidCritique() {
        Json j = critiqueJson("mock", {findingJson("f1", "melody", 0, 4, 2, 0.9), findingJson("f2", "harmony", -1, 0, 8, 0.2)});
        j["findings"].mutArray()[0]["metric"] = "interval.gap_fill";
        auto r = critiqueFromJson(j);
        QVERIFY2(r.ok(), r.ok() ? "" : r.error().message.c_str());
        QCOMPARE(r->findings.size(), std::size_t(2));
        QCOMPARE(r->source, CritiqueSource::Mock);
        QCOMPARE(r->findings[0].area, CritiqueArea::Melody);
        QCOMPARE(r->findings[1].track, -1);
        QCOMPARE(critiqueToJson(r.value()).dump(), critiqueToJson(critiqueFromJson(critiqueToJson(r.value())).value()).dump());
    }
    void rejectsMalformedCritique() {
        auto bad = [](Json j) { auto r = critiqueFromJson(j); return !r.ok() && r.error().code == "critique.invalid"; };
        QVERIFY(bad(Json::array()));
        Json j = critiqueJson("offline", {findingJson("f1", "melody", 0, 4, 2, 0.9)});
        { Json k = j; k["schema"] = "other"; QVERIFY(bad(k)); }
        { Json k = j; k["version"] = 2; QVERIFY(bad(k)); }
        { Json k = j; k["source"] = "claude-ish"; QVERIFY(bad(k)); }
        { Json k = j; k["extra"] = 1; QVERIFY(bad(k)); }
        { Json k = j; k["findings"].mutArray()[0]["severity"] = 1.5; QVERIFY(bad(k)); }
        { Json k = j; k["findings"].mutArray()[0]["severity"] = -0.1; QVERIFY(bad(k)); }
        { Json k = j; k["findings"].mutArray()[0]["bars"] = 0; QVERIFY(bad(k)); }
        { Json k = j; k["findings"].mutArray()[0]["startBar"] = -1; QVERIFY(bad(k)); }
        { Json k = j; k["findings"].mutArray()[0]["track"] = -2; QVERIFY(bad(k)); }
        { Json k = j; k["findings"].mutArray()[0]["area"] = "vibe"; QVERIFY(bad(k)); }
        { Json k = j; k["findings"].mutArray()[0]["id"] = ""; QVERIFY(bad(k)); }
        { Json k = j; k["findings"].mutArray()[0]["text"] = std::string(501, 'x'); QVERIFY(bad(k)); }
        { Json k = j; k["findings"].mutArray()[0]["metric"] = "no.such_metric"; QVERIFY(bad(k)); }
        { Json k = j; k["findings"].mutArray()[0]["surprise"] = true; QVERIFY(bad(k)); }
        { Json k = j; k["findings"].mutArray()[0]["bars"] = "two"; QVERIFY(bad(k)); }
        { Json k = j; k["findings"].push(findingJson("f1", "rhythm", 0, 0, 1, 0.1)); QVERIFY(bad(k)); }  // duplicate id
        {
            std::vector<Json> many;
            for (int i = 0; i < 65; ++i) many.push_back(findingJson("f" + std::to_string(i), "melody", 0, 0, 1, 0.5));
            QVERIFY(bad(critiqueJson("offline", many)));
        }
    }
    void schemaPublished() {
        Json s = critiqueJsonSchema();
        QVERIFY(s.isObject());
        QCOMPARE(s["type"].asString(), std::string("object"));
        QCOMPARE(s["properties"]["findings"]["maxItems"].asInt(), std::int64_t(64));
        QCOMPARE(s["properties"]["findings"]["items"]["properties"]["text"]["maxLength"].asInt(), std::int64_t(500));
        QCOMPARE(s["properties"]["findings"]["items"]["properties"]["area"]["enum"].size(), std::size_t(5));
        QVERIFY(!s["additionalProperties"].asBool(true));
    }
    void convertsFindingsToOperators() {
        const Composition c = fixture();
        auto cr = critiqueFromJson(critiqueJson("offline", {findingJson("m", "melody", 0, 4, 2, 0.8), findingJson("h", "harmony", -1, 0, 8, 0.3),
                                                            findingJson("r", "rhythm", 2, 0, 4, 0.5)})).value();
        OperatorPlan p = critiqueToOperators(cr, c);
        QCOMPARE(p.rejections.size(), std::size_t(0));
        QCOMPARE(p.operators.size(), std::size_t(3));
        const auto& m = p.operators[0];
        QCOMPARE(m.findingId, std::string("m"));
        QCOMPARE(m.target.track, 0); QCOMPARE(m.target.startBar, 4); QCOMPARE(m.target.bars, 2);
        QCOMPARE(m.weight, 0.8);
        std::size_t motifCount = 0;
        for (auto& op : mutationCatalog()) if (op.family == MutationFamily::Motif) ++motifCount;
        QCOMPARE(m.ops.size(), motifCount);
        for (auto& id : m.ops) QCOMPARE(findMutationOp(id)->family, MutationFamily::Motif);
        for (auto& id : p.operators[1].ops) QCOMPARE(findMutationOp(id)->family, MutationFamily::Harmony);
        QVERIFY(!p.operators[2].ops.empty());
        for (auto& id : p.operators[2].ops) { QCOMPARE(findMutationOp(id)->family, MutationFamily::Rhythm); QVERIFY(!findMutationOp(id)->pitched); }
    }
    void rejectsUnusableFindings() {
        const Composition c = fixture();
        auto cr = critiqueFromJson(critiqueJson("offline", {findingJson("locked", "melody", 1, 0, 2, 0.8), findingJson("past", "melody", 0, 7, 3, 0.8),
                                                            findingJson("notrack", "melody", 9, 0, 1, 0.8), findingJson("zero", "melody", 0, 0, 1, 0.0),
                                                            findingJson("drums", "melody", 2, 0, 1, 0.8)})).value();
        OperatorPlan p = critiqueToOperators(cr, c);
        QCOMPARE(p.operators.size(), std::size_t(0));
        QCOMPARE(p.rejections.size(), std::size_t(5));
        QCOMPARE(p.rejections[0].reason, std::string("locked"));
        QCOMPARE(p.rejections[1].reason, std::string("bad_region"));
        QCOMPARE(p.rejections[2].reason, std::string("bad_region"));
        QCOMPARE(p.rejections[3].reason, std::string("zero_severity"));
        QCOMPARE(p.rejections[4].reason, std::string("no_operator"));
    }
    void offlineCriticDeterministic() {
        const Composition c = fixture();
        Critique a = offlineCritique(c), b = offlineCritique(c);
        QCOMPARE(critiqueToJson(a).dump(), critiqueToJson(b).dump());
        QCOMPARE(a.source, CritiqueSource::Offline);
        QVERIFY(a.findings.size() <= kMaxCritiqueFindings);
        QVERIFY(critiqueFromJson(critiqueToJson(a)).ok());
        for (auto& f : a.findings) {
            QVERIFY(f.startBar >= 0 && f.bars >= 1 && f.startBar + f.bars <= 8);
            QVERIFY(f.severity >= 0.0 && f.severity <= 1.0);
            QVERIFY(!f.metric.empty());
        }
        // end to end: the offline critique drives an equal-budget ablation (locked-track findings are rejected)
        auto e2e = runCriticAblation(c, a, cfgFor(20, 2), leapFitness);
        QVERIFY2(e2e.ok(), e2e.ok() ? "" : e2e.error().message.c_str());
        QVERIFY(e2e->equalBudgets);
        for (auto& r : e2e->rejections) QVERIFY(r.reason == "locked" || r.reason == "no_operator" || r.reason == "bad_region");
        OfflineCriticConfig cfg; cfg.metrics = {"no.such_metric"};
        QCOMPARE(offlineCritique(c, cfg).findings.size(), std::size_t(0));
        QVERIFY(!defaultOfflineCriticMetrics().empty());
    }
    void equalBudgetsAndDeterminism() {
        const Composition c = fixture();
        auto a = runCriticAblation(c, leapCritique(), cfgFor(40, 4), leapFitness);
        QVERIFY2(a.ok(), a.ok() ? "" : a.error().message.c_str());
        QCOMPARE(a->rows.size(), std::size_t(4));
        QVERIFY(a->equalBudgets);
        for (auto& r : a->rows) {
            QCOMPARE(r.guided.proposals, 40);
            QCOMPARE(r.random.proposals, 40);
            QVERIFY(r.guided.evaluations <= 40 && r.random.evaluations <= 40);
            QCOMPARE(r.guided.initial, r.random.initial);
            QVERIFY(r.guided.final >= r.guided.initial && r.random.final >= r.random.initial);
            QCOMPARE(r.guided.final, leapFitness(r.guided.best));
        }
        auto b = runCriticAblation(c, leapCritique(), cfgFor(40, 4), leapFitness);
        QCOMPARE(ablationToJson(a.value()).dump(), ablationToJson(b.value()).dump());
        QCOMPARE(a->wins + a->ties + a->losses, 4);
        QVERIFY(ablationToJson(a.value())["disclaimer"].asString().find("not a measure of musical quality") != std::string::npos);
    }
    void guidedBeatsRandomOnReferenceFixture() {
        const Composition c = fixture();
        auto a = runCriticAblation(c, leapCritique(), cfgFor(80, 8), leapFitness);
        QVERIFY(a.ok());
        qInfo("guided mean %.3f random mean %.3f wins %d ties %d losses %d", a->meanGuided, a->meanRandom, a->wins, a->ties, a->losses);
        QVERIFY(a->meanGuided > 0.0);
        QVERIFY(a->meanGuided > a->meanRandom);
    }
    void locksPreserved() {
        const Composition c = fixture();
        auto a = runCriticAblation(c, leapCritique(), cfgFor(60, 4), leapFitness);
        QVERIFY(a.ok());
        for (auto& r : a->rows)
            for (const Composition* got : {&r.guided.best, &r.random.best}) {
                QVERIFY(!hasErrors(validateComposition(*got)));
                QVERIFY(lockedNotes(*got) == lockedNotes(c));
                QVERIFY(got->tracks[1].notes == c.tracks[1].notes);
                QCOMPARE(got->tracks.size(), c.tracks.size());
            }
    }
    void typedErrorsAndCancellation() {
        const Composition c = fixture();
        auto code = [](const auto& r) { return r.ok() ? std::string("ok") : r.error().code; };
        QCOMPARE(code(runCriticAblation(c, leapCritique(), cfgFor(0, 2), leapFitness)), std::string("critic.bad_config"));
        QCOMPARE(code(runCriticAblation(c, leapCritique(), cfgFor(kMaxCriticBudget + 1, 2), leapFitness)), std::string("critic.bad_config"));
        QCOMPARE(code(runCriticAblation(c, leapCritique(), cfgFor(10, 0), leapFitness)), std::string("critic.bad_config"));
        QCOMPARE(code(runCriticAblation(c, leapCritique(), cfgFor(10, 65), leapFitness)), std::string("critic.bad_config"));
        QCOMPARE(code(runCriticAblation(c, leapCritique(), cfgFor(10, 2), ScoreFn{})), std::string("critic.bad_config"));
        auto onlyLocked = critiqueFromJson(critiqueJson("offline", {findingJson("l", "melody", 1, 0, 2, 0.8)})).value();
        QCOMPARE(code(runCriticAblation(c, onlyLocked, cfgFor(10, 2), leapFitness)), std::string("critic.no_operators"));
        QCOMPARE(code(critiqueGuidedSearch(c, OperatorPlan{}, 10, 1, leapFitness)), std::string("critic.no_operators"));
        std::atomic<bool> stop{true};
        QCOMPARE(code(runCriticAblation(c, leapCritique(), cfgFor(10, 2), leapFitness, &stop)), std::string("critic.cancelled"));
        auto rs = randomMutationSearch(c, 10, 1, leapFitness, &stop);
        QVERIFY(rs.ok());
        QCOMPARE(rs->stopReason, std::string("cancelled"));
        QCOMPARE(rs->proposals, 0);
    }
    void providerResultsSeparated() {
        const Composition c = fixture();
        auto off = runCriticAblation(c, leapCritique("offline"), cfgFor(10, 1), leapFitness).value();
        QCOMPARE(off.section, std::string("offline"));
        QVERIFY(off.realProviderStatus.rfind("not run", 0) == 0);
        Json jo = ablationToJson(off);
        QVERIFY(jo["offline"].isObject());
        QVERIFY(jo["real_provider"]["status"].asString().rfind("not run", 0) == 0);
        QVERIFY(!jo["real_provider"].contains("rows"));

        auto mock = runCriticAblation(c, leapCritique("mock"), cfgFor(10, 1), leapFitness).value();
        QCOMPARE(mock.section, std::string("offline"));
        QVERIFY(mock.sourceLabel.find("protocol test, not a real model") != std::string::npos);
        QVERIFY(ablationToJson(mock)["real_provider"]["status"].asString().rfind("not run", 0) == 0);

        auto model = runCriticAblation(c, leapCritique("model"), cfgFor(10, 1), leapFitness).value();
        QCOMPARE(model.section, std::string("real_provider"));
        Json jm = ablationToJson(model);
        QVERIFY(jm["real_provider"].contains("rows"));
        QCOMPARE(jm["real_provider"]["model"].asString(), std::string("m"));
        QVERIFY(!jm["offline"].contains("rows"));
    }
};

MG_QTEST_GUILESS_MAIN(test_critic_guided, TestCriticGuided)
#include "test_critic_guided.moc"
