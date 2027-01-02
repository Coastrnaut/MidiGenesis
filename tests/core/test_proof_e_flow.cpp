// MG-3602 (proof E, slice 1): the core sentence-to-song path over captured replies (core.proof_e_flow). The brief: the
// two profiles as data, the local reading of the two proof sentences, a sentence with no genre or two, the canonical JSON
// and its hash, the strict interpreter reply (prose, fences, oversize, another sentence, values the profile cannot play),
// the writer's BRIEF section. The run on a draft branch: brief and write sends with sent/outcome events, the clean funk
// chart kept with 2 sends, the industrial chart with one error repaired with 1 confirmed repair send, a declined repair,
// an uncertain write that blocks every next send until the person closes it (never resent), another backend, a brief
// edited after its preview, the comparison (and its mismatches), the main line untouched, the mock never a real model,
// and the timing bound on a 300-bar chart. Synthetic captured replies only (tests/fixtures/proof_e); no provider, no
// network, no program start. Both sentences come from the Proof E spec. Argument: the fixture folder.
// MG-3603: Apply (person only; stale after a brief edit or a main move; the kept chart byte for byte with one
// proof_e.apply event), Cancel (nothing on main) and the offline request (preset, stand-in note, no profile refused).
#include "mg_test_main.h"

#include <chrono>
#include <cstdio>
#include <fstream>
#include <optional>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/ai/brief.h"
#include "midigenesis/ai/verbs.h"
#include "midigenesis/core/private_marks.h"
#include "midigenesis/core/project.h"
#include "midigenesis/core/region_locks.h"
#include "midigenesis/mgl/chart_check.h"
#include "midigenesis/orchestration/candidate_flow.h"
#include "midigenesis/orchestration/chart_patch.h"
#include "midigenesis/orchestration/sentence_song.h"
#include "midigenesis/workspace/chart_project.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/store.h"

#define CHECK(x) do { if (!(x)) { std::printf("proof_e_flow_check: FAIL %s (line %d)\n", #x, __LINE__); return 1; } } while (0)
#define CODE(r, c) ([&](const auto& res_) { if (res_.ok()) std::printf("unexpected success\n"); else if (res_.error().code != (c)) std::printf("code %s: %s\n", res_.error().code.c_str(), res_.error().message.c_str()); return !res_.ok() && res_.error().code == (c); }(r))

