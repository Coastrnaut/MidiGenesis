// MG-3592 T009 (core.proof_d_cases): the 24 captured proof D cases on the Qt-free layers, no program start, no network.
// For each case folder (tests/fixtures/proof_d/cases): the MG-3589 verb layer builds the request from the case's song,
// selection, controls and locks; a question or a refusal is the outcome; otherwise the request text must equal
// expected_request.txt byte for byte. The stored reply (reply.txt) goes to the verb reply reader; an edit result is kept
// and applied through the MG-3590 candidate flow (a create result is imported as the song, as the panel's Apply does);
// cancel and stale steps from case.json are played. The outcome and the delta (versions and candidates added, the score
// hash before and after) are compared with case.json. Round-trip cases (ra-*) run after the 24 when present.
// Arguments: <cases dir> <repo root> [--write] (--write stores expected_request.txt and the expanded reply.txt).
#include "mg_test_main.h"

#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

#include "midigenesis/ai/verbs.h"
#include "midigenesis/core/project.h"
#include "midigenesis/generators/edit.h"
#include "midigenesis/mgl/chart.h"
#include "midigenesis/orchestration/candidate_flow.h"
#include "midigenesis/workspace/chart_project.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/store.h"
#include "proof_d_case.h"

namespace {
using namespace mg;
namespace v = mg::ai::verbs;
namespace cp = mg::ws::chartproj;
namespace fs = std::filesystem;
namespace pd = mg::test::proofd;

bool writeMode = false;
fs::path repoRoot;

std::string replaceAll(std::string s, const std::string& from, const std::string& to) {
    for (std::size_t i = 0; (i = s.find(from, i)) != std::string::npos; i += to.size()) s.replace(i, from.size(), to);
    return s;
}

std::string contextBlock(const v::VerbRequest& r) {
    std::string t = "BEGIN CONTEXT BEFORE\n";
    for (const auto& l : r.contextBefore) t += l + "\n";
    t += "END CONTEXT\nBEGIN CONTEXT AFTER\n";
    for (const auto& l : r.contextAfter) t += l + "\n";
    return t + "END CONTEXT";
}

std::string expand(std::string t, const v::VerbRequest& r, const std::string& removed) {
    t = replaceAll(t, "{{CONTEXT}}", contextBlock(r));
    t = replaceAll(t, "{{PLACEMENT}}", r.placements.empty() ? std::string("none") : r.placements.front().substr(0, r.placements.front().find(' ')));
    return replaceAll(t, "{{REMOVED}}", removed);
}

std::string join(const std::vector<std::string>& xs) {
    std::string s;
    for (std::size_t i = 0; i < xs.size(); ++i) s += (i ? " " : "") + xs[i];
    return s.empty() ? "none" : s;
}

void writeFile(const fs::path& p, const std::string& text) { std::ofstream(p, std::ios::binary) << text; }

// The case's manual edit: the first note of the "02 Snare" lane changes velocity (not through the chart).
Composition manualEdit(Composition c) {
    for (auto& t : c.tracks)
        if (t.name == "02 Snare" && !t.notes.empty()) t.notes.front().velocity = t.notes.front().velocity > 64 ? 30 : 120;
    return c;
}

struct Run {
    std::string outcome;
    bool textOk = true;
    std::int64_t versionsAdded = 0, candidatesAdded = 0;
    std::string hashBefore, hashAfter, resultHash;
};

Run runCase(pd::CapturedCase& c) {
    Run run;
    const mg::Json& steps = c.steps;
    ws::MemoryWorkspaceStore store;
    auto svc = ws::WorkspaceService::create(store, "proof-d " + c.id).value();
    ws::Actor person = ws::Actor::user();
    person.fileImport = true;
    std::string chartText;
    if (!c.fixture.empty()) {
        chartText = pd::readText(repoRoot / c.fixture).value_or("");
        const auto d = c.fixture.find("funk") != std::string::npos ? chart::Dialect::Funk : chart::Dialect::Industrial;
        if (auto r = cp::importChart(svc, "main", chartText, d, "claude-test", person); !r.ok()) {
            run.outcome = "fixture:" + r.error().code;
            return run;
        }
    }
    auto versions = [&]() -> std::int64_t {
        auto h = svc.history("main", 100000);
        return h.ok() ? static_cast<std::int64_t>(h.value().size()) : 0;
    };
    auto head = svc.snapshot("main");
    Composition base = head.ok() ? head.value().envelope.score : Composition{};
    const std::string token = head.ok() ? head.value().token.str() : std::string();
    const std::int64_t versionsBefore = versions();
    run.hashBefore = edit::canonicalEventHash(base);
    for (const auto& lane : steps["locks"].asArray())
        for (auto& t : base.tracks)
            if (t.name == lane.asString()) t.locked = true;
    Composition asked = steps["manual_edit"].asString() == "before_request" ? manualEdit(base) : base;

    v::VerbInput in;
    in.verb = c.verb == "create" ? v::Verb::Create : c.verb == "ask" ? v::Verb::Ask : c.verb == "section_edit" ? v::Verb::SectionEdit : v::Verb::GlobalChange;
    in.sentence = c.sentence;
    in.baseRevision = c.fixture.empty() ? std::string() : std::string("rev_case");
    in.baseToken = token;
    in.song = c.fixture.empty() ? nullptr : &asked;
    const mg::Json& sel = c.selection;
    if (sel.isObject()) {
        in.scope.occurrenceId = sel["occurrence"].asString();
        for (const auto& l : sel["lanes"].asArray()) in.scope.lanes.push_back(l.asString());
        if (sel["begin_bar"].asInt() > 0) {
            in.scope.begin = asked.timeMap.barToTick(static_cast<int>(sel["begin_bar"].asInt()) - 1);
            in.scope.end = asked.timeMap.barToTick(static_cast<int>(sel["end_bar"].asInt()) - 1);
        }
    }
    if (in.verb == v::Verb::GlobalChange) in.scope.permittedFields = v::fieldsNamedIn(c.sentence);
    if (steps["controls"]["tempo"].asInt() > 0) in.controls.tempo = static_cast<int>(steps["controls"]["tempo"].asInt());

    auto prepared = v::buildVerbRequest(in);
    auto finish = [&](std::string outcome) {
        run.outcome = std::move(outcome);
        run.versionsAdded = versions() - versionsBefore;
        auto h = svc.snapshot("main");
        run.hashAfter = h.ok() ? edit::canonicalEventHash(h.value().envelope.score) : run.hashBefore;
        return run;
    };
    if (!prepared.ok()) return finish(prepared.error().code);
    if (prepared.value().question) return finish("question." + prepared.value().question->kind);
    const v::VerbRequest& req = *prepared.value().request;
    if (writeMode) writeFile(c.dir / "expected_request.txt", req.text);
    else if (!c.hasExpectedRequest || c.expectedRequest != req.text) {
        run.textOk = false;
        std::printf("%s request: %s\n", c.id.c_str(), c.hasExpectedRequest ? pd::firstDifference(c.expectedRequest, req.text).c_str() : "expected_request.txt missing");
    }
    if (steps["cancel_at"].asString() == "sending") return finish("cancelled");  // stopped before a reply: nothing read

    const Composition* basePtr = c.fixture.empty() ? nullptr : &asked;
    std::string reply = c.reply;
    if (writeMode) {  // the stored reply as the AI would send it: the request's context and placement echoed
        reply = expand(reply, req, "none");
        auto probe = v::checkVerbReply(req, basePtr, reply);
        if (probe.ok() && !probe.value().removedEvents.empty()) reply = expand(c.reply, req, join(probe.value().removedEvents));
        writeFile(c.dir / "reply.txt", reply);
    }
    auto checked = v::checkVerbReply(req, basePtr, reply, chart::Dialect::Industrial);
    if (!checked.ok()) return finish(checked.error().code);
    const v::VerbCheck& chk = checked.value();
    if (chk.kind == v::ReplyKind::Decline) return finish("declined");
    if (!chk.diagnostics.empty()) return finish("diagnostics");
    if (in.verb == v::Verb::Ask) return finish(req.chartStale ? "answered.stale" : "answered");
    if (!chk.canApply()) return finish("not_applicable");
    run.resultHash = edit::canonicalEventHash(*chk.result);
    if (in.verb == v::Verb::Create) {
        if (steps["cancel_at"].asString() == "preview") return finish("cancelled");
        if (steps["manual_edit"].asString() == "before_apply") {  // an unrelated song is open and edited first
            if (!cp::importChart(svc, "main", "SONG \"Open\"\nTEMPO 100\nMETRE 4/4\nKEY C D E F G A B\nPAT p BASS\nG X... : C2\nSECTION \"A\" bars=1\n1 p\nEND OF SONG\n",
                                 chart::Dialect::Industrial, "claude-test", person).ok())
                return finish("fixture:open_song");
        }
        auto r = cp::importChart(svc, "main", chk.resultChart, chk.dialect, "claude-code", ws::Actor::user());
        return finish(r.ok() ? "applied" : r.error().code);
    }
    auto flow = orch::CandidateFlow::open(svc, "main");
    if (!flow.ok()) return finish("flow:" + flow.error().code);
    edit::CandidateDetails det;
    det.tool = std::string("ai.verb.") + v::verbName(in.verb);
    det.parameters = {{"provider", "claude-code"}, {"request_sha256", req.textSha256}, {"case", c.id}};
    auto id = flow.value().keep(chk.proposal(req, base), det, orch::CandidateSource::AiVerb);
    if (!id.ok()) return finish(id.error().code);
    run.candidatesAdded = 1;
    if (steps["cancel_at"].asString() == "preview") {
        (void)flow.value().discard(id.value());
        return finish("cancelled");
    }
    if (steps["manual_edit"].asString() == "before_apply") {
        auto h = svc.snapshot("main").value();
        ws::ChangeRequest change{"main", h.token.str(), ws::envelopeFromScore(manualEdit(h.envelope.score)).value(), ws::ChangeKind::ManualEdit, "manual edit", "song", {}};
        if (!svc.commit(change, ws::Actor::user()).ok()) return finish("fixture:manual_edit");
    }
    auto applied = flow.value().apply(id.value(), ws::Actor::user(), "AI " + std::string(v::verbName(in.verb)));
    if (!applied.ok()) return finish(applied.error().code);
    if (steps["round_trip"].asBool()) {
        if (!flow.value().undo(id.value(), ws::Actor::user()).ok()) return finish("undo_refused");
        return finish("applied.undone");
    }
    return finish("applied");
}

bool deltaOk(const pd::CapturedCase& c, const Run& r) {
    bool ok = r.versionsAdded == c.delta.versionsAdded && r.candidatesAdded == c.delta.candidatesAdded;
    if (c.delta.scoreHashAfter == "base") ok = ok && r.hashAfter == r.hashBefore;
    if (c.delta.scoreHashAfter == "result" && c.verb != "create" && c.kind != "stale") ok = ok && r.hashAfter == r.resultHash;
    if (!ok)
        std::printf("%s delta: versions %lld (want %lld), candidates %lld (want %lld), score %s\n", c.id.c_str(), static_cast<long long>(r.versionsAdded),
                    static_cast<long long>(c.delta.versionsAdded), static_cast<long long>(r.candidatesAdded), static_cast<long long>(c.delta.candidatesAdded),
                    r.hashAfter == r.hashBefore ? "unchanged" : "changed");
    return ok;
}

}  // namespace

