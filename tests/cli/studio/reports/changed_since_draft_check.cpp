// MG-4737: MCP song.promote, `studio branch promote` and `studio proposals accept` name what changed in the song since the draft and the
// newer notes that would go, before and after promoting; and what must stay silent.
#include "mg_test_main.h"

#include <optional>

#include "../../../core_standalone/changed_song_fixture.h"
#include "midigenesis/mcp/permissions.h"
#include "midigenesis/mcp/protocol.h"
#include "midigenesis/mcp/server.h"
#include "midigenesis/mcp/song_workspace.h"
#include "midigenesis/workspace/candidate_promotion.h"
#include "midigenesis/workspace/workbench_bridge.h"
#include "reports_common.h"
#include "studio_proposal_records.h"

using namespace reports;
using namespace mg;
using changed_song::Case;

namespace {

// The first version has no notes, so that the version the draft was made from is the oldest one that fits.
Composition blank() {
    Composition c;
    c.title = "Blank";
    return c;
}

struct Planted {
    Song song{blank()};
    ws::SavedCandidate draft;
    std::string base;
    std::uint64_t version = 0;  // the one the draft was made from

    explicit Planted(Case which) {
        auto s = song.service();
        version = changed_song::before(s, which);
        const auto now = s.snapshot("main").value();
        base = now.revision.id.str();
        draft = ws::saveCandidate(s, now, "assistant/bass", changed_song::draft(), "bass_specialist", "another bass").value();
        st::ProposalRecord r;
        r.id = draft.revision.str();
        r.role = "bass_specialist";
        r.task = "bass";
        r.baseRevision = base;
        r.candidateBranch = draft.branch;
        r.candidateHash = draft.hash;
        r.tool = "song_propose";
        const Json none = Json::object();
        st::Invocation inv(s, none);
        EXPECT(st::appendProposalEvent(inv, st::kProposalStagedEvent, r).ok(), "the proposal waits");
        changed_song::after(s, which);
    }
    std::string head() { return song.head().revision.id.str(); }
};

Json mcpPromote(Planted& p, bool apply) {
    auto s = p.song.service();
    mcp::ToolRegistry tools;
    mcp::registerSongMergeTools(tools);
    mcp::ServerOptions options;
    options.songWorkspace = &s;
    (void)options.permissions.grant("project.mutate");
    options.songMergeTarget = std::string("main");
    mcp::McpServer server(std::move(tools), std::move(options));
    Json args = Json::object(), meta = Json::object(), params = Json::object(), message = Json::object();
    args["candidate_revision"] = Json(p.draft.revision.str());
    args["candidate_hash"] = Json(p.draft.hash);
    args["into"] = Json("main");
    if (apply) {
        args["base_revision"] = Json(s.snapshot("main").value().token.str());
        args["apply"] = Json(true);
    }
    meta[mcp::kMetaProtocolVersion] = Json(mcp::kModernRevision);
    meta[mcp::kMetaClientCapabilities] = Json::object();
    params["name"] = Json("song.promote");
    params["arguments"] = args;
    params["_meta"] = meta;
    message["jsonrpc"] = Json("2.0");
    message["id"] = Json(1);
    message["method"] = Json("tools/call");
    message["params"] = params;
    const Json answer = *server.handle(message);
    EXPECT(!answer["result"]["isError"].asBool(false), "song.promote answers: " + answer.dump().substr(0, 600));
    return answer["result"]["structuredContent"];
}

Json studioReport(Planted& p, bool apply, std::vector<std::string> args, bool nested) {
    if (!apply) args.push_back("--dry-run");
    const Answer a = p.song.studio(args);
    EXPECT(a.code == 0, "the promotion is possible: " + a.text());
    return nested ? a.result()["report"] : a.result();
}
Json branchPromote(Planted& p, bool apply) {
    return studioReport(p, apply, {"branch", "promote", "--promote", "--branch", "main", "--candidate", p.draft.revision.str(), "--hash", p.draft.hash,
                                   "--base-revision", p.head()}, false);
}
Json proposalsAccept(Planted& p, bool apply) {
    return studioReport(p, apply, {"proposals", "accept", p.draft.revision.str(), "--base", p.head()}, true);
}

// `dryRunApplies`: a dry run of this command applies to a copy of the song and reports `applied` as the real run would.
void route(Json (*promote)(Planted&, bool), bool dryRunApplies = false) {
    for (const bool apply : {false, true}) {
        const std::string when = apply ? " after promoting" : " before promoting";
        const bool applied = apply || dryRunApplies;
        {
            Planted p(Case::Changed);
            const std::string before = p.head();
            const Json r = promote(p, apply);
            EXPECT(r["changed_since_draft"].asString() == changed_song::kChords + " " + changed_song::kPlan, "the words" + when + ": " + r.dump().substr(0, 900));
            const Json& part = r["interference"].size() ? r["interference"].asArray()[0] : r;
            EXPECT(r["interference"].size() == 1 && part["track_name"].asString() == "Bass" && part["bars"].dump() == "[3,4]",
                   "the part and its bars" + when + ": " + r["interference"].dump());
            EXPECT(r["plan_changes"].dump() == "[\"section Chorus\",\"tempo\"]", "the plan" + when + ": " + r["plan_changes"].dump());
            EXPECT(!r.contains("newer_notes") && r["applied"].asBool() == applied, "nothing else is said" + when);
            EXPECT((p.head() != before) == apply, "the draft is promoted all the same, and never by a preview" + when);
        }
        for (const Case which : {Case::NewerNotes, Case::ChangedBack, Case::Undone}) {
            Planted p(which);
            const Json r = promote(p, apply);
            EXPECT(r["changed_since_draft"].asString() == changed_song::newerNotes(p.version), "the newer notes" + when + ": " + r.dump().substr(0, 900));
            const Json& newer = r["newer_notes"];
            EXPECT(newer["since_version"].asInt() == static_cast<std::int64_t>(p.version) && newer["parts"].size() == 1 &&
                       newer["parts"].asArray()[0]["notes"].asInt() == 2,
                   "the version and the number of notes" + when + ": " + newer.dump());
            EXPECT(r["applied"].asBool() == applied, "it is still possible" + when);
        }
        {
            Planted p(Case::Unchanged);
            const Json r = promote(p, apply);
            EXPECT(changed_song::silent(r) && r["applied"].asBool() == applied, "an unchanged song is silent" + when + ": " + r.dump().substr(0, 900));
        }
    }
}

// What a promotion of `made` says after `song` moved to `now` from `base`.
ws::ChangedSinceDraft said(const std::vector<ws::RevisionEnvelope>& versions, const ws::RevisionEnvelope& made, const std::optional<ws::RevisionEnvelope>& now) {
    ws::MemoryWorkspaceStore store;
    auto s = ws::WorkspaceService::create(store, "said").take();
    for (const auto& e : versions) changed_song::save(s, "main", e, "a version");
    const auto draft = ws::saveCandidate(s, s.snapshot("main").value(), "assistant/x", made, "assistant", "a draft");
    if (!draft.ok()) throw std::runtime_error("draft: " + draft.error().code + " " + draft.error().message);
    if (now) changed_song::save(s, "main", *now, "the song moves on");
    const auto staged = ws::stagePromotion(s, "main", draft->revision.str(), draft->hash);
    if (!staged.ok()) throw std::runtime_error("staged: " + staged.error().code + " " + staged.error().message);
    return staged->changed;
}
std::string words(const ws::ChangedSinceDraft& c) {
    std::string out;
    for (const auto& s : ws::changedSinceDraftSentences(c)) out += s + " ";
    return out;
}

void quiet() {
    using namespace changed_song;
    const ws::RevisionEnvelope base = envelope(song(), plan(110, 4));
    const auto with = [&](ws::RevisionEnvelope e, const std::function<void(ws::RevisionEnvelope&)>& change) {
        change(e);
        return e;
    };
    const auto chords = [](ws::RevisionEnvelope& e) {
        for (const int bar : {2, 3}) e.score.chords[static_cast<std::size_t>(bar)] = chord(e.score, bar, 9, true);
    };
    const auto nothing = [](const ws::ChangedSinceDraft& c, const std::string& what) { EXPECT(c.empty(), what + " is silent: " + words(c)); };

    nothing(said({base}, with(base, [](auto& e) { addNote(e.score, 1, 6, 2, 40); }), with(base, chords)), "a chord changed in other bars");
    nothing(said({base}, with(draft(), chords), with(base, chords)), "a draft that has the same new chords");
    nothing(said({base}, with(draft(), [](auto& e) { e.plan = plan(96, 8); }), with(base, [](auto& e) { e.plan = plan(96, 8); })), "a draft that has the same new plan");
    const auto drums = [](ws::RevisionEnvelope& e) { e.score.tracks[1].role = TrackRole::Drums, e.score.tracks[1].channel = kPercussionChannel; };
    nothing(said({with(base, drums)}, with(draft(), drums), with(with(base, drums), chords)), "a draft that wrote only drums");

    const auto newer = with(base, [](auto& e) { addNote(e.score, 0, 2, 2, 79), addNote(e.score, 1, 5, 2, 41); });
    nothing(said({base, newer}, with(newer, [](auto& e) { e.score.tracks[0].notes.clear(), addNote(e.score, 0, 0, 0, 60); }), {}), "a rewritten part that keeps a newer note");
    nothing(said({base, newer}, with(newer, [](auto& e) {
                for (Track& t : e.score.tracks) t.notes.clear();
                for (int bar = 0; bar < 8; ++bar) addNote(e.score, 0, bar, 1, 90), addNote(e.score, 1, bar, 1, 50);
            }), {}), "a wholly new song");

    // An older version fits by its bass, but the draft keeps one of the newer notes: by design nothing is said (FR-009).
    const auto back = with(newer, [](auto& e) { e.score.tracks[1].notes[0].pitch += 7; });
    nothing(said({base, back, newer}, with(base, [](auto& e) { addNote(e.score, 0, 2, 2, 79); }), {}), "an old score with one of the newer notes");

    // A part on the percussion channel that is not marked as drums: a promotion does not name it, a merge report does, as before (FR-008).
    {
        const auto channel = [](ws::RevisionEnvelope& e) { e.score.tracks[1].channel = kPercussionChannel; };
        ws::MemoryWorkspaceStore store;
        auto s = ws::WorkspaceService::create(store, "percussion").take();
        save(s, "main", with(base, channel), "the song");
        const auto made = ws::saveCandidate(s, s.snapshot("main").value(), "assistant/x", with(draft(), channel), "assistant", "a draft").value();
        save(s, "main", with(with(base, channel), [](auto& e) { e.score.key.tonic = 2; }), "another key");
        const auto merge = ws::stagePromotion(s, "main", made.revision.str(), made.hash)->merge;
        EXPECT(ws::stalePartsSinceDraft(merge).empty(), "a promotion does not name a percussion channel: " + ws::describeStaleParts(ws::stalePartsSinceDraft(merge)));
        const std::string merged = ws::describeStaleParts(ws::staleParts(merge));
        EXPECT(merged.find("Bass, bars 3-4 (key)") != std::string::npos, "a merge report names it as before: " + merged);
    }

    // A plan that is only detached by an edit of the notes.
    {
        auto attached = base;
        attached.planState = ws::PlanState::Attached;
        attached.detachReason.clear();
        auto edited = ws::applyManualEdit(attached, with(attached, [](auto& e) { addNote(e.score, 0, 7, 2, 70); }).score, "").value();
        auto made = ws::applyManualEdit(attached, draft().score, "").value();
        nothing(said({attached}, made, edited), "a plan that is only detached");
    }

    // The other findings, in the words that exist.
    EXPECT(words(said({base}, draft(), with(base, [](auto& e) { e.score.key.tonic = 2; }))) == "Look at these parts again: Bass, bars 3-4 (key). ",
           "another key: " + words(said({base}, draft(), with(base, [](auto& e) { e.score.key.tonic = 2; }))));
    const auto none = envelope(song(), {});
    auto unplanned = draft();
    unplanned.plan.reset(), unplanned.planState = ws::PlanState::None, unplanned.detachReason.clear();
    EXPECT(said({none}, unplanned, base).plan == std::vector<std::string>{"plan added"}, "a plan was added");
    EXPECT(said({base}, draft(), none).plan == std::vector<std::string>{"plan removed"}, "a plan was removed");
}

}  // namespace

MG_TEST_MAIN_ARGS(changed_since_draft_check, int argc, char** argv) {
    const std::string mode = argc > 1 ? argv[1] : "";
    try {
        if (mode == "mcp_promote") route(mcpPromote);
        else if (mode == "branch_promote") route(branchPromote, true);
        else if (mode == "proposals_accept") route(proposalsAccept);
        else if (mode == "quiet") quiet();
        else return 2;
    } catch (const std::exception& e) {
        std::printf("FAIL exception: %s\n", e.what());
        return 1;
    }
    return finish("changed_since_draft_check", mode);
}