namespace {
using namespace mg;
namespace br = mg::ai::brief;
namespace se = mg::orch::sentence;
namespace cp = mg::orch::chartpatch;

std::string dir;
const std::string kFunk = "a funk song at 104 BPM with a slap bass and a long horn break";
const std::string kMetal = "an industrial metal song at 140 BPM in drop D with a half-time bridge";
const std::string kBackend = "captured replies (mock)";

std::string slurp(const std::string& path) {
    std::ifstream f(path, std::ios::binary);
    std::ostringstream s;
    s << f.rdbuf();
    return s.str();
}
std::string fixture(const std::string& name) { return slurp(dir + "/" + name); }
std::string chartOf(const std::string& reply) {  // the text between BEGIN CHART and END CHART
    const auto a = reply.find("BEGIN CHART\n") + 12, e = reply.find("END CHART");
    return reply.substr(a, e - a);
}
bool hasField(const std::vector<std::string>& v, const std::string& f) { return std::find(v.begin(), v.end(), f) != v.end(); }
const br::LaneRow* laneOf(const br::Brief& b, const std::string& id) {
    for (const auto& l : b.lanes)
        if (l.id == id) return &l;
    return nullptr;
}

struct Captured {  // the scripted transport: one reply per call, every request kept
    std::vector<cp::Dispatch> replies;
    std::vector<std::string> requests;
    se::Transport transport() {
        return [this](const std::string& request) {
            requests.push_back(request);
            if (requests.size() > replies.size()) return cp::Dispatch{cp::DispatchStatus::Failed, {}};
            return replies[requests.size() - 1];
        };
    }
};
cp::Dispatch ok(const std::string& reply) { return {cp::DispatchStatus::Ok, reply}; }

struct Project {
    ws::MemoryWorkspaceStore store;
    std::optional<ws::WorkspaceService> svc;
    std::string mainRevision() { return svc->snapshot("main").value().revision.id.str(); }
};
bool open(Project& p) {
    auto created = ws::WorkspaceService::create(p.store, "Proof E");
    if (!created.ok()) return false;
    p.svc.emplace(std::move(created).take());
    return true;
}

int caseBrief() {
    // profiles: data, hashed, lanes from the dialects
    CHECK(br::profiles().size() == 2);
    for (const auto& p : br::profiles()) {
        CHECK(p.sha256.size() == 64 && !p.band.empty() && p.lanes.size() == chart::dialectInfo(p.dialect).lanes.size());
        CHECK(br::findProfile(p.idAtVersion()).ok());
    }
    CHECK(CODE(br::findProfile("polka@1"), "brief.unknown_profile"));
    CHECK(br::findProfile("industrial_metal@1").value().offlineStandIn && br::findProfile("industrial_metal@1").value().offlinePreset == "rock");
    // local brief, funk: said values explicit, the rest from the profile, nothing unresolved
    auto f = br::localBrief(kFunk);
    CHECK(f.ok());
    const br::Brief& fb = f.value();
    CHECK(fb.profile == "funk@1" && fb.tempo == 104 && fb.unresolved.empty());
    CHECK(hasField(fb.explicitFields, "profile") && hasField(fb.explicitFields, "tempo") && hasField(fb.explicitFields, "lanes"));
    CHECK(hasField(fb.inferredFields, "key") && fb.keyTonic == "A" && fb.keyMode == "dorian" && hasField(fb.inferredFields, "sections"));
    CHECK(fb.explicitFields.size() + fb.inferredFields.size() == br::briefFields().size());
    CHECK(laneOf(fb, "TPT") && laneOf(fb, "SAX") && laneOf(fb, "BONE") && laneOf(fb, "BASS"));
    CHECK(laneOf(fb, "BASS")->articulations == std::vector<std::string>{"slap"});
    CHECK(fb.kitRef == "funk-gm@1" && fb.swing == 56);
    // local brief, industrial metal: drop D is said (tuning), the key follows it (inferred)
    auto m = br::localBrief(kMetal);
    CHECK(m.ok() && m.value().profile == "industrial_metal@1" && m.value().tuning == "drop D" && m.value().tempo == 140);
    CHECK(hasField(m.value().explicitFields, "tuning") && hasField(m.value().inferredFields, "key") && m.value().keyTonic == "D");
    CHECK(m.value().unresolved.empty());
    // no genre: profile unresolved until the person picks one; two genres: the same
    auto none = br::localBrief("a slow song in 3/4 at 90 bpm");
    CHECK(none.ok() && none.value().profile.empty() && none.value().unresolved.size() == 1 && none.value().unresolved[0].field == "profile");
    br::Brief picked = none.value();
    CHECK(br::chooseProfile(picked, "funk@1").ok());
    CHECK((picked.unresolved.empty() && picked.tempo == 90 && picked.metreMap == std::vector<br::MetreRow>{{1, 3, 4}}));
    CHECK(hasField(picked.explicitFields, "metre_map") && hasField(picked.explicitFields, "profile"));
    auto two = br::localBrief("a funk metal crossover");
    CHECK(two.ok() && two.value().profile.empty() && two.value().unresolved[0].field == "profile");
    CHECK(CODE(br::localBrief(""), "brief.sentence"));
    CHECK(CODE(br::localBrief(std::string(4001, 'x')), "brief.sentence"));
    // canonical JSON and hash: a round trip keeps both; an edit changes the hash
    auto back = br::briefFromJson(br::briefToJson(fb));
    CHECK(back.ok() && br::briefJson(back.value()) == br::briefJson(fb) && br::briefHash(back.value()) == br::briefHash(fb));
    br::Brief edited = fb;
    edited.tempo = 108;
    CHECK(br::briefHash(edited) != br::briefHash(fb));
    // the interpreter request names the sentence and both profiles
    const std::string it = br::interpreterText(kFunk);
    CHECK(it.find("SENTENCE\n" + kFunk + "\nEND SENTENCE\n") != std::string::npos && it.find("profile funk@1") != std::string::npos &&
          it.find("profile industrial_metal@1") != std::string::npos && it.find("mg.brief/1") != std::string::npos);
    // the interpreter reply: exactly one mg.brief/1 object
    auto rf = br::readBriefReply(fixture("brief_funk.json"), kFunk);
    CHECK(rf.ok() && rf.value().profile == "funk@1" && rf.value().unresolved.empty() && rf.value().sections.size() == 6);
    auto rm = br::readBriefReply(fixture("brief_industrial.json"), kMetal);
    CHECK(rm.ok() && rm.value().unresolved.empty() && rm.value().locks == std::vector<std::string>{"CHOIR"});
    CHECK(CODE(br::readBriefReply(fixture("brief_prose.txt"), kFunk), "brief.reply_invalid"));
    CHECK(CODE(br::readBriefReply("```json\n" + fixture("brief_funk.json") + "```\n", kFunk), "brief.reply_invalid"));
    CHECK(CODE(br::readBriefReply(fixture("brief_funk.json") + "\nThat is the brief.", kFunk), "brief.reply_invalid"));
    CHECK(CODE(br::readBriefReply(fixture("brief_funk.json"), kMetal), "brief.reply_invalid"));
    CHECK(CODE(br::readBriefReply(std::string(br::kMaxReplyBytes + 1, ' '), kFunk), "brief.reply_invalid"));
    {
        std::string bad = fixture("brief_funk.json");
        bad.replace(bad.find("\"explicit\": [\"profile\", "), 24, "\"explicit\": [");  // profile marked nowhere
        CHECK(CODE(br::readBriefReply(bad, kFunk), "brief.reply_invalid"));
        std::string wrongType = fixture("brief_funk.json");
        wrongType.replace(wrongType.find("\"value\": 104"), 12, "\"value\": \"104\"");
        CHECK(CODE(br::readBriefReply(wrongType, kFunk), "brief.reply_invalid"));
    }
    {  // values the profile cannot play: unresolved, with the reason
        std::string text = fixture("brief_funk.json");
        text.replace(text.find("\"low\": 28, \"high\": 67"), 21, "\"low\": 10, \"high\": 67");
        text.replace(text.find("\"kit_ref\": \"funk-gm@1\""), 22, "\"kit_ref\": \"orchestra@1\"");
        text.replace(text.find("{\"id\": \"BONE\""), 13, "{\"id\": \"GTW\"");
        auto r = br::readBriefReply(text, kFunk);
        CHECK(r.ok() && r.value().unresolved.size() == 3);
        std::string fields;
        for (const auto& u : r.value().unresolved) fields += u.field + " ";
        CHECK(fields == "lanes lanes kit_ref ");
    }
    // the writer's BRIEF section: Band, Feel, Form, Sound and the canonical JSON
    const std::string blk = br::writerBriefBlock(rm.value());
    CHECK(blk.find("Band: KICK drums") == 0 && blk.find("Locked lanes (leave empty): CHOIR") != std::string::npos);
    CHECK(blk.find("key D minor (D E F G A Bb C)") != std::string::npos && blk.find("Form: Intro 4, Verse 8") != std::string::npos);
    CHECK(blk.find("Sound: kit industrial-gm@1; tuning drop D") != std::string::npos && blk.find("JSON " + br::briefJson(rm.value())) != std::string::npos);
    // the route limit: never cut
    ai::verbs::VerbInput in;
    in.privateMarks = [] { return mg::PrivateMarks{}; };
    in.verb = ai::verbs::Verb::Create;
    in.sentence = kMetal;
    in.brief = blk;
    in.limitBytes = 500;
    CHECK(CODE(ai::verbs::buildVerbRequest(in), "ai.verb.context_overflow"));
    // the comparison: every value kept by the matching chart; mismatches named
    const std::string funkChart = chartOf(fixture("write_funk_clean.txt"));
    const auto cmp = br::compareBrief(rf.value(), funkChart, chart::Dialect::Funk);
    CHECK(cmp.mismatches() == 0 && cmp.rows.back().field == "tuning" && cmp.rows.back().status == "not_checked");
    br::Brief off = rf.value();
    off.tempo = 120;
    off.locks = {"CLAV"};
    off.sections.pop_back();
    off.keyMode = "minor";
    const auto cmp2 = br::compareBrief(off, funkChart, chart::Dialect::Funk);
    std::string mis;
    for (const auto& r : cmp2.rows)
        if (r.status == "mismatch") mis += r.field + " ";
    CHECK(mis == "tempo key sections lock ");
    CHECK(br::compareBrief(rf.value(), funkChart, chart::Dialect::Industrial).mismatches() >= 1);  // another kit
    return 0;
}

// One run through the captured transport; returns the record (or prints the error).
int caseFlow() {
    // funk: AI brief, then a clean chart: kept with 2 sends, no repair, the main line untouched
    {
        Project p;
        CHECK(open(p));
        const std::string main0 = p.mainRevision();
        auto run = se::startRun(*p.svc, kBackend, true, ws::Actor::user());
        CHECK(run.ok());
        se::Run r = run.value();
        auto pb = se::prepareBrief(*p.svc, r, kFunk);
        CHECK(pb.ok() && pb.value().text == br::interpreterText(kFunk) && pb.value().cost.find("1 call") != std::string::npos);
        CHECK(pb.value().cost.find("mock, not a real model") != std::string::npos);
        Captured cap;
        cap.replies = {ok(fixture("brief_funk.json")), ok(fixture("write_funk_clean.txt"))};
        auto b = se::sendBrief(*p.svc, r, pb.value(), kBackend, cap.transport());
        CHECK(b.ok() && cap.requests.size() == 1 && cap.requests[0] == pb.value().text);
        CHECK(CODE(se::prepareBrief(*p.svc, r, kFunk), "proof_e.step_done"));
        auto pw = se::prepareWrite(*p.svc, r, b.value());
        CHECK(pw.ok());
        CHECK(pw.value().text.find("VERB create\nSENTENCE\n" + kFunk) == 0 && pw.value().text.find("\nBRIEF\nBand: ") != std::string::npos);
        CHECK(pw.value().text.find("END BRIEF\nFORMAT\n") != std::string::npos);
        auto flow = orch::CandidateFlow::open(*p.svc, r.branch);
        CHECK(flow.ok());
        auto rec = se::sendWrite(*p.svc, flow.value(), r, pw.value(), b.value(), kBackend, cap.transport(), cap.transport(),
                                 [](const std::string&) { return true; });
        if (!rec.ok()) std::printf("write: %s %s\n", rec.error().code.c_str(), rec.error().message.c_str());
        CHECK(rec.ok());
        const Json& j = rec.value();
        CHECK(j["schema"].asString() == "mg.proof_e.run/1" && j["outcome"].asString() == "kept" && j["sends"].asInt() == 2);
        CHECK(j["mock"].asBool() && !j["real_model"].asBool() && j["repair"].isNull() && j["candidate"].asString().empty());
        CHECK(cap.requests.size() == 2 && cap.requests[1] == pw.value().text);
        CHECK(r.chart == chartOf(fixture("write_funk_clean.txt")) && j["chart_sha256"].asString() == sha256Hex(r.chart));
        int mismatches = 0;
        for (const auto& row : j["comparison"].asArray()) mismatches += row["status"].asString() == "mismatch";
        CHECK(mismatches == 0);
        CHECK(p.mainRevision() == main0);  // only the person's Apply writes the main line
        // the AI's notes on the draft branch, as written (writer = the backend)
        auto head = p.svc->snapshot(r.branch);
        CHECK(head.ok() && ws::chartproj::chartSourceOf(head.value().envelope.score).value() == r.chart);
        CHECK(head.value().envelope.score.metadata.at(ws::chartproj::kWriterKey) == kBackend);
        CHECK(se::openRunSends(*p.svc, r).value().empty());
        CHECK(CODE(se::prepareWrite(*p.svc, r, b.value()), "proof_e.step_done"));
    }
    // MG-4253: a snare row of 20 steps in the reply is filled with rests: the song is kept, the check names the row, and no
    // repair is asked for (before: one more send).
    {
        Project p;
        CHECK(open(p));
        se::Run r = se::startRun(*p.svc, kBackend, true, ws::Actor::user()).value();
        std::string reply = fixture("write_funk_clean.txt");
        const std::string row = "snare .... X... .... X...";
        CHECK(reply.find(row) != std::string::npos);
        reply.insert(reply.find(row) + row.size(), " ....");
        const br::Brief b = br::readBriefReply(fixture("brief_funk.json"), kFunk).value();
        Captured cap;
        cap.replies = {ok(reply)};
        auto pw = se::prepareWrite(*p.svc, r, b);
        CHECK(pw.ok());
        auto flow = orch::CandidateFlow::open(*p.svc, r.branch).take();
        int asked = 0;
        auto rec = se::sendWrite(*p.svc, flow, r, pw.value(), b, kBackend, cap.transport(), cap.transport(), [&](const std::string&) { return ++asked > 0; });
        CHECK(rec.ok() && rec.value()["outcome"].asString() == "kept" && rec.value()["sends"].asInt() == 1 && cap.requests.size() == 1 && asked == 0);
        CHECK(rec.value()["repair"].isNull() && rec.value()["check"]["counts"]["error"].asInt() == 0);
        int named = 0;
        for (const auto& f : rec.value()["check"]["findings"].asArray()) named += f["code"].asString() == "chart.count.bar_steps" && f["severity"].asString() == "warning";
        CHECK(named == 1 && r.chart.find(row + " ....") != std::string::npos);  // the answer is kept as it was written
    }
    // industrial metal: one error, one confirmed repair send, the repaired chart kept
    {
        Project p;
        CHECK(open(p));
        const std::string main0 = p.mainRevision();
        se::Run r = se::startRun(*p.svc, kBackend, true, ws::Actor::user()).value();
        Captured cap;
        cap.replies = {ok(fixture("brief_industrial.json")), ok(fixture("write_industrial_error.txt")), ok(fixture("repair_industrial.txt"))};
        auto pb = se::prepareBrief(*p.svc, r, kMetal);
        auto b = se::sendBrief(*p.svc, r, pb.value(), kBackend, cap.transport());
        CHECK(b.ok());
        auto pw = se::prepareWrite(*p.svc, r, b.value());
        CHECK(pw.ok());
        auto flow = orch::CandidateFlow::open(*p.svc, r.branch).take();
        std::vector<std::string> confirmed;
        auto rec = se::sendWrite(*p.svc, flow, r, pw.value(), b.value(), kBackend, cap.transport(), cap.transport(), [&](const std::string& req) {
            confirmed.push_back(req);
            return true;
        });
        if (!rec.ok()) std::printf("write: %s %s\n", rec.error().code.c_str(), rec.error().message.c_str());
        CHECK(rec.ok());
        const Json& j = rec.value();
        if (j["outcome"].asString() != "kept") std::printf("record: %s\n", j.dump(2).c_str());
        CHECK(j["outcome"].asString() == "kept" && j["sends"].asInt() == 3 && cap.requests.size() == 3);
        CHECK(j["check"]["counts"]["error"].asInt() >= 1 && j["repair"]["outcome"].asString() == "repaired" && !r.candidate.empty());
        CHECK(confirmed.size() == 1 && confirmed[0] == cap.requests[2] && confirmed[0].find("--- PAT hook") != std::string::npos);
        CHECK(r.chart.find("M A4 4 C5 4 r 8") != std::string::npos && r.chart.find("Q4") == std::string::npos);
        CHECK(chart::checkChart(r.chart, chart::Dialect::Industrial).errors == 0);
        int mismatches = 0;
        std::string tuning;
        for (const auto& row : j["comparison"].asArray()) {
            mismatches += row["status"].asString() == "mismatch";
            if (row["field"].asString() == "tuning") tuning = row["status"].asString();
        }
        CHECK(mismatches == 0 && tuning == "not_checked");
        int repairSteps = 0;
        for (const auto& s : j["steps"].asArray()) repairSteps += s["step"].asString() == "repair";
        CHECK(repairSteps == 1 && j["steps"].size() == 3);
        CHECK(p.mainRevision() == main0 && se::openRunSends(*p.svc, r).value().empty());
    }
    // a declined repair: nothing sent, nothing kept, no open send
    {
        Project p;
        CHECK(open(p));
        se::Run r = se::startRun(*p.svc, kBackend, true, ws::Actor::user()).value();
        Captured cap;
        cap.replies = {ok(fixture("write_industrial_error.txt")), ok(fixture("repair_industrial.txt"))};
        const br::Brief b = br::readBriefReply(fixture("brief_industrial.json"), kMetal).value();  // edited locally, no interpreter call
        auto pw = se::prepareWrite(*p.svc, r, b);
        auto flow = orch::CandidateFlow::open(*p.svc, r.branch).take();
        auto rec = se::sendWrite(*p.svc, flow, r, pw.value(), b, kBackend, cap.transport(), cap.transport(), [](const std::string&) { return false; });
        CHECK(rec.ok() && rec.value()["outcome"].asString() == "declined" && rec.value()["sends"].asInt() == 1 && cap.requests.size() == 1);
        CHECK(r.chart.empty() && r.candidate.empty() && se::openRunSends(*p.svc, r).value().empty());
    }
    // an uncertain write: never resent; every next send refused until the person closes it; then a new run
    {
        Project p;
        CHECK(open(p));
        se::Run r = se::startRun(*p.svc, kBackend, true, ws::Actor::user()).value();
        const br::Brief b = br::readBriefReply(fixture("brief_funk.json"), kFunk).value();
        Captured cap;
        cap.replies = {cp::Dispatch{cp::DispatchStatus::Uncertain, {}}};
        auto pw = se::prepareWrite(*p.svc, r, b);
        auto flow = orch::CandidateFlow::open(*p.svc, r.branch).take();
        auto never = [](const std::string&) { return true; };
        CHECK(CODE(se::sendWrite(*p.svc, flow, r, pw.value(), b, kBackend, cap.transport(), cap.transport(), never), "proof_e.send_uncertain"));
        CHECK(cap.requests.size() == 1 && se::openRunSends(*p.svc, r).value().size() == 1);
        CHECK(CODE(se::prepareWrite(*p.svc, r, b), "proof_e.open_send"));
        CHECK(CODE(se::prepareBrief(*p.svc, r, kFunk), "proof_e.open_send"));
        CHECK(CODE(se::sendWrite(*p.svc, flow, r, pw.value(), b, kBackend, cap.transport(), cap.transport(), never), "proof_e.open_send"));
        CHECK(cap.requests.size() == 1);  // nothing resent
        // MG-3603 M1: the open send blocks a new run as well (another brief/* branch), until the person closes it
        CHECK(CODE(se::startRun(*p.svc, kBackend, true, ws::Actor::user()), "proof_e.open_send"));
        auto open = se::openSongSends(*p.svc);
        CHECK(open.ok() && open.value().size() == 1 && open.value()[0].branch == r.branch && open.value()[0].run == r.id);
        CHECK(CODE(se::closeSend(*p.svc, open.value()[0], ws::Actor::agent("writer")), "candidate.person_only"));
        auto closed = se::closeSend(*p.svc, open.value()[0], ws::Actor::user());
        CHECK(closed.ok() && closed.value()["outcome"].asString() == "uncertain_closed");
        CHECK(se::openSongSends(*p.svc).value().empty());
        CHECK(se::openRunSends(*p.svc, r).value().empty());
        CHECK(CODE(se::prepareWrite(*p.svc, r, b), "proof_e.step_done"));  // the person starts a new run
        se::Run r2 = se::startRun(*p.svc, kBackend, true, ws::Actor::user()).value();
        CHECK(r2.id != r.id && se::prepareWrite(*p.svc, r2, b).ok());
    }
    // refusals before any send: another backend, a brief edited after the preview, unresolved values
    {
        Project p;
        CHECK(open(p));
        se::Run r = se::startRun(*p.svc, kBackend, true, ws::Actor::user()).value();
        const br::Brief b = br::readBriefReply(fixture("brief_funk.json"), kFunk).value();
        Captured cap;
        cap.replies = {ok(fixture("write_funk_clean.txt"))};
        auto pw = se::prepareWrite(*p.svc, r, b);
        auto flow = orch::CandidateFlow::open(*p.svc, r.branch).take();
        auto yes = [](const std::string&) { return true; };
        CHECK(CODE(se::sendWrite(*p.svc, flow, r, pw.value(), b, "another backend", cap.transport(), cap.transport(), yes), "proof_e.backend"));
        br::Brief edited = b;
        edited.tempo = 110;
        CHECK(CODE(se::sendWrite(*p.svc, flow, r, pw.value(), edited, kBackend, cap.transport(), cap.transport(), yes), "proof_e.stale_brief"));
        CHECK(cap.requests.empty() && se::openRunSends(*p.svc, r).value().empty());
        br::Brief unresolved = b;
        unresolved.kitRef = "orchestra@1";
        CHECK(CODE(se::prepareWrite(*p.svc, r, unresolved), "brief.unresolved"));
        br::Brief aiUnresolved = b;
        aiUnresolved.unresolved.push_back(br::Unresolved{"sections", "the sentence asks for a long break; how many bars?"});
        CHECK(CODE(se::prepareWrite(*p.svc, r, aiUnresolved), "brief.unresolved"));
        // an interpreter reply that is no brief: refused, recorded, never resent
        Captured prose;
        prose.replies = {ok(fixture("brief_prose.txt"))};
        auto pb = se::prepareBrief(*p.svc, r, kFunk);
        CHECK(CODE(se::sendBrief(*p.svc, r, pb.value(), kBackend, prose.transport()), "brief.reply_invalid"));
        CHECK(prose.requests.size() == 1 && r.outcome == "refused" && se::openRunSends(*p.svc, r).value().empty());
        // a reply without a whole chart (a fragment): nothing kept
        se::Run r3 = se::startRun(*p.svc, kBackend, true, ws::Actor::user()).value();
        Captured frag;
        frag.replies = {ok("PAT hook LEAD\nM A4 4 r 12\n")};
        auto pw3 = se::prepareWrite(*p.svc, r3, b);
        auto flow3 = orch::CandidateFlow::open(*p.svc, r3.branch).take();
        r3.songOnDraft = true;  // MG-4803: as an earlier reply of this run left it; this reply puts no song on the draft
        CHECK(CODE(se::sendWrite(*p.svc, flow3, r3, pw3.value(), b, kBackend, frag.transport(), frag.transport(), yes), "proof_e.no_chart"));
        CHECK(!r3.songOnDraft);
        CHECK(r3.chart.empty() && frag.requests.size() == 1);
        CHECK(se::runRecord(r3)["outcome"].asString() == "declined" && se::runRecord(r3)["code"].asString() == "proof_e.no_chart");
    }
    return 0;
}

// MG-3603: a kept funk run over captured replies (brief + clean chart), for the Apply and Cancel cases.
bool keptFunk(Project& p, se::Run& r, br::Brief& brief) {
    if (!open(p)) return false;
    r = se::startRun(*p.svc, kBackend, true, ws::Actor::user()).value();
    Captured cap;
    cap.replies = {ok(fixture("brief_funk.json")), ok(fixture("write_funk_clean.txt"))};
    auto b = se::sendBrief(*p.svc, r, se::prepareBrief(*p.svc, r, kFunk).value(), kBackend, cap.transport());
    if (!b.ok()) return false;
    brief = b.value();
    auto pw = se::prepareWrite(*p.svc, r, brief);
    auto flow = orch::CandidateFlow::open(*p.svc, r.branch).take();
    auto rec = se::sendWrite(*p.svc, flow, r, pw.value(), brief, kBackend, cap.transport(), cap.transport(), [](const std::string&) { return true; });
    return rec.ok() && r.outcome == "kept";
}

int caseApply() {
    // Apply: person only; a brief edited after the result is stale; the main line gets the kept chart byte for byte as
    // AI-written notes with one proof_e.apply event; a second Apply is stale (main moved).
    {
        Project p;
        se::Run r;
        br::Brief b;
        CHECK(keptFunk(p, r, b));
        const std::string main0 = p.mainRevision();
        CHECK(CODE(se::applyKept(*p.svc, r, b, ws::Actor::agent("writer")), "candidate.person_only"));
        br::Brief edited = b;
        edited.tempo = 110;
        CHECK(CODE(se::applyKept(*p.svc, r, edited, ws::Actor::user()), "candidate.stale"));
        CHECK(p.mainRevision() == main0);
        auto a = se::applyKept(*p.svc, r, b, ws::Actor::user());
        if (!a.ok()) std::printf("apply: %s %s\n", a.error().code.c_str(), a.error().message.c_str());
        CHECK(a.ok() && p.mainRevision() != main0);
        auto head = p.svc->snapshot("main");
        CHECK(head.ok() && ws::chartproj::chartSourceOf(head.value().envelope.score).value() == r.chart);
        CHECK(head.value().envelope.score.metadata.at(ws::chartproj::kWriterKey) == kBackend);
        auto rd = p.svc->store().read();
        CHECK(rd.ok());
        auto ev = rd.value()->events(50);
        CHECK(ev.ok());
        int applies = 0;
        for (const auto& e : ev.value()) {
            if (e.kind != se::kApplyEvent) continue;
            ++applies;
            auto j = Json::parseStrict(e.payload);
            CHECK(j.ok() && j.value()["brief_sha256"].asString() == br::briefHash(b) && j.value()["chart_sha256"].asString() == sha256Hex(r.chart));
            CHECK(j.value()["version"].asString() == a.value().revision.str() && j.value()["mismatches"].asInt() == 0);
            CHECK(j.value()["check_counts"]["error"].asInt() == 0 && j.value()["mock"].asBool());
        }
        CHECK(applies == 1);
        CHECK(CODE(se::applyKept(*p.svc, r, b, ws::Actor::user()), "candidate.stale"));
    }
    // Apply after the main line moved: stale, nothing written
    {
        Project p;
        se::Run r;
        br::Brief b;
        CHECK(keptFunk(p, r, b));
        CHECK(ws::chartproj::importChart(*p.svc, "main", r.chart, r.dialect, "person", ws::Actor::user()).ok());
        const std::string main1 = p.mainRevision();
        CHECK(CODE(se::applyKept(*p.svc, r, b, ws::Actor::user()), "candidate.stale"));
        CHECK(p.mainRevision() == main1);
    }
    // Cancel: the main line gets nothing; the draft branch keeps the send records; Apply afterwards has nothing to apply
    {
        Project p;
        se::Run r;
        br::Brief b;
        CHECK(keptFunk(p, r, b));
        const std::string main0 = p.mainRevision();
        se::cancelRun(r);
        CHECK(r.outcome == "cancelled" && r.chart.empty());
        CHECK(CODE(se::applyKept(*p.svc, r, b, ws::Actor::user()), "proof_e.not_kept"));
        CHECK(p.mainRevision() == main0);
        CHECK(p.svc->snapshot(r.branch).ok() && r.steps.asArray().size() == 2);
    }
    return 0;
}

int caseOffline() {
    // The announced offline Write's request: the profile's preset, the brief's tempo, key, metre and sections; the
    // industrial profile's "rock" stand-in named in the notes; a brief without a profile refused.
    auto fb = br::readBriefReply(fixture("brief_funk.json"), kFunk);
    CHECK(fb.ok());
    auto fo = br::offlineRequest(fb.value());
    CHECK(fo.ok());
    const auto& fr = fo.value().request;
    CHECK(fr.preset == "funk" && fr.tempo && *fr.tempo == fb.value().tempo && fo.value().notes.empty());
    CHECK(fr.sections.size() == fb.value().sections.size() && fr.sections.front().label == fb.value().sections.front().name);
    CHECK(fr.sections.front().bars == fb.value().sections.front().bars);
    CHECK(fr.key && fr.key->scale == fb.value().keyMode);
    auto ib = br::readBriefReply(fixture("brief_industrial.json"), kMetal);
    CHECK(ib.ok());
    auto io = br::offlineRequest(ib.value());
    CHECK(io.ok() && io.value().request.preset == "rock" && *io.value().request.tempo == 140);
    bool standIn = false;
    for (const auto& n : io.value().notes) standIn = standIn || n.find("stands in") != std::string::npos;
    CHECK(standIn);
    auto none = br::localBrief("a song about rain");
    CHECK(none.ok() && none.value().profile.empty());
    CHECK(CODE(br::offlineRequest(none.value()), "brief.unresolved"));
    return 0;
}

// The timing bound (plan): brief, chart check and comparison on a 300-bar chart in under 1 s.
// MG-4619 FR-007, FR-012 (cutOffWriteNeverOnDraft): a write reply cut before END OF SONG never reaches the draft, is never
// repaired or resent; a write send refused as cut off commits nothing; a chart with an error and its end line still repairs
// (caseFlow); a brief cut in half is refused and not resent. Planted fault P7: the cutOff refusal removed.
int caseCutOff() {
    const br::Brief b = br::readBriefReply(fixture("brief_funk.json"), kFunk).value();
    {  // (a) END OF SONG removed, no stop reason
        Project p;
        CHECK(open(p));
        se::Run r = se::startRun(*p.svc, kBackend, true, ws::Actor::user()).value();
        std::string reply = fixture("write_funk_clean.txt");
        const auto end = reply.find("END OF SONG");
        CHECK(end != std::string::npos);
        reply = reply.substr(0, end);
        const std::string head0 = p.svc->snapshot(r.branch).value().token.str();
        Captured cap;
        cap.replies = {ok(reply), ok(fixture("repair_industrial.txt"))};
        auto pw = se::prepareWrite(*p.svc, r, b);
        CHECK(pw.ok());
        auto flow = orch::CandidateFlow::open(*p.svc, r.branch).take();
        int asked = 0;
        auto rec = se::sendWrite(*p.svc, flow, r, pw.value(), b, kBackend, cap.transport(), cap.transport(), [&](const std::string&) { return ++asked > 0; });
        CHECK(CODE(rec, "proof_e.reply_cut_off"));
        // MG-4619 T3 waits for the owner's yes: the message is the existing no-whole-song sentence until then
        CHECK(rec.error().message == "the reply holds no whole MG Chart song (a decline or a fragment); nothing is kept or resent");
        CHECK(r.outcome == "cut_off" && r.code == "proof_e.reply_cut_off" && !r.songOnDraft && r.chart.empty());
        CHECK(r.sends == 1 && cap.requests.size() == 1 && asked == 0);
        CHECK(p.svc->snapshot(r.branch).value().token.str() == head0);
    }
    {  // (b) the write send itself fails (route.cli.reply_cut_off at the transport): no commit, one send
        Project p;
        CHECK(open(p));
        se::Run r = se::startRun(*p.svc, kBackend, true, ws::Actor::user()).value();
        const std::string head0 = p.svc->snapshot(r.branch).value().token.str();
        Captured cap;
        cap.replies = {cp::Dispatch{cp::DispatchStatus::Failed, {}}};
        auto pw = se::prepareWrite(*p.svc, r, b);
        auto flow = orch::CandidateFlow::open(*p.svc, r.branch).take();
        auto rec = se::sendWrite(*p.svc, flow, r, pw.value(), b, kBackend, cap.transport(), cap.transport(), [](const std::string&) { return true; });
        CHECK(!rec.ok() && r.sends == 1 && cap.requests.size() == 1 && !r.songOnDraft);
        CHECK(p.svc->snapshot(r.branch).value().token.str() == head0);
    }
    {  // (d) a brief cut in half: the strict one-object reading refuses it; nothing is stored and nothing is resent
        Project p;
        CHECK(open(p));
        se::Run r = se::startRun(*p.svc, kBackend, true, ws::Actor::user()).value();
        const std::string whole = fixture("brief_funk.json");
        Captured cap;
        cap.replies = {ok(whole.substr(0, whole.size() / 2))};
        auto pb = se::prepareBrief(*p.svc, r, kFunk);
        CHECK(pb.ok());
        auto sent = se::sendBrief(*p.svc, r, pb.value(), kBackend, cap.transport());
        CHECK(!sent.ok() && cap.requests.size() == 1 && !r.briefStored);
    }
    return 0;
}

// MG-4619 FR-008 (cutRepairBlockRefused): a repair block shorter than the block sent, with no stop reason reported, may be cut
// off: refused as chart.repair.reply_cut_off and never applied; with a stop reported it is handled as before. Planted fault P8:
// the length check skipped.
int caseCutRepair() {
    for (const bool reported : {false, true}) {
        Project p;
        CHECK(open(p));
        se::Run r = se::startRun(*p.svc, kBackend, true, ws::Actor::user()).value();
        const br::Brief b = br::readBriefReply(fixture("brief_industrial.json"), kMetal).value();
        cp::Dispatch cut{cp::DispatchStatus::Ok, "PAT hook LEAD\nM A4 4 C5 4\n"};
        cut.stopReported = reported;
        Captured cap;
        cap.replies = {ok(fixture("write_industrial_error.txt")), cut};
        auto pw = se::prepareWrite(*p.svc, r, b);
        CHECK(pw.ok());
        auto flow = orch::CandidateFlow::open(*p.svc, r.branch).take();
        std::string head1;
        auto rec = se::sendWrite(*p.svc, flow, r, pw.value(), b, kBackend, cap.transport(), cap.transport(), [&](const std::string&) {
            head1 = p.svc->snapshot(r.branch).value().token.str();
            return true;
        });
        if (!rec.ok()) std::printf("write: %s %s\n", rec.error().code.c_str(), rec.error().message.c_str());
        CHECK(rec.ok() && cap.requests.size() == 2);
        std::string code, message;
        for (const auto& a : rec.value()["repair"]["attempts"].asArray())
            for (const auto& x : a["refusals"].asArray())
                if (code.empty()) {
                    code = x["code"].asString();
                    message = x["message"].asString();
                }
        if (!reported) {
            CHECK(code == "chart.repair.reply_cut_off");
            // MG-4619 T4 waits for the owner's yes: the message names only the refused block until then
            CHECK(message.find("hook") != std::string::npos && message.find("Claude Code") == std::string::npos);
            CHECK(r.candidate.empty() && p.svc->snapshot(r.branch).value().token.str() == head1);
        } else {
            CHECK(code != "chart.repair.reply_cut_off");
        }
    }
    return 0;
}

int caseTiming() {
    std::string chart = chartOf(fixture("write_funk_clean.txt"));
    chart = chart.substr(0, chart.find("SECTION \"Intro\""));
    for (const char* name : {"A", "B", "C"}) chart += std::string("SECTION \"") + name + "\" bars=100\n1-100 kitA, slap, chops, clav, tpt\n";
    chart += "END OF SONG\n";
    br::Brief b = br::readBriefReply(fixture("brief_funk.json"), kFunk).value();
    const auto t0 = std::chrono::steady_clock::now();
    auto local = br::localBrief(kFunk);
    const auto check = chart::checkChart(chart, chart::Dialect::Funk);
    const auto cmp = br::compareBrief(b, chart, chart::Dialect::Funk);
    const auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - t0).count();
    CHECK(local.ok() && check.summary.bars == 300 && check.errors == 0 && cmp.rows.size() > 5);
    std::printf("proof_e_flow_check: 300-bar brief, check and comparison in %lld ms\n", static_cast<long long>(ms));
    CHECK(ms < 1000);
    return 0;
}