MG_TEST_MAIN_ARGS(proof_d_cases_check, int argc, char** argv) {
    if (argc < 3) {
        std::printf("proof_d_cases_check: usage: <cases dir> <repo root> [--write]\n");
        return 2;
    }
    const fs::path casesDir = argv[1];
    repoRoot = argv[2];
    writeMode = argc > 3 && std::strcmp(argv[3], "--write") == 0;
    int cases = 0, passed = 0, trips = 0, tripsPassed = 0;
    for (const auto& dir : pd::caseFolders(casesDir)) {
        std::string error;
        auto c = pd::loadCase(dir, error);
        if (!c) {
            std::printf("proof_d_cases_check: FAIL %s\n", error.c_str());
            return 1;
        }
        const Run r = runCase(*c);
        const bool dOk = deltaOk(*c, r);
        const std::string line = pd::resultLine(*c, r.outcome, r.textOk, dOk);
        std::printf("%s\n", line.c_str());
        const bool pass = line.size() >= 4 && line.compare(line.size() - 4, 4, "PASS") == 0;
        if (c->id.rfind("ra-", 0) == 0) {
            ++trips;
            tripsPassed += pass;
        } else {
            ++cases;
            passed += pass;
        }
    }
    std::printf("proof_d: %d/%d cases, round_trip: %d/%d\n", passed, cases, tripsPassed, trips);
    if (cases == 24 && passed == 24 && tripsPassed == trips && trips == 2) {
        std::printf("proof_d_cases_check: OK\n");
        return 0;
    }
    std::printf("proof_d_cases_check: FAILED\n");
    return 1;
}
