// MG-2672 (extends MG-701): a critique round whose target finding is not in the measured critique carries no bar.
// (a) the round citation builder gives an unlocated citation for a missing target or one without a bar; (b) the findings
// view shows it with no navigation target and "not located in the song"; (c) a located citation encodes exactly as the
// pre-feature encoder did (nine keys, bar and bars); (d) an old record without "located" round-trips byte-identically;
// (e) "located": false with a stray bar re-serialises without it; (f) both citation checks refuse an unlocated citation;
// (g) an unlocated record read back compares equal (the resume replay test of the loop compares records with ==).
// Planted faults PF-1..PF-3 (tasks.md) were each applied by hand, seen to fail here and reverted.
#include "mg_test_main.h"

#include <cstdio>
#include <string>

#include "midigenesis/analysis/metric_registry.h"
#include "midigenesis/orchestration/agent_findings.h"
#include "midigenesis/orchestration/durable_critique.h"
#include "session_mode_fixture.h"

using namespace mg;
using namespace mg::orch;

namespace {

int g_failures = 0;
void expect(bool cond, const std::string& what) {
    if (!cond) {
        std::fprintf(stderr, "FAIL %s\n", what.c_str());
        ++g_failures;
    }
}

const ws::TaskId* taskOfKind(const SessionView& v, TaskKind k) {
    for (const auto& t : v.tasks)
        if (t.kind == k) return &t.record.id;
    return nullptr;
}

// The pre-feature citation encoder (MG-374), kept here as the golden.
Json oldCitationJson(const CritiqueCitation& c) {
    Json j = Json::object();
    j["tool"] = c.tool;
    j["metric"] = c.metric;
    j["kind"] = c.kind;
    j["track"] = c.track;
    j["bar"] = c.bar;
    j["bars"] = c.bars;
    j["value"] = c.value;
    j["typical"] = c.typical;
    j["deviation"] = c.deviation;
    return j;
}

CritiqueRoundRecord roundWith(const CritiqueCitation& c, const std::string& metric) {
    CritiqueRoundRecord r;
    r.loop = "loop1";
    r.round = 1;
    r.seed = 3;
    r.baseToken = "t";
    r.kept = false;
    r.reason = "no improvement";
    r.findingId = metric + "@bar2";
    r.citation = c;
    r.patchHash = std::string(64, 'a');
    r.revisionAfter = "r";
    return r;
}

void run() {
    const std::string metric = analysis::metricRegistry().front().id;
    // (a) the builder
    CriticReport rep;
    CriticFinding f;
    f.id = metric + "@bar4";
    f.metric = metric;
    f.kind = "bar";
    f.bar = 4;
    f.bars = 2;
    f.value = 0.9;
    f.typical = 0.5;
    f.deviation = 0.4;
    rep.findings = {f};
    const CritiqueCitation hit = roundCitation(rep, f.id, metric, "");
    expect(hit.located && hit.bar == 4 && hit.bars == 2 && hit.value == 0.9, "a found target is located at its bars");
    const CritiqueCitation miss = roundCitation(rep, metric + "@bar99", metric, "Bass");
    expect(!miss.located && miss.metric == metric && miss.track == "Bass" && miss.tool == "critic", "a missing target is unlocated");
    CriticReport nobar = rep;
    nobar.findings[0].bar = 0;
    expect(!roundCitation(nobar, f.id, metric, "").located, "a target without a bar is unlocated");

    // (c) located: byte-identical to the old encoder; (d) old record round trip
    const Json oldRecord = critiqueRoundToJson(roundWith(hit, metric));
    expect(oldRecord["citation"].dump() == oldCitationJson(hit).dump(), "a located citation encodes as before");
    auto back = critiqueRoundFromJson(Json::parse(oldRecord.dump()).value());
    expect(back.ok() && back.value().citation.located && critiqueRoundToJson(back.value()).dump() == oldRecord.dump(), "an old record round-trips byte-identically");

    // unlocated encoding
    const Json un = critiqueRoundToJson(roundWith(miss, metric));
    const Json& uc = un["citation"];
    expect(uc.contains("located") && uc["located"].asBool(true) == false && !uc.contains("bar") && !uc.contains("bars"),
           "an unlocated citation says located false and has no bar: " + uc.dump());
    // (e) a stray bar is dropped
    Json stray = un;
    stray["citation"]["bar"] = Json(7);
    stray["citation"]["bars"] = Json(2);
    auto sb = critiqueRoundFromJson(stray);
    expect(sb.ok() && !sb.value().citation.located && critiqueRoundToJson(sb.value()).dump() == un.dump(), "a stray bar is not re-serialised");
    // (g) read back equals
    auto ub = critiqueRoundFromJson(un);
    expect(ub.ok() && ub.value() == roundWith(miss, metric), "the unlocated record reads back equal");

    // (f) the citation checks refuse it
    const Composition empty;
    auto s1 = verifyFindingCitation(empty, miss);
    expect(!s1.ok() && s1.error().code == "orch.critique.citation" && s1.error().message == "the citation is not located", "finding check refuses");
    auto s2 = verifyToolCitation(empty, miss);
    expect(!s2.ok() && s2.error().code == "orch.critique.citation" && s2.error().message == "the citation is not located", "tool check refuses");

    // (b) the findings view
    ws::MemoryWorkspaceStore store;
    ws::IdGenerator ids;
    auto song = ws::WorkspaceService::create(store, "findings", ids).take();
    auto person = ws::DocumentBridge::attach(song).take();
    expect(person.edit(mgtest::modeSong(), "seed").ok(), "seed song");
    SessionService sessions(store, ids, mgtest::StepClock{});
    const auto sid = mgtest::createModeSession(sessions, ws::SessionMode::Guided, "main").take();
    const ws::TaskId review = *taskOfKind(sessions.load(sid).take(), TaskKind::Review);
    for (const auto& c : {miss, hit}) {
        auto tx = store.write().take();
        CritiqueRoundRecord r = roundWith(c, metric);
        r.baseToken = song.snapshot("main").take().token.str();
        expect(tx->appendEvent(ws::EventRecord{ids.next<ws::IdKind::Event>().take(), kCritiqueRoundEvent, review.str(), critiqueRoundToJson(r).dump(),
                                               ws::UtcTime{1700000400000}})
                   .ok(),
               "append round");
        expect(tx->commit().ok(), "commit");
    }
    auto fv = buildFindingsView(song, sessions, sid);
    expect(fv.ok(), "findings view");
    int unlocated = 0, located = 0;
    if (fv.ok())
        for (const auto& af : fv.value().findings) {
            if (af.source != FindingSource::CritiqueRound) continue;
            if (!af.located) {
                ++unlocated;
                expect(!af.target.located && !af.target.inSong && af.target.text() == "not located in the song", "no target: " + af.target.text());
                expect(af.explanation.find("(not located in the song)") != std::string::npos, "explanation says not located");
                expect(af.sourceText().find("bars ") == std::string::npos, "source text names no bars: " + af.sourceText());
            } else {
                ++located;
                expect(af.target.located && af.target.fromBar == 4 && af.target.text().find("bars 4-5") != std::string::npos, "located round at bars 4-5");
            }
        }
    expect(unlocated == 1 && located == 1, "one unlocated and one located round in the view");
}

}  // namespace

MG_TEST_MAIN(mg2672_unlocated_critique_check) {
    run();
    if (g_failures) {
        std::fprintf(stderr, "mg2672_unlocated_critique_check: %d failure(s)\n", g_failures);
        return 1;
    }
    std::printf("mg2672_unlocated_critique_check: OK\n");
    return 0;
}