// MG-4740: a lock in the open song or in the draft refuses every new song, so no step is sent or recorded, and the text names it.
bool edit(ws::WorkspaceService& svc, const std::string& branch, void (*change)(Composition&)) {
    auto b = ws::DocumentBridge::attach(svc, branch);
    if (!b.ok()) return false;
    Composition c = b.value().score();
    change(c);
    return b.value().edit(c, "by the person").ok();
}
void addLead(Composition& c) {
    Track t;
    t.id = c.allocateId();
    t.name = "Lead";
    Note n;
    n.id = c.allocateId();
    n.duration = 480;
    t.notes = {n};
    c.tracks = {t};
}
void lockLead(Composition& c) { c.tracks[0].locked = true; }
void unlockLead(Composition& c) { c.tracks[0].locked = false; }
void madeByAi(Composition& c) {  // MG-4447: the Lead's note is one that an AI wrote as a chart
    c.metadata[ws::chartproj::kWriterKey] = "claude";
    c.tracks[0].notes[0].motifId = "chart:A:1";
}
bool namesTheLock(const std::string& text) {
    const bool ok = text.find("track 'Lead'") != std::string::npos && text.find("Unlock it and ask again") != std::string::npos;
    if (!ok) std::printf("text: %s\n", text.c_str());
    return ok;
}

