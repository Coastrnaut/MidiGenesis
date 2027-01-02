#pragma once
// MG-4958: a song with the branches "main" and "idea" that differ, and AI stand-ins, for the tests of the feature.
#include <QString>

#include <atomic>
#include <chrono>
#include <fstream>
#include <functional>
#include <sstream>
#include <string>
#include <thread>
#include <utility>

#include "ai_verb_transport.h"
#include "midigenesis/ai/verbs.h"
#include "midigenesis/core/json.h"
#include "midigenesis/generators/edit.h"
#include "midigenesis/orchestration/candidate_flow.h"
#include "midigenesis/workspace/chart_project.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/service.h"

namespace mg4958 {
namespace v = mg::ai::verbs;

inline const char* const kHalfTime = "make the drums half-time here";
// Words of the AI tab that both tests look for.
inline const QString kPrepareAgain =
    QStringLiteral("Nothing was sent: the window shows another branch now, and this preview was made for the one before. Press Prepare for a new preview.");
inline const QString kOfIdea =
    QStringLiteral("This answer was made for another branch of the song (idea), so it can't be applied here. You can show, copy, save or delete it.");

// The same for an answer that waits as a result: the tab has no buttons to show, copy or delete it.
inline const QString kResultOfIdea =
    QStringLiteral("This answer was made for another branch of the song (idea), so it can't be applied here. Go back to that branch to apply it, or save the answer as a file.");

inline std::string fixture(const std::string& rel) {
    std::ifstream f(std::string(MG_FIXTURE_DIR) + "/ai_verbs/" + rel, std::ios::binary);
    std::ostringstream s;
    s << f.rdbuf();
    return s.str();
}

inline std::string replaced(std::string s, const std::string& from, const std::string& to) {
    for (std::size_t i = 0; (i = s.find(from, i)) != std::string::npos; i += to.size()) s.replace(i, from.size(), to);
    return s;
}

inline std::string head(mg::ws::WorkspaceService& svc, const char* branch) { return svc.snapshot(branch).value().revision.id.str(); }
inline mg::Composition score(mg::ws::WorkspaceService& svc, const char* branch) { return svc.snapshot(branch).value().envelope.score; }

inline bool commitOn(mg::ws::WorkspaceService& svc, const char* branch, const mg::Composition& c) {
    const auto now = svc.snapshot(branch).value();
    mg::ws::ChangeRequest req{branch, now.token.str(), mg::ws::envelopeFromScore(c).value(), mg::ws::ChangeKind::ManualEdit, "song", "song", {}};
    return svc.commit(req, mg::ws::Actor::user()).ok();
}

inline bool ideaFromMain(mg::ws::WorkspaceService& svc) {
    return svc.createBranch("idea", mg::ws::BranchKind::Alternative, "main", mg::ws::Actor::user()).ok();
}

// The chart of the verb tests; "idea" is faster and its bass plays other notes.
inline const char* const kMainOnly[] = {"TEMPO 120", ": E1"};
inline const char* const kIdeaOnly[] = {"TEMPO 132", ": G1"};
inline bool twoChartBranches(mg::ws::WorkspaceService& svc) {
    const std::string chart = fixture("industrial-small.mgchart");
    mg::ws::Actor person = mg::ws::Actor::user();
    person.fileImport = true;
    const auto store = [&](const char* branch, const std::string& text) {
        return mg::ws::chartproj::importChart(svc, branch, text, mg::chart::Dialect::Industrial, "claude-test", person).ok();
    };
    return store("main", chart) && ideaFromMain(svc) && store("idea", replaced(replaced(chart, kMainOnly[0], kIdeaOnly[0]), kMainOnly[1], kIdeaOnly[1]));
}

// 4 bars of Lead; "idea" has a track "Bells" more.
inline bool twoNoteBranches(mg::ws::WorkspaceService& svc) {
    mg::Composition c;
    c.title = "two branches";
    const auto add = [&c](const char* name, int pitch) {
        mg::Track t;
        t.id = c.allocateId();
        t.name = name;
        t.role = mg::TrackRole::Lead;
        for (int beat = 0; beat < 16; ++beat) t.notes.push_back({c.allocateId(), beat * 480, 400, pitch + beat % 5, 90});
        c.tracks.push_back(t);
    };
    add("Lead", 64);
    if (!commitOn(svc, "main", c) || !ideaFromMain(svc)) return false;
    add("Bells", 76);
    return commitOn(svc, "idea", c);
}

// A kept candidate of `branch` that raises bar 2 of Lead; returns its id, "" when it could not be kept.
inline std::string keepRaised(mg::ws::WorkspaceService& svc, const char* branch, int semitones) {
    const auto now = svc.snapshot(branch).value();
    const mg::Composition& base = now.envelope.score;
    mg::Composition raised = base;
    for (auto& n : raised.tracks[0].notes)
        if (n.start >= 1920 && n.start < 3840) n.pitch += semitones;
    mg::edit::RegenScope scope;
    scope.tracks = {base.tracks[0].id};
    scope.begin = 1920;
    scope.end = 3840;
    auto proposal = mg::edit::makeScopedProposal(base, now.token.str(), raised, scope);
    auto flow = mg::orch::CandidateFlow::open(svc, branch);
    if (!proposal.ok() || !flow.ok()) return {};
    mg::edit::CandidateDetails details;
    details.tool = "generator.apply";
    details.seed = 1;
    auto kept = flow.value().keep(proposal.value(), details, mg::orch::CandidateSource::Tool);
    return kept.ok() ? kept.value() : std::string();
}

inline v::VerbScope drums(mg::ws::WorkspaceService& svc, const char* branch) {
    const mg::Composition c = score(svc, branch);
    v::VerbScope scope;
    scope.occurrenceId = "s2";
    scope.lanes = {"KICK", "SNARE", "HATS"};
    scope.begin = c.timeMap.barToTick(4);
    scope.end = c.timeMap.barToTick(8);
    return scope;
}

// The request that the tab makes for kHalfTime on `branch`.
inline v::VerbRequest halfTimeRequest(mg::ws::WorkspaceService& svc, const char* branch, const mg::Composition& base) {
    const auto now = svc.snapshot(branch).value();
    v::VerbInput in;
    in.privateMarks = [] { return mg::PrivateMarks{}; };
    in.verb = v::Verb::SectionEdit;
    in.sentence = kHalfTime;
    in.baseRevision = now.revision.id.str();
    in.baseToken = now.token.str();
    in.song = &base;
    in.scope = drums(svc, branch);
    v::VerbRequest req = *v::buildVerbRequest(in).value().request;
    req.branch = now.branch.id.str();
    return req;
}

// A valid answer to kHalfTime on `branch`: the lines around the change are repeated as the request gave them.
inline std::string halfTimeReply(mg::ws::WorkspaceService& svc, const char* branch) {
    const mg::Composition base = score(svc, branch);
    const auto req = halfTimeRequest(svc, branch, base);
    std::string around = "BEGIN CONTEXT BEFORE\n";
    for (const auto& l : req.contextBefore) around += l + "\n";
    around += "END CONTEXT\nBEGIN CONTEXT AFTER\n";
    for (const auto& l : req.contextAfter) around += l + "\n";
    around += "END CONTEXT";
    const std::string text = replaced(replaced(fixture("replies/section_valid.txt"), "{{CONTEXT}}", around), "{{PLACEMENT}}",
                                      req.placements.front().substr(0, req.placements.front().find(' ')));
    std::string removed;
    const auto probe = v::checkVerbReply(req, &base, replaced(text, "{{REMOVED}}", "none"));
    if (probe.ok())
        for (const auto& e : probe.value().removedEvents) removed += (removed.empty() ? "" : " ") + e;
    return replaced(text, "{{REMOVED}}", removed.empty() ? "none" : removed);
}

// An AI that answers with `reply`, or with what `answerTo` makes of the request. `file`: the route keeps the answer there too. `held`: the answer waits, at most 20 seconds. `beforeSend` runs in the sending thread
// before the panel's last check; `sends` counts the requests that passed that check, `asked` is the text of the last of them.
class StandIn : public mg::gui::VerbTransport {
public:
    explicit StandIn(std::string reply, bool paid = false) : reply_(std::move(reply)), paid_(paid) {}
    QString label() const override { return QStringLiteral("Stand-in"); }
    bool isMock() const override { return !paid_; }
    mg::gui::VerbSendResult send(const v::VerbRequest& r) override {
        if (beforeSend) beforeSend();
        mg::gui::VerbSendResult out;
        if (r.lastCheck)
            if (const auto st = r.lastCheck(); !st.ok()) {
                out.failureCode = st.error().code;
                out.failureText = st.error().message;
                return out;
            }
        asked = r.text;
        ++sends;
        for (int i = 0; i < 2000 && held; ++i) std::this_thread::sleep_for(std::chrono::milliseconds(10));
        out.ok = true;
        out.reply = answerTo ? answerTo(r) : reply_;
        out.callRecordId = "stand-in-" + std::to_string(sends.load());
        if (!file.empty()) {
            std::ofstream(file, std::ios::binary) << out.reply;
            out.replyFile = file;
            out.replyFileComplete = true;
        }
        return out;
    }
    void cancel() override { held = false; }
    std::function<void()> beforeSend;
    std::function<std::string(const v::VerbRequest&)> answerTo;
    std::string file;  // set it while nothing runs
    std::atomic<bool> held{false};
    std::atomic<int> sends{0};
    std::string asked;  // read it after the answer has come

private:
    std::string reply_;
    bool paid_;
};
}  // namespace mg4958
