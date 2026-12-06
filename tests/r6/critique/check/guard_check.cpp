// MG-747 (R6-159) core.r6_commentary_guard: the critique check and commentary guard. Planted contradicted and
// unsupported statements are marked and counted, supported and not-checkable text stays byte-identical, nothing is
// removed; faithful commentary is unmarked; listening commentary is rejected as before (no guard block); the located
// fact in the named section is used; critic-diff expected claims are labelled; output is byte-identical across runs.
// Mock commentary comes from the scripted mock provider (labelled mock, never a real model). Qt-free, offline.
// Usage: r6_commentary_guard_check <repo root>
#include "mg_test_main.h"

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/ai/provider.h"
#include "midigenesis/core/json.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/orchestration/critique_check_guard.h"
#include "midigenesis/orchestration/independent_critic.h"
#include "midigenesis/orchestration/state.h"

using namespace mg;

namespace {

int failures = 0;
void check(bool ok, const std::string& what) {
    if (!ok) {
        ++failures;
        std::printf("FAIL %s\n", what.c_str());
    }
}

std::string readFile(const std::filesystem::path& p) {
    std::ifstream in(p, std::ios::binary);
    std::stringstream ss;
    ss << in.rdbuf();
    std::string s;
    for (char c : ss.str())
        if (c != '\r') s += c;
    return s;
}

const orch::CritiqueMatch* matchOf(const orch::CritiqueCheck& c, const std::string& needle) {
    for (std::size_t i = 0; i < c.statements.size(); ++i)
        if (c.statements[i].text.find(needle) != std::string::npos) return &c.matches[i];
    return nullptr;
}

// ---------------- fixture file cases (tests/r6/critique/check/) ----------------
void fixtureCases(const std::filesystem::path& dir) {
    auto fj = Json::parse(readFile(dir / "facts.json"));
    check(fj.ok(), "facts.json parses");
    if (!fj.ok()) return;
    const auto facts = orch::critiqueFactSetFromJson(fj.value());

    const std::string faithful = readFile(dir / "faithful.txt");
    const auto f = orch::checkCritique(faithful, facts);
    check(f.outcome == "all_supported", "faithful commentary: outcome all_supported (got " + f.outcome + ")");
    check(f.counts.contradicted == 0 && f.counts.unsupported == 0 && f.counts.supported >= 2,
          "faithful commentary: >= 2 supported, 0 contradicted, 0 unsupported");
    check(orch::markCritique(faithful, f) == faithful, "faithful commentary: marked text equals the commentary");

    const std::string planted = readFile(dir / "planted.txt");
    const auto p = orch::checkCritique(planted, facts);
    check(p.outcome == "unsupported_present", "planted commentary: outcome unsupported_present");
    check(p.counts.contradicted == 1 && p.counts.unsupported == 1 && p.counts.supported == 2 && p.counts.notCheckable == 1 &&
              p.counts.total == 5,
          "planted commentary: 2 supported, 1 contradicted, 1 unsupported, 1 not checkable (got " +
              std::to_string(p.counts.supported) + "/" + std::to_string(p.counts.contradicted) + "/" +
              std::to_string(p.counts.unsupported) + "/" + std::to_string(p.counts.notCheckable) + "/" +
              std::to_string(p.counts.total) + ")");
    const std::string marked = orch::markCritique(planted, p);
    // Every contradicted or unsupported statement is followed by its mark; removing the marks gives the text back.
    std::size_t marks = 0;
    std::string unmarked = marked;
    for (const char* label : {" [contradicted: ", " [unsupported: "}) {
        std::size_t at;
        while ((at = unmarked.find(label)) != std::string::npos) {
            const auto close = unmarked.find(']', at);
            unmarked.erase(at, close - at + 1);
            ++marks;
        }
    }
    check(marks == 2, "planted commentary: 2 marks (got " + std::to_string(marks) + ")");
    check(unmarked == planted, "planted commentary: removing the marks gives the commentary byte for byte (nothing removed or altered)");
    for (std::size_t i = 0; i < p.statements.size(); ++i) {
        const auto& st = p.statements[i];
        const auto& m = p.matches[i];
        const std::string mark = " [" + m.label + ": " + m.reason + "]";
        const bool flagged = m.label == "contradicted" || m.label == "unsupported";
        const auto pos = marked.find(st.text);
        check(pos != std::string::npos, "statement text kept in the marked copy: " + st.text);
        if (pos == std::string::npos) continue;
        const bool hasMark = marked.compare(pos + st.text.size(), mark.size(), mark) == 0;
        check(flagged == hasMark, (flagged ? "flagged statement unmarked: " : "unflagged statement altered: ") + st.text);
    }
    const auto* num = matchOf(p, "0.80");
    check(num && num->label == "contradicted" && num->reason == "number", "planted number: contradicted/number");
    const auto* inv = matchOf(p, "sparkle");
    check(inv && inv->label == "unsupported" && inv->reason == "unknown_metric", "invented metric: unsupported/unknown_metric");
    const auto* loc = matchOf(p, "CHORUS_1");
    check(loc && loc->label == "supported" && loc->factId == "F-L2",
          "located statement uses the located fact of the section it names (F-L2)");

    // JSON: byte-identical across runs, schema and counts present.
    const auto j1 = orch::critiqueCheckJson(p, planted).dump(1), j2 = orch::critiqueCheckJson(orch::checkCritique(planted, facts), planted).dump(1);
    check(j1 == j2, "critiqueCheckJson byte-identical across runs");
    auto j = Json::parse(j1);
    check(j.ok() && j.value()["schema"].asString() == "mg.critique.check/1" && j.value()["counts"]["contradicted"].asInt() == 1 &&
              j.value()["marked"].asString() == marked,
          "critiqueCheckJson: schema, counts and marked text");

    // Empty text: no statements, all_supported.
    const auto e = orch::checkCritique("", facts);
    check(e.statements.empty() && e.counts.total == 0 && e.outcome == "all_supported", "empty critique: all_supported, no statements");
    // Only taste: not checkable, all_supported.
    const auto t = orch::checkCritique("The chorus feels warm and lovely.", facts);
    check(t.counts.notCheckable == t.counts.total && t.counts.total >= 1 && t.outcome == "all_supported",
          "taste only: every statement not checkable, all_supported");
}

// ---------------- the critic's commentary through the guard (mock provider) ----------------
ai::ProviderCapabilities mockCaps() {
    auto c = ai::claudeCapabilities();
    c.kind = ai::ProviderKind::Mock;
    c.remote = false;
    return c;
}
ai::StructuredResponse okText(std::string t) {
    ai::StructuredResponse r;
    r.ok = true;
    r.text = std::move(t);
    r.stopReason = ai::StopReason::EndTurn;
    return r;
}

orch::CriticInput handInput() {
    const char* kHand = "MGL 1\nPPQ 96\nKEY C_MAJOR\nMETER 4/4\nSECTION A 4 BARS\nSECTION B 4 BARS\nTRACK LD { ROLE lead }\n";
    auto parsed = mgl::parseText(kHand);
    mgl::Project proj;
    proj.plan = *parsed.document;
    auto c = mgl::compile(proj.plan);
    proj.score = *c.composition;
    Track* t = &proj.score.tracks.front();
    const int step[] = {60, 62, 64, 65, 67, 65, 64, 62};
    const int leap[] = {60, 69, 59, 71, 60, 72, 57, 70};
    for (int b = 0; b < 8; ++b)
        for (int k = 0; k < 8; ++k) {
            Note n;
            n.id = proj.score.allocateId();
            n.start = b * 384 + k * 48;
            n.duration = 48;
            n.pitch = b == 4 ? leap[k] : step[k];
            t->notes.push_back(n);
        }
    t->sortEvents();
    return orch::criticInputFrom(orch::buildSnapshot(proj, {}, 1, 0));
}

std::string fmt2(double v) {
    char b[32];
    std::snprintf(b, sizeof b, "%.2f", v);
    return b;
}

void commentaryCases() {
    const auto in = handInput();
    orch::CriticOptions o;
    o.metrics = {"melody.stepwise_ratio"};
    const auto offline = orch::critique(in, o);
    const orch::CriticFinding* bar5 = nullptr;
    for (const auto& f : offline.findings)
        if (f.kind == "bar" && f.bar == 5) bar5 = &f;
    check(bar5 != nullptr, "hand score: the critic flags bar 5");
    if (!bar5) return;
    check(offline.commentaryCheck.state.empty(), "no commentary: no guard block");
    check(orch::criticReportToJson(offline).asObject().count("commentary_check") == 0, "no commentary: report JSON unchanged (no commentary_check)");

    const std::string good = "melody.stepwise_ratio is " + fmt2(bar5->value) + " in bar 5.";
    const std::string bad = "melody.stepwise_ratio is " + fmt2(bar5->value + 0.3) + " in bar 5.";
    const std::string text = good + " " + bad + " The groove sparkle is 0.50.";
    Json reply = Json::object();
    reply["commentary"] = text;
    ai::ScriptedModelProvider mock("scripted-critic", mockCaps(), {okText(reply.dump())});
    orch::RoleContext ctx;
    ctx.provider = &mock;
    const auto r = orch::critique(in, o, ctx);
    check(r.commentary == text, "commentary kept as received");
    check(r.provenance.source == orch::ProvenanceSource::Mock, "commentary labelled mock");
    check(r.commentaryCheck.state == "checked", "commentary checked");
    const auto& c = r.commentaryCheck.check;
    check(c.counts.supported == 1 && c.counts.contradicted == 1 && c.counts.unsupported == 1,
          "commentary counts: 1 supported, 1 contradicted, 1 unsupported (got " + std::to_string(c.counts.supported) + "/" +
              std::to_string(c.counts.contradicted) + "/" + std::to_string(c.counts.unsupported) + ")");
    check(r.commentaryCheck.marked.rfind(good + " ", 0) == 0, "supported statement unchanged at the start of the marked text");
    check(r.commentaryCheck.marked.find(bad + " [contradicted: number]") != std::string::npos, "contradicted statement marked");
    check(r.commentaryCheck.marked.find("0.50. [unsupported: unknown_metric]") != std::string::npos, "unknown metric marked unsupported");
    const Json rj = orch::criticReportToJson(r);
    check(rj["commentary_check"]["counts"]["contradicted"].asInt() == 1 && rj["commentary_check"]["state"].asString() == "checked",
          "report JSON carries commentary_check");
    ai::ScriptedModelProvider again("scripted-critic", mockCaps(), {okText(reply.dump())});
    orch::RoleContext ctx2;
    ctx2.provider = &again;
    check(rj.dump() == orch::criticReportToJson(orch::critique(in, o, ctx2)).dump(),
          "guarded report byte-identical across runs");

    // Listening claim: rejected as before; no guard block.
    ai::ScriptedModelProvider listen("scripted-critic", mockCaps(), {okText(R"({"commentary":"I listened to it and bar 5 sounds wrong."})")});
    orch::RoleContext lctx;
    lctx.provider = &listen;
    const auto l = orch::critique(in, o, lctx);
    check(l.commentary.empty() && l.commentaryCheck.state.empty(), "listening commentary rejected; no guard block");

    // Critic diff expected claims: labelled per change, nothing applied.
    const auto facts = orch::critiqueFactsFromScore(in.score, offline);
    orch::CriticDiffChange ch;
    ch.op = "replace";
    ch.statement = "TRACK LD";
    ch.expected = bad;
    orch::CriticDiffChange ok = ch;
    ok.expected = good;
    const auto dc = orch::checkCriticDiffClaims({ch, ok}, facts);
    check(dc.size() == 2 && dc[0].counts.contradicted == 1 && dc[1].counts.supported == 1, "critic diff: expected claims labelled per change");

    // Facts from the score: metric fact of the registry value, located fact F<n> in section B, sections A and B.
    bool located = false, metric = false;
    for (const auto& f : facts.facts) {
        located = located || (f.kind == "located" && f.metric == "melody.stepwise_ratio" && f.section == "B");
        metric = metric || (f.kind == "metric" && f.id == "M-melody.stepwise_ratio");
    }
    check(located && metric && facts.sections.size() == 2 && facts.sections[1].startBar == 5 && facts.sections[1].endBar == 8,
          "facts from the score: metric, located (section B) and sections A 1-4, B 5-8");
}

}  // namespace

MG_TEST_MAIN_ARGS(r6_commentary_guard_check, int argc, char** argv) {
    if (argc < 2) {
        std::printf("usage: r6_commentary_guard_check <repo root>\n");
        return 2;
    }
    fixtureCases(std::filesystem::path(argv[1]) / "tests/r6/critique/check");
    commentaryCases();
    if (failures) {
        std::printf("r6_commentary_guard_check: %d failure(s)\n", failures);
        return 1;
    }
    std::printf("r6_commentary_guard_check: OK\n");
    return 0;
}