void breakRegionLocks(Composition& c) { c.metadata[kRegionLocksKey] = "{"; }
void removeRegionLocks(Composition& c) { c.metadata.erase(kRegionLocksKey); }

// MG-5098: region locks that cannot be read, before the run and between the preview and Send. Planted fault: 5098-new-song-says-unlock.
int caseUnreadableRegionLocks() {
    const auto says = [](const std::string& text) {
        std::printf("text: %s\n", text.c_str());
        return text.find("Remove them in the Region locks panel, or go back to a version whose locks can be read, then ask again. Nothing was sent") != std::string::npos &&
               text.find("nlock") == std::string::npos;
    };
    const br::Brief funk = br::readBriefReply(fixture("brief_funk.json"), kFunk).value();
    Project p;
    CHECK(open(p) && edit(*p.svc, "main", addLead) && edit(*p.svc, "main", breakRegionLocks));
    const auto refused = se::startRun(*p.svc, kBackend, true, ws::Actor::user());
    CHECK(CODE(refused, "proof_e.locked") && says(refused.error().message));
    CHECK(edit(*p.svc, "main", removeRegionLocks));
    se::Run r = se::startRun(*p.svc, kBackend, true, ws::Actor::user()).value();
    const auto pw = se::prepareWrite(*p.svc, r, funk);
    CHECK(pw.ok() && edit(*p.svc, "main", breakRegionLocks));
    Captured cap;
    auto flow = orch::CandidateFlow::open(*p.svc, r.branch).take();
    const auto write = se::sendWrite(*p.svc, flow, r, pw.value(), funk, kBackend, cap.transport(), cap.transport(), [](const std::string&) { return true; });
    CHECK(CODE(write, "proof_e.locked") && says(write.error().message));
    CHECK(cap.requests.empty() && r.sends == 0);
    return 0;
}

int caseLocks() {
    const auto yes = [](const std::string&) { return true; };
    const br::Brief funk = br::readBriefReply(fixture("brief_funk.json"), kFunk).value();
    for (const bool lockedFirst : {true, false}) {
        Project p;
        CHECK(open(p) && edit(*p.svc, "main", addLead));
        if (lockedFirst) {  // no run, so no draft that would keep the lock
            CHECK(edit(*p.svc, "main", lockLead));
            const auto refused = se::startRun(*p.svc, kBackend, true, ws::Actor::user());
            CHECK(CODE(refused, "proof_e.locked") && namesTheLock(refused.error().message));
            CHECK(edit(*p.svc, "main", unlockLead));
        }
        se::Run r = se::startRun(*p.svc, kBackend, true, ws::Actor::user()).value();
        Captured cap;
        cap.replies = {ok(fixture("brief_funk.json")), ok(fixture("write_funk_clean.txt"))};
        auto pb = se::prepareBrief(*p.svc, r, kFunk);
        auto pw = se::prepareWrite(*p.svc, r, funk);
        CHECK(pb.ok() && pw.ok());
        // The lock is set after both previews.
        CHECK(edit(*p.svc, "main", lockLead));
        auto flow = orch::CandidateFlow::open(*p.svc, r.branch).take();
        CHECK(CODE(se::prepareBrief(*p.svc, r, kFunk), "proof_e.locked") && CODE(se::prepareWrite(*p.svc, r, funk), "proof_e.locked"));
        const auto brief = se::sendBrief(*p.svc, r, pb.value(), kBackend, cap.transport());
        CHECK(CODE(brief, "proof_e.locked") && namesTheLock(brief.error().message));
        const auto write = se::sendWrite(*p.svc, flow, r, pw.value(), funk, kBackend, cap.transport(), cap.transport(), yes);
        CHECK(CODE(write, "proof_e.locked") && namesTheLock(write.error().message));
        CHECK(cap.requests.empty() && r.sends == 0 && r.steps.size() == 0 && se::openRunSends(*p.svc, r).value().empty());
        // Unlocked: the same run goes on.
        CHECK(edit(*p.svc, "main", unlockLead));
        cap.replies = {ok(fixture("write_funk_clean.txt"))};
        const auto kept = se::sendWrite(*p.svc, flow, r, pw.value(), funk, kBackend, cap.transport(), cap.transport(), yes);
        CHECK(kept.ok() && kept.value()["outcome"].asString() == "kept" && cap.requests.size() == 1);
    }
    // A lock in the draft alone refuses the new song too.
    {
        Project p;
        CHECK(open(p) && edit(*p.svc, "main", addLead));
        se::Run r = se::startRun(*p.svc, kBackend, true, ws::Actor::user()).value();
        CHECK(edit(*p.svc, r.branch, lockLead));
        CHECK(CODE(se::prepareWrite(*p.svc, r, funk), "proof_e.locked"));
    }
    // MG-4447: a song that is open read-only can store no answer, so neither the AI brief nor Write is prepared or sent. A run that has
    // sent nothing goes on when the song can be written again.
    {
        Project p;
        CHECK(open(p));
        se::Run r = se::startRun(*p.svc, kBackend, true, ws::Actor::user()).value();
        Captured cap;
        cap.replies = {ok(fixture("write_funk_clean.txt"))};
        auto pb = se::prepareBrief(*p.svc, r, kFunk);
        auto pw = se::prepareWrite(*p.svc, r, funk);
        auto flow = orch::CandidateFlow::open(*p.svc, r.branch).take();
        CHECK(pb.ok() && pw.ok());
        p.store.setReadOnly(true);
        CHECK(CODE(se::prepareBrief(*p.svc, r, kFunk), "ws.service.read_only") && CODE(se::prepareWrite(*p.svc, r, funk), "ws.service.read_only"));
        CHECK(!se::lockBeforeSend(*p.svc, r).ok());
        CHECK(CODE(se::sendBrief(*p.svc, r, pb.value(), kBackend, cap.transport()), "ws.service.read_only"));
        CHECK(CODE(se::sendWrite(*p.svc, flow, r, pw.value(), funk, kBackend, cap.transport(), cap.transport(), yes), "ws.service.read_only"));
        CHECK(cap.requests.empty() && r.sends == 0);
        p.store.setReadOnly(false);
        const auto kept = se::sendWrite(*p.svc, flow, r, pw.value(), funk, kBackend, cap.transport(), cap.transport(), yes);
        CHECK(kept.ok() && kept.value()["outcome"].asString() == "kept" && cap.requests.size() == 1);
    }
    // MG-4447: the run's line no longer holds only the copy of the song, or isn't the run's own: refused before the send.
    // [planted: no canStoreSong in sendWrite makes the first of them send]
    for (const bool foreign : {false, true}) {
        Project p;
        CHECK(open(p));
        CHECK(edit(*p.svc, "main", addLead) && edit(*p.svc, "main", madeByAi));
        se::Run r = se::startRun(*p.svc, kBackend, true, ws::Actor::user()).value();
        Captured cap;
        cap.replies = {ok(fixture("write_funk_clean.txt"))};
        auto pw = se::prepareWrite(*p.svc, r, funk);
        CHECK(pw.ok());
        if (foreign) {  // a line that somebody made without the mark of a run
            CHECK(p.svc->createBranch("brief/other", ws::BranchKind::Draft, "main", ws::Actor::user()).ok());
            r.branch = "brief/other";
        } else {
            CHECK(edit(*p.svc, r.branch, [](Composition& c) { c.title = "changed on the draft"; }));
        }
        auto flow = orch::CandidateFlow::open(*p.svc, r.branch).take();
        const auto again = se::prepareWrite(*p.svc, r, funk);
        CHECK(CODE(again, ws::chartproj::kProtectedCode) && again.error().message.find("Nothing was sent") != std::string::npos);
        CHECK(CODE(se::sendWrite(*p.svc, flow, r, pw.value(), funk, kBackend, cap.transport(), cap.transport(), yes), ws::chartproj::kProtectedCode));
        CHECK(cap.requests.empty() && r.sends == 0 && r.steps.size() == 0);
    }
    // The lock is set while the paid Write is under way: its song stays on the draft.
    {
        Project p;
        CHECK(open(p) && edit(*p.svc, "main", addLead));
        se::Run r = se::startRun(*p.svc, kBackend, true, ws::Actor::user()).value();
        auto pw = se::prepareWrite(*p.svc, r, funk);
        auto flow = orch::CandidateFlow::open(*p.svc, r.branch).take();
        int sent = 0;
        const auto slow = [&](const std::string&) {
            ++sent;
            (void)edit(*p.svc, "main", lockLead);
            return ok(fixture("write_funk_clean.txt"));
        };
        const auto kept = se::sendWrite(*p.svc, flow, r, pw.value(), funk, kBackend, slow, slow, yes);
        CHECK(kept.ok() && kept.value()["outcome"].asString() == "kept" && sent == 1 && r.songOnDraft && !r.chart.empty());
    }
    // The same while an answer with an error is under way, and again while the person is asked about the repair: no repair request.
    for (const bool whileAsked : {false, true}) {
        Project p;
        CHECK(open(p) && edit(*p.svc, "main", addLead));
        se::Run r = se::startRun(*p.svc, kBackend, true, ws::Actor::user()).value();
        const br::Brief metal = br::readBriefReply(fixture("brief_industrial.json"), kMetal).value();
        auto pw = se::prepareWrite(*p.svc, r, metal);
        auto flow = orch::CandidateFlow::open(*p.svc, r.branch).take();
        int sent = 0, asked = 0;
        const auto model = [&](const std::string&) {
            if (++sent == 1 && !whileAsked) (void)edit(*p.svc, "main", lockLead);
            return ok(fixture(sent == 1 ? "write_industrial_error.txt" : "repair_industrial.txt"));
        };
        const auto answered = [&](const std::string&) {
            ++asked;
            return edit(*p.svc, "main", lockLead);
        };
        const auto rec = se::sendWrite(*p.svc, flow, r, pw.value(), metal, kBackend, model, model, answered);
        CHECK(rec.ok() && sent == 1 && asked == (whileAsked ? 1 : 0));
        CHECK(rec.value()["outcome"].asString() == "declined" && r.code == "proof_e.locked" && namesTheLock(r.lockInTheWay));
        CHECK(r.lockInTheWay.find("Nothing was sent") == std::string::npos);  // the Write was sent and paid for
        CHECK(r.songOnDraft && se::openRunSends(*p.svc, r).value().empty());  // the paid song is kept
    }
    // The transport asks the locks last, after the sent event: the attempt is recorded as not sent, never as unknown or failed.
    const auto outcomes = [](ws::WorkspaceService& svc) {  // newest first
        std::vector<std::string> out;
        const auto read = svc.store().read();
        const auto events = read.value()->events(100000);
        for (const auto& e : events.value())
            if (e.kind == cp::kRepairOutcomeEvent) out.push_back(Json::parse(e.payload).value()["status"].asString());
        return out;
    };
    for (const std::string step : {"brief", "write", "repair"}) {
        Project p;
        CHECK(open(p) && edit(*p.svc, "main", addLead));
        se::Run r = se::startRun(*p.svc, kBackend, true, ws::Actor::user()).value();
        int sent = 0;
        const auto asksLast = [&](const std::string&) {
            const bool last = step != "repair" || sent == 1;
            if (last) (void)edit(*p.svc, "main", lockLead);
            if (const Status st = se::lockBeforeSend(*p.svc, r); !st.ok()) {
                cp::Dispatch d{cp::DispatchStatus::NotSent, st.error().message};
                d.code = st.error().code;
                return d;
            }
            ++sent;
            return ok(fixture("write_industrial_error.txt"));
        };
        if (step == "brief") {
            const auto prepared = se::prepareBrief(*p.svc, r, kFunk);
            const auto b = se::sendBrief(*p.svc, r, prepared.value(), kBackend, asksLast);
            CHECK(CODE(b, "proof_e.locked") && namesTheLock(b.error().message) && b.error().message.find("Nothing was sent") != std::string::npos);
        } else {
            const br::Brief metal = br::readBriefReply(fixture("brief_industrial.json"), kMetal).value();
            const auto prepared = se::prepareWrite(*p.svc, r, metal);
            auto flow = orch::CandidateFlow::open(*p.svc, r.branch).take();
            const auto rec = se::sendWrite(*p.svc, flow, r, prepared.value(), metal, kBackend, asksLast, asksLast, yes);
            if (step == "write") {
                CHECK(CODE(rec, "proof_e.locked") && namesTheLock(rec.error().message));
            } else {
                CHECK(rec.ok() && rec.value()["outcome"].asString() == "declined" && namesTheLock(r.lockInTheWay) && r.songOnDraft);
                CHECK(r.lockInTheWay.find("Nothing was sent") == std::string::npos);
            }
        }
        const int paid = step == "repair" ? 1 : 0;
        CHECK(sent == paid && r.sends == paid && r.code == "proof_e.locked");
        CHECK(!outcomes(*p.svc).empty() && outcomes(*p.svc).front() == "not_sent");
        CHECK(se::openSongSends(*p.svc).value().empty());  // nothing for the person to close
        CHECK(edit(*p.svc, "main", unlockLead) && se::startRun(*p.svc, kBackend, true, ws::Actor::user()).ok());
    }
    return 0;
}

// MG-4447: a song whose workspace would refuse the Write gets no AI brief either: not prepared, not sent, nothing recorded.
int caseBriefNeedsAPlaceForTheSong() {
    const auto markLead = [](ws::WorkspaceService& svc) {
        PrivateMarkPlace place;
        const Composition now = svc.snapshot("main").value().envelope.score;
        place.kind = PrivateMarkKind::Track;
        place.tracks = {now.tracks.at(0).id};
        auto mark = privateMarkFor(now, place);
        if (!mark.ok()) return false;
        ws::PrivateMarksChange step;
        step.branch = "main";
        step.add = std::move(mark).take();
        return svc.changePrivateMarks(step, ws::Actor::user()).ok();
    };
    const auto recorded = [](ws::WorkspaceService& svc) { return svc.store().read().value()->events(100000).value().size(); };
    const auto refused = [](const auto& r, const std::string& code) {
        if (!r.ok()) std::printf("text: %s: %s\n", r.error().code.c_str(), r.error().message.c_str());
        return !r.ok() && r.error().code.rfind(code, 0) == 0 && r.error().message.find("Nothing was sent") != std::string::npos;
    };
    {  // the control: no mark, as before
        Project p;
        CHECK(open(p) && edit(*p.svc, "main", addLead));
        se::Run r = se::startRun(*p.svc, kBackend, true, ws::Actor::user()).value();
        Captured cap;
        cap.replies = {ok(fixture("brief_funk.json"))};
        const auto pb = se::prepareBrief(*p.svc, r, kFunk);
        CHECK(pb.ok() && se::sendBrief(*p.svc, r, pb.value(), kBackend, cap.transport()).ok());
        CHECK(cap.requests.size() == 1 && r.sends == 1);
    }
    {  // marked before the run
        Project p;
        CHECK(open(p) && edit(*p.svc, "main", addLead) && markLead(*p.svc));
        se::Run r = se::startRun(*p.svc, kBackend, true, ws::Actor::user()).value();
        const auto before = recorded(*p.svc);
        CHECK(refused(se::prepareBrief(*p.svc, r, kFunk), "private."));
        CHECK(recorded(*p.svc) == before && r.sends == 0 && r.steps.size() == 0);
    }
    // Between the preview and Send: a track is marked, or the run's line no longer takes a whole new song.
    for (const bool marked : {true, false}) {
        Project p;
        CHECK(open(p) && edit(*p.svc, "main", addLead) && (marked || edit(*p.svc, "main", madeByAi)));
        se::Run r = se::startRun(*p.svc, kBackend, true, ws::Actor::user()).value();
        const auto pb = se::prepareBrief(*p.svc, r, kFunk);
        CHECK(pb.ok());
        if (marked) CHECK(markLead(*p.svc));
        else CHECK(edit(*p.svc, r.branch, [](Composition& c) { c.title = "changed on the draft"; }));
        Captured cap;
        cap.replies = {ok(fixture("brief_funk.json"))};
        const auto before = recorded(*p.svc);
        CHECK(refused(se::sendBrief(*p.svc, r, pb.value(), kBackend, cap.transport()), marked ? "private." : ws::chartproj::kProtectedCode));
        CHECK(cap.requests.empty() && recorded(*p.svc) == before && r.sends == 0 && r.steps.size() == 0);
        CHECK(se::openRunSends(*p.svc, r).value().empty());
    }
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(proof_e_flow_check, int argc, char** argv) {
    if (argc < 2) {
        std::printf("proof_e_flow_check: FAIL no fixture folder\n");
        return 1;
    }
    dir = argv[1];
    if (int rc = caseBrief()) return rc;
    if (int rc = caseFlow()) return rc;
    if (int rc = caseApply()) return rc;
    if (int rc = caseOffline()) return rc;
    if (int rc = caseTiming()) return rc;
    if (int rc = caseCutOff()) return rc;  // MG-4619
    if (int rc = caseCutRepair()) return rc;  // MG-4619
    if (int rc = caseLocks()) return rc;  // MG-4740
    if (int rc = caseBriefNeedsAPlaceForTheSong()) return rc;  // MG-4447
    if (int rc = caseUnreadableRegionLocks()) return rc;  // MG-5098
    std::printf("proof_e_flow_check: OK\n");
    return 0;
}
